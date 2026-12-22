#include "llama_engine.h"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <thread>
#include <vector>

#include "ggml-backend.h"
#include "llama.h"
#ifndef _WIN32
#include <unistd.h>
#endif
#ifdef __ANDROID__
#include <dlfcn.h>
#endif

namespace p36::ai {

namespace {

void initBackends() {
    static std::once_flag once;
    std::call_once(once, [] {
        llama_log_set([](ggml_log_level level, const char* text, void*) {
            if (level >= GGML_LOG_LEVEL_ERROR && level != GGML_LOG_LEVEL_CONT) std::fputs(text, stderr);
        }, nullptr);
#if defined(__ANDROID__) && defined(P36AI_CPU_VARIANTS)
        // Библиотеки лежат внутри APK, поэтому поиск по папке не работает: открываем варианты по имени
        // и берём лучший из тех, что поддерживает процессор (у слабых телефонов нет dotprod и i8mm).
        const char* names[] = {P36AI_CPU_VARIANTS};
        const char* best = nullptr;
        int bestScore = 0;
        for (const char* name : names) {
            void* h = dlopen(name, RTLD_NOW | RTLD_LOCAL);
            if (!h) continue;
            if (auto score = reinterpret_cast<int (*)()>(dlsym(h, "ggml_backend_score")))
                if (const int s = score(); s > bestScore) { bestScore = s; best = name; }
            dlclose(h);
        }
        if (best) ggml_backend_load(best);
#endif
        llama_backend_init();
    });
}

} // namespace

int fastCoreCount() {
    const int n = std::max(1u, std::thread::hardware_concurrency());
#ifdef __ANDROID__
    std::vector<long> freq;
    for (int i = 0; i < n; ++i) {
        const std::string p = "/sys/devices/system/cpu/cpu" + std::to_string(i) + "/cpufreq/cpuinfo_max_freq";
        long f = 0;
        if (std::FILE* file = std::fopen(p.c_str(), "r")) {
            if (std::fscanf(file, "%ld", &f) != 1) f = 0;
            std::fclose(file);
        }
        if (f > 0) freq.push_back(f);
    }
    if (static_cast<int>(freq.size()) == n) {
        const long lo = *std::min_element(freq.begin(), freq.end());
        const int fast = static_cast<int>(std::count_if(freq.begin(), freq.end(), [lo](long f) { return f > lo; }));
        if (fast >= 2) return fast;
    }
#endif
    return std::max(1, n > 4 ? n / 2 : n);
}

// Перепаковка весов ускоряет чтение, но держит в памяти вторую копию модели. На телефонах с малой памятью
// её нет: модель читается прямо из файла, и система может вытеснить её страницы, не закрывая приложение.
static llama_model_params modelParams(const EngineConfig& cfg) {
    auto mp = llama_model_default_params();
#ifndef _WIN32
    const double ramMb = static_cast<double>(sysconf(_SC_PHYS_PAGES)) * static_cast<double>(sysconf(_SC_PAGESIZE)) / (1024.0 * 1024.0);
    mp.use_extra_bufts = ramMb >= cfg.repack_min_ram_mb;
#else
    (void)cfg;
#endif
    return mp;
}

LlamaEngine::~LlamaEngine() { unload(); }

void LlamaEngine::unload() {
    if (ctx_) llama_free(ctx_);
    if (model_) llama_model_free(model_);
    ctx_ = nullptr;
    model_ = nullptr;
}

bool LlamaEngine::loadPath(const std::string& path) {
    initBackends();
    unload();
    auto mp = modelParams(cfg_);
    model_ = llama_model_load_from_file(path.c_str(), mp);
    return finishLoad();
}

bool LlamaEngine::loadFile(std::FILE* file) {
    initBackends();
    unload();
    auto mp = modelParams(cfg_);
    model_ = llama_model_load_from_file_ptr(file, mp);
    return finishLoad();
}

bool LlamaEngine::finishLoad() {
    error_.clear();
    if (!model_) {
        error_ = "model load failed";
        return false;
    }
    threads_ = cfg_.threads > 0 ? cfg_.threads : std::min(fastCoreCount(), std::max(1, cfg_.max_threads));
    auto cp = llama_context_default_params();
    cp.n_ctx = static_cast<uint32_t>(cfg_.context_tokens);
    cp.n_batch = static_cast<uint32_t>(cfg_.batch_tokens);
    cp.n_ubatch = cp.n_batch;
    cp.n_seq_max = 1;
    cp.n_threads = threads_;
    cp.n_threads_batch = threads_;
    cp.no_perf = true;
    // Прерывание внутри вычислений: иначе отмена ждала бы конца порции запроса.
    cp.abort_callback = [](void* self) {
        auto* e = static_cast<LlamaEngine*>(self);
        return e->cancel_.load() || (e->deadline_us_ > 0 && llama_time_us() > e->deadline_us_);
    };
    cp.abort_callback_data = this;
    ctx_ = llama_init_from_model(model_, cp);
    if (!ctx_) {
        error_ = "context init failed";
        unload();
        return false;
    }
    yes_.clear();
    no_.clear();
    auto collect = [this](std::vector<int32_t>& out, std::initializer_list<const char*> words) {
        for (const char* w : words)
            if (const auto t = tokenize(w, false); t.size() == 1) out.push_back(t[0]);
    };
    collect(yes_, {"да", "Да", "ДА", " да", " Да"});
    collect(no_, {"нет", "Нет", "НЕТ", " нет", " Нет"});
    if (yes_.empty() || no_.empty()) {
        error_ = "vocabulary has no single yes/no tokens";
        unload();
        return false;
    }
    return true;
}

std::vector<int32_t> LlamaEngine::tokenize(const std::string& text, bool special) const {
    std::vector<int32_t> tokens(text.size() + 8);
    const int n = llama_tokenize(llama_model_get_vocab(model_), text.data(), static_cast<int>(text.size()),
                                 tokens.data(), static_cast<int>(tokens.size()), false, special);
    tokens.resize(static_cast<size_t>(std::max(0, n)));
    return tokens;
}

bool LlamaEngine::stopped() const {
    return cancel_.load() || (deadline_us_ > 0 && llama_time_us() > deadline_us_);
}

bool LlamaEngine::decode(std::vector<int32_t>& tokens, const std::function<void(double)>& progress) {
    const int n = static_cast<int>(tokens.size());
    if (n == 0 || used_ + n > static_cast<int>(llama_n_ctx(ctx_))) {
        error_ = "context overflow";
        return false;
    }
    const auto t0 = llama_time_us();
    const int batch = std::max(1, cfg_.batch_tokens);
    for (int i = 0; i < n; i += batch) {
        const int k = std::min(batch, n - i);
        if (llama_decode(ctx_, llama_batch_get_one(tokens.data() + i, k)) != 0 || stopped()) {
            error_ = stopped() ? "cancelled" : "decode failed";
            return false;
        }
        used_ += k;
        if (progress) progress(static_cast<double>(i + k) / n);
    }
    stats_.tokens += n;
    stats_.ms += (llama_time_us() - t0) / 1000.0;
    return true;
}

// Служебные метки разбираются отдельно от текста игрока:
// метка, написанная игроком, остаётся обычным текстом.
bool LlamaEngine::begin(const std::string& system, const std::string& context, int timeoutMs,
                        const std::function<void(double)>& progress) {
    state_.clear();
    stats_ = {};
    error_.clear();
    used_ = 0;
    cancel_ = false;
    if (!ctx_) {
        error_ = "model not loaded";
        return false;
    }
    deadline_us_ = timeoutMs > 0 ? llama_time_us() + timeoutMs * 1000LL : 0;
    llama_memory_clear(llama_get_memory(ctx_), true);
    std::vector<int32_t> tokens;
    auto add = [&](const std::string& text, bool special) {
        const auto t = tokenize(text, special);
        tokens.insert(tokens.end(), t.begin(), t.end());
    };
    add(cfg_.chat_begin, true);
    add(system, false);
    add(cfg_.chat_middle, true);
    add(context, false);
    if (!decode(tokens, progress)) return false;
    // У Qwen3.5 часть памяти рекуррентная: её нельзя «отмотать», поэтому начало сохраняется целиком.
    state_.resize(llama_state_seq_get_size(ctx_, 0));
    state_.resize(llama_state_seq_get_data(ctx_, state_.data(), state_.size(), 0));
    prefix_ = used_;
    return !state_.empty();
}

bool LlamaEngine::ask(const std::string& text) {
    if (state_.empty()) return false;
    llama_memory_clear(llama_get_memory(ctx_), true);
    if (llama_state_seq_set_data(ctx_, state_.data(), state_.size(), 0) == 0) {
        error_ = "state restore failed";
        return false;
    }
    used_ = prefix_;
    auto tokens = tokenize(text, false);
    const auto tail = tokenize(cfg_.chat_end, true);
    tokens.insert(tokens.end(), tail.begin(), tail.end());
    return decode(tokens, {});
}

std::optional<double> LlamaEngine::askYes(const std::string& question) {
    if (!ask(question)) return std::nullopt;
    const float* logits = llama_get_logits_ith(ctx_, -1);
    if (!logits) return std::nullopt;
    auto logSum = [&](const std::vector<int32_t>& ids) {
        double top = -1e30;
        for (auto id : ids) top = std::max(top, static_cast<double>(logits[id]));
        double sum = 0;
        for (auto id : ids) sum += std::exp(logits[id] - top);
        return top + std::log(sum);
    };
    return logSum(yes_) - logSum(no_);
}

} // namespace p36::ai
