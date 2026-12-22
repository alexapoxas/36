// Локальная модель через llama.cpp: загрузка GGUF и вопросы с ответом «да» или «нет». Без Qt и без сети.
// Все вызовы — из одного рабочего потока; cancel() можно вызвать из любого.
#pragma once

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

struct llama_model;
struct llama_context;

namespace p36::ai {

struct EngineConfig {   // config/bot_config.json, раздел engine
    int context_tokens = 0;
    int batch_tokens = 0;
    int threads = 0;    // 0 — по числу быстрых ядер, но не больше max_threads
    int max_threads = 0;
    int repack_min_ram_mb = 0;
    std::string chat_begin, chat_middle, chat_end; // метки модели: до инструкции, перед запросом, перед ответом
};

struct GenStats {
    int tokens = 0;
    double ms = 0;
};

class LlamaEngine {
public:
    explicit LlamaEngine(EngineConfig cfg) : cfg_(std::move(cfg)) {}
    ~LlamaEngine();
    LlamaEngine(const LlamaEngine&) = delete;
    LlamaEngine& operator=(const LlamaEngine&) = delete;

    // GGUF по пути или из открытого файла с текущей позиции (модель внутри APK, без копирования).
    bool loadPath(const std::string& path);
    bool loadFile(std::FILE* file);
    void unload();
    bool loaded() const { return model_ != nullptr; }
    const std::string& error() const { return error_; }
    int threads() const { return threads_; }

    // Одна проверка = общее начало запроса (ситуация и ответ игрока) и несколько коротких вопросов к нему.
    // begin читает начало один раз; каждый вопрос продолжает его с одного и того же места.
    bool begin(const std::string& system, const std::string& context, int timeout_ms,
               const std::function<void(double)>& progress = {}); // progress — доля прочитанного 0..1
    // Уверенность в ответе «да»: ln(P(да) / P(нет)). Больше нуля — скорее «да». nullopt — отмена или ошибка.
    std::optional<double> askYes(const std::string& question);
    const GenStats& stats() const { return stats_; } // суммарно с последнего begin
    bool stopped() const;                            // отменено или вышло время

    void cancel() { cancel_ = true; }

private:
    bool finishLoad();
    bool decode(std::vector<int32_t>& tokens, const std::function<void(double)>& progress);
    bool ask(const std::string& text);
    std::vector<int32_t> tokenize(const std::string& text, bool special) const;
    EngineConfig cfg_;
    llama_model* model_ = nullptr;
    llama_context* ctx_ = nullptr;
    std::string error_;
    int threads_ = 0;
    std::atomic<bool> cancel_{false};
    long long deadline_us_ = 0;
    GenStats stats_;
    std::vector<uint8_t> state_;          // память модели после общего начала
    int used_ = 0, prefix_ = 0;           // занято позиций контекста: сейчас и после начала
    std::vector<int32_t> yes_, no_;       // токены «да» и «нет» в разных написаниях
};

// Число быстрых ядер: на телефонах big.LITTLE медленные ядра тормозят всю генерацию.
int fastCoreCount();

} // namespace p36::ai
