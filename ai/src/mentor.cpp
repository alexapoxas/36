#include "mentor.h"

#include <algorithm>
#include <cctype>
#include <set>

#include "core/config.h"
#include "modes/llm/practice_verdict.h"

namespace p36::ai {

using core::Construction;
using core::NodeType;
using core::StratagemId;
using nlohmann::json;

namespace {

template <class T>
T need(const json& j, const char* section, const char* key) {
    const auto s = j.find(section);
    if (s == j.end() || !s->contains(key)) throw core::ConfigError(std::string("bot_config.json: ") + section + "." + key);
    try {
        return s->at(key).get<T>();
    } catch (const std::exception&) {
        throw core::ConfigError(std::string("bot_config.json: ") + section + "." + key);
    }
}

std::string substitute(std::string s, const std::map<std::string, std::string>& values) {
    std::string out;
    for (size_t i = 0; i < s.size();) { // за один проход: фигурные скобки в тексте игрока не подставляются
        if (s[i] == '{')
            if (const auto e = s.find('}', i); e != std::string::npos)
                if (const auto it = values.find(s.substr(i + 1, e - i - 1)); it != values.end()) {
                    out += it->second;
                    i = e + 1;
                    continue;
                }
        out += s[i++];
    }
    return out;
}

size_t utf8Length(const std::string& s) {
    return static_cast<size_t>(std::count_if(s.begin(), s.end(), [](unsigned char c) { return (c & 0xC0) != 0x80; }));
}

std::string cut(const std::string& s, int maxChars) {
    if (maxChars <= 0) return s;
    int n = 0;
    for (size_t i = 0; i < s.size(); ++i)
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80 && n++ == maxChars) return s.substr(0, i) + "…";
    return s;
}

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto b = s.find_first_not_of(ws);
    return b == std::string::npos ? std::string() : s.substr(b, s.find_last_not_of(ws) - b + 1);
}

struct Parser {
    const std::string& s;
    size_t i = 0;
    void spaces() { while (i < s.size() && s[i] == ' ') ++i; }
    bool eat(const char* t) {
        const std::string w(t);
        if (s.compare(i, w.size(), w) != 0) return false;
        i += w.size();
        return true;
    }
    bool skipName() { // « … », кавычки могут быть вложенными
        spaces();
        if (!eat("«")) return true;
        for (int depth = 1; i < s.size();) {
            if (eat("«")) ++depth;
            else if (eat("»")) { if (--depth == 0) return true; }
            else ++i;
        }
        return false;
    }
    std::optional<Construction> node() {
        spaces();
        Construction c;
        if (eat("(")) {
            std::string sep;
            while (true) {
                auto item = node();
                if (!item) return std::nullopt;
                c.items.push_back(*item);
                spaces();
                if (eat(")")) break;
                const std::string found = eat("→") ? "→" : eat("‖") ? "‖" : "";
                if (found.empty() || (!sep.empty() && sep != found)) return std::nullopt;
                sep = found;
            }
            if (c.items.size() == 1) return Construction(c.items.front());
            c.type = sep == "→" ? NodeType::Sequence : NodeType::Parallel;
            return c;
        }
        const size_t b = i;
        while (i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_')) ++i;
        const std::string word = s.substr(b, i - b);
        if (word.empty() || word.size() > 100) return std::nullopt;
        if (std::all_of(word.begin(), word.end(), [](unsigned char ch) { return std::isdigit(ch); })) {
            if (word.size() > 2) return std::nullopt;
            c.type = NodeType::Stratagem;
            c.stratagem_id = std::stoi(word);
        } else {
            c.type = NodeType::Strategy;
            c.strategy_id = word;
        }
        if (!skipName()) return std::nullopt;
        return c;
    }
};

} // namespace

MentorConfig parseMentorConfig(const json& ai, const json& game) {
    MentorConfig c;
    const char* m = "mentor";
    c.plan_step_min = need<double>(ai, m, "plan_step_min");
    c.plan_goal_min = need<double>(ai, m, "plan_goal_min");
    c.plan_goal_min_free = need<double>(ai, m, "plan_goal_min_free");
    c.analysis_yes = need<double>(ai, m, "analysis_yes");
    c.analysis_no = need<double>(ai, m, "analysis_no");
    c.score_yes = need<int>(ai, m, "score_yes");
    c.score_partly = need<int>(ai, m, "score_partly");
    c.score_no = need<int>(ai, m, "score_no");
    c.max_essence_chars = need<int>(ai, m, "max_essence_chars");
    c.max_reference_chars = need<int>(ai, m, "max_reference_chars");
    c.min_text_chars = need<int>(ai, m, "min_text_chars");
    c.timeout_ms = need<int>(ai, m, "timeout_ms");
    c.partial_min_share = need<double>(game, "practice_check", "partial_min_share");
    return c;
}

EngineConfig parseEngineConfig(const json& ai) {
    EngineConfig c;
    c.context_tokens = need<int>(ai, "engine", "context_tokens");
    c.batch_tokens = need<int>(ai, "engine", "batch_tokens");
    c.threads = need<int>(ai, "engine", "threads");
    c.max_threads = need<int>(ai, "engine", "max_threads");
    c.repack_min_ram_mb = need<int>(ai, "engine", "repack_min_ram_mb");
    c.chat_begin = need<std::string>(ai, "engine", "chat_begin");
    c.chat_middle = need<std::string>(ai, "engine", "chat_middle");
    c.chat_end = need<std::string>(ai, "engine", "chat_end");
    return c;
}

std::optional<Prompts> parsePrompts(const std::string& text) {
    const json j = json::parse(text, nullptr, false);
    if (!j.is_object()) return std::nullopt;
    Prompts p;
    for (const auto& [key, value] : j.items()) {
        if (value.is_string()) p[key] = value.get<std::string>();
        else if (value.is_array()) {
            std::string s;
            for (const auto& line : value) {
                if (!line.is_string()) return std::nullopt;
                s += (s.empty() ? "" : "\n") + line.get<std::string>();
            }
            p[key] = s;
        }
    }
    for (const char* key : {"system", "context", "context_reference", "context_analysis", "context_plan",
                            "ask_step", "ask_goal", "ask_analysis"})
        if (p[key].empty()) return std::nullopt;
    return p;
}

std::optional<CheckInput> parseFields(const std::string& msg) {
    CheckInput in;
    std::string mode;
    // Порядок меток постоянный, поля игрока идут последними.
    const std::pair<const char*, std::string*> fields[] = {
        {"mode", &mode}, {"situation", &in.situation}, {"goal", &in.goal}, {"briefing", &in.briefing},
        {"prepared_analysis", &in.prepared_analysis}, {"reference_solution", &in.reference_solution},
        {"reference_explanation", &in.reference_explanation}, {"user_solution", &in.user_solution},
        {"user_analysis", &in.user_analysis}, {"user_plan", &in.user_plan}};
    size_t pos = 0;
    std::string* current = nullptr;
    for (const auto& [name, target] : fields) {
        const std::string mark = std::string("<<<") + name + ">>>";
        const auto at = msg.find(mark, pos);
        if (at == std::string::npos) continue; // в режимах 4 и 5 набор полей разный
        if (current) *current = trim(msg.substr(pos, at - pos));
        pos = at + mark.size();
        current = target;
    }
    if (!current) return std::nullopt;
    *current = trim(msg.substr(pos));
    if (mode != "4" && mode != "5" && mode != "6") return std::nullopt;
    in.mode = mode[0] - '0';
    return in;
}

std::optional<Construction> parseConstruction(const std::string& text) {
    Parser p{text};
    auto c = p.node();
    p.spaces();
    if (!c || p.i != text.size()) return std::nullopt;
    return c;
}

std::string Mentor::label(StratagemId id) const {
    return "№" + std::to_string(id) + " «" + text_("stratagem." + std::to_string(id) + ".name") + "»";
}

std::string Mentor::card(StratagemId id) const {
    const auto* st = repo_.stratagem(id);
    return label(id) + (st ? ": " + cut(text_(st->essence_key), cfg_.max_essence_chars) : std::string());
}

std::string Mentor::shownCard(StratagemId id) const {
    std::string essence = repo_.stratagem(id) ? text_(repo_.stratagem(id)->essence_key) : std::string();
    if (!essence.empty() && essence.front() == '[') // служебная пометка в начале текста базы
        if (const auto e = essence.find(']'); e != std::string::npos) essence = trim(essence.substr(e + 1));
    return label(id) + (essence.empty() ? std::string() : ": " + cut(essence, cfg_.max_essence_chars));
}

std::string Mentor::fill(const std::string& key, const std::map<std::string, std::string>& values) const {
    const auto it = prompts_.find(key);
    return it == prompts_.end() ? std::string() : substitute(it->second, values);
}

std::string Mentor::say(const std::string& key, const std::map<std::string, std::string>& values) const {
    return substitute(text_("ui.mentor." + key), values);
}

CheckResult Mentor::check(LlamaEngine& engine, const CheckInput& in, const std::function<void(double)>& progress) const {
    CheckResult r;
    const auto user = parseConstruction(in.user_solution);
    if (!user) {
        r.error = "input";
        return r;
    }
    const auto chosen = constructor::stratagemsOf(*user, repo_);
    std::optional<Construction> ref;
    if (!in.reference_solution.empty()) ref = parseConstruction(in.reference_solution);

    // 1. Стратагемы и порядок — сверка с эталоном.
    if (ref) {
        const auto want = constructor::stratagemsOf(*ref, repo_);
        const std::set<StratagemId> have(chosen.begin(), chosen.end()), need(want.begin(), want.end());
        std::set_difference(need.begin(), need.end(), have.begin(), have.end(), std::back_inserter(r.missing));
        std::set_difference(have.begin(), have.end(), need.begin(), need.end(), std::back_inserter(r.extra));
        using V = modes::llm::PracticeVerdict;
        const auto v = modes::llm::comparePractice(*user, *ref, repo_, policy_, cfg_.partial_min_share);
        if (v != V::Differs) {
            r.choice = v == V::Matches ? Level::Yes : Level::Partly;
            r.choice_by_reference = true;
        }
    }

    const bool hasPlan = !in.user_plan.empty(), hasAnalysis = !in.user_analysis.empty();
    const bool planShort = hasPlan && static_cast<int>(utf8Length(in.user_plan)) < cfg_.min_text_chars;
    const bool analysisShort = hasAnalysis && static_cast<int>(utf8Length(in.user_analysis)) < cfg_.min_text_chars;
    if (planShort) r.plan = Level::No;
    if (analysisShort) r.analysis = Level::No;
    const bool askPlan = hasPlan && !planShort, askAnalysis = hasAnalysis && !analysisShort;
    // Без своих слов игрока судить не о чем: по одному выбору модель не отличает верный от неверного (проверено).
    if (!askPlan && !askAnalysis) {
        if (ref && !r.choice) r.choice = Level::Partly;
        if (progress) progress(1.0);
        return r;
    }

    // 2. Общее начало запроса.
    std::string cards;
    for (auto id : chosen) cards += (cards.empty() ? "" : "\n") + card(id);
    std::string context = fill("context", {{"situation", in.situation}, {"goal", in.goal}, {"cards", cards}});
    if (!in.briefing.empty() && in.mode == 6) context += "\n" + in.briefing;
    if (!in.reference_explanation.empty())
        context += "\n" + fill("context_reference", {{"text", cut(in.reference_explanation, cfg_.max_reference_chars)}});
    if (askAnalysis) {
        if (!in.prepared_analysis.empty())
            context += "\n" + fill("context_reference", {{"text", cut(in.prepared_analysis, cfg_.max_reference_chars)}});
        context += "\n\n" + fill("context_analysis", {{"text", in.user_analysis}});
    }
    if (askPlan) context += "\n\n" + fill("context_plan", {{"text", in.user_plan}});
    context += "\n\n";

    const int questions = (askPlan ? static_cast<int>(chosen.size()) + 1 : 0) + (askAnalysis ? 1 : 0);
    const double readShare = 0.5; // доля полосы прогресса на чтение; остальное — вопросы и пояснение
    int done = 0;
    auto step = [&] {
        ++done;
        if (progress) progress(readShare + (1 - readShare) * done / questions);
    };
    auto fail = [&] {
        r.error = engine.stopped() ? "timeout" : "model";
        r.stats = engine.stats();
        return r;
    };
    if (!engine.begin(prompts_.at("system"), context, cfg_.timeout_ms,
                      [&](double p) { if (progress) progress(readShare * p); }))
        return fail();

    // 3. Вопросы «да / нет».
    auto level = [](double v, double yes, double no) { return v >= yes ? Level::Yes : v < no ? Level::No : Level::Partly; };
    if (askAnalysis) {
        const auto v = engine.askYes(fill("ask_analysis", {}));
        if (!v) return fail();
        r.confidence["analysis_v"] = *v;
        r.analysis = level(*v, cfg_.analysis_yes, cfg_.analysis_no);
        step();
    }
    if (askPlan) {
        int found = 0;
        for (auto id : chosen) {
            const auto v = engine.askYes(fill("ask_step", {{"card", card(id)}}));
            if (!v) return fail();
            r.steps.push_back({id, *v >= cfg_.plan_step_min, *v});
            found += r.steps.back().found ? 1 : 0;
            step();
        }
        const auto v = engine.askYes(fill("ask_goal", {}));
        if (!v) return fail();
        r.confidence["goal_v"] = *v;
        const bool hasExample = !in.reference_explanation.empty() || !in.prepared_analysis.empty();
        r.goal_ok = *v >= (hasExample ? cfg_.plan_goal_min : cfg_.plan_goal_min_free);
        step();
        if (!*r.goal_ok || found == 0) r.plan = Level::No;
        else r.plan = found == static_cast<int>(chosen.size()) ? Level::Yes : Level::Partly;
    }

    // Стратагемы не из эталона оцениваем по плану: он показывает, как игрок их применяет.
    if (ref && !r.choice) r.choice = r.plan.value_or(Level::Partly);

    r.stats = engine.stats();
    if (progress) progress(1.0);
    return r;
}

// ---------------------------------------------------------------- тексты для игрока

std::string Mentor::levelText(Level l) const {
    return say(l == Level::Yes ? "level.yes" : l == Level::Partly ? "level.partly" : "level.no");
}

int Mentor::score(Level l) const {
    return l == Level::Yes ? cfg_.score_yes : l == Level::Partly ? cfg_.score_partly : cfg_.score_no;
}

std::string Mentor::choiceText(const CheckResult& r) const {
    if (!r.choice) return {};
    if (!r.choice_by_reference)
        return say(!r.plan                    ? "choice.other_no_plan"
                   : *r.choice == Level::Yes ? "choice.other_yes"
                   : *r.choice == Level::No  ? "choice.other_no"
                                             : "choice.other_partly");
    if (*r.choice == Level::Yes) return say("choice.matches");
    if (r.missing.empty() && r.extra.empty()) return say("choice.order");
    auto list = [this](const std::vector<StratagemId>& ids) {
        std::string s;
        for (auto id : ids) s += (s.empty() ? "" : ", ") + label(id);
        return s;
    };
    std::string s = say("choice.close");
    if (!r.missing.empty()) s += " " + say("choice.missing", {{"list", list(r.missing)}});
    if (!r.extra.empty()) s += " " + say("choice.extra", {{"list", list(r.extra)}});
    return s;
}

std::string Mentor::analysisText(const CheckResult& r) const {
    if (!r.analysis) return {};
    return say(*r.analysis == Level::Yes ? "analysis.yes" : *r.analysis == Level::Partly ? "analysis.partly" : "analysis.no");
}

std::string Mentor::advice(const CheckResult& r) const {
    std::string s;
    auto add = [&s](const std::string& t) { s += (s.empty() ? "" : "\n") + t; };
    if (r.choice_by_reference && !r.missing.empty()) add(say("advice.add", {{"card", shownCard(r.missing.front())}}));
    if (r.analysis && *r.analysis != Level::Yes) add(say("advice.analysis"));
    for (const auto& st : r.steps)
        if (!st.found) add(say("advice.step", {{"card", shownCard(st.id)}}));
    if (r.goal_ok && !*r.goal_ok) add(say("advice.goal"));
    if (!r.plan || r.steps.empty()) add(say("advice.no_plan"));
    return s.empty() ? say("advice.none") : s;
}

std::string Mentor::planText(const CheckResult& r) const {
    if (!r.plan) return {};
    if (r.steps.empty()) return say("plan.short");
    std::string s;
    for (const auto& st : r.steps)
        s += say(st.found ? "plan.step_found" : "plan.step_missing", {{"name", label(st.id)}}) + "\n";
    return s + say(r.goal_ok.value_or(false) ? "plan.goal_yes" : "plan.goal_no");
}

std::string Mentor::toScoredCheckJson(const CheckResult& r, int mode) const {
    auto item = [this](Level l, const std::string& why) {
        return json{{"score", score(l)}, {"explanation", levelText(l) + ". " + why}};
    };
    json j;
    // Эталона нет: логику показывает только план.
    j["criteria"]["construction_logic"] = r.choice ? item(*r.choice, choiceText(r)) : item(r.plan.value_or(Level::No), say("choice.by_plan"));
    if (mode == 5) {
        j["criteria"]["analysis_quality"] = item(r.analysis.value_or(Level::No), analysisText(r));
        j["criteria"]["plan_quality"] = item(r.plan.value_or(Level::No), planText(r));
        for (const char* part : {"analysis_feedback", "elements_feedback", "plan_feedback"}) j[part] = say("see_above");
    }
    // «Соответствие плана стратегии» — отдельно и в общий балл не входит (спецификация, раздел 12).
    j["plan_matches_strategy"] = nullptr;
    if (r.plan) {
        int found = 0;
        for (const auto& st : r.steps) found += st.found ? 1 : 0;
        const Level l = found == 0 ? Level::No : found == static_cast<int>(r.steps.size()) ? Level::Yes : Level::Partly;
        j["plan_matches_strategy"] = item(l, planText(r));
    }
    j["feedback"] = advice(r);
    return j.dump();
}

} // namespace p36::ai
