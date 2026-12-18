#include "llm_check.h"

#include <algorithm>
#include <cmath>

namespace p36::modes::llm {

using json = nlohmann::json;
using core::ConfigError;

namespace {

// ---- UTF-8: лимиты считаются в символах, как в config.text_limits ----

bool isContinuation(unsigned char c) { return (c & 0xC0) == 0x80; }

int utf8Length(const std::string& s) {
    int n = 0;
    for (unsigned char c : s)
        if (!isContinuation(c)) ++n;
    return n;
}

// Обрезает до maxChars символов; true, если обрезано.
bool utf8Truncate(std::string& s, int maxChars, const std::string& marker) {
    if (maxChars < 0 || utf8Length(s) <= maxChars) return false;
    int n = 0;
    size_t i = 0;
    for (; i < s.size(); ++i) {
        if (!isContinuation(static_cast<unsigned char>(s[i]))) {
            if (n == maxChars) break;
            ++n;
        }
    }
    s.resize(i);
    s += marker;
    return true;
}

template <class T> T cfgGet(const json& j, const char* key) {
    auto it = j.find(key);
    if (it == j.end()) throw ConfigError(std::string("game_config.json: нет ключа llm_check.") + key);
    try {
        return it->get<T>();
    } catch (const std::exception&) {
        throw ConfigError(std::string("game_config.json: неверный тип ключа llm_check.") + key);
    }
}

std::string joinLines(const json& j) {
    if (j.is_string()) return j.get<std::string>();
    std::string out;
    for (size_t i = 0; i < j.size(); ++i) {
        if (i) out += '\n';
        out += j[i].get<std::string>();
    }
    return out;
}

std::string render(std::string tpl, const std::map<std::string, std::string>& values) {
    for (const auto& [name, value] : values) {
        const std::string ph = "{{" + name + "}}";
        for (size_t pos = tpl.find(ph); pos != std::string::npos; pos = tpl.find(ph, pos + value.size()))
            tpl.replace(pos, ph.size(), value);
    }
    return tpl;
}

std::string criteriaList(const std::map<std::string, double>& weights) {
    std::string out;
    for (const auto& [id, w] : weights) {
        (void)w;
        if (!out.empty()) out += ", ";
        out += id;
    }
    return out;
}

struct Field {
    const char* name;
    std::string value;
    bool fromUser;
};

std::variant<BuiltRequest, BuildError> build(const LlmCheckConfig& cfg, const PromptTemplate& p, int mode,
                                             std::vector<Field> fields, const std::map<std::string, double>& weights,
                                             const core::GameConfig::Scoring& scoring) {
    if (p.mode != mode) return BuildError::BadPrompt;
    BuiltRequest out;
    std::map<std::string, std::string> values;
    for (auto& f : fields) {
        const int limit = f.fromUser ? cfg.max_user_field_chars : cfg.max_context_field_chars;
        if (utf8Truncate(f.value, limit, p.truncation_marker)) out.input_truncated = true;
        values[f.name] = f.value;
    }
    values["criteria"] = criteriaList(weights);
    values["scale_min"] = std::to_string(scoring.scale_min);
    values["scale_max"] = std::to_string(scoring.scale_max);

    const std::string system = render(p.system, values);
    const std::string user = render(p.user_template, values);
    if (system.find("{{") != std::string::npos || user.find("{{") != std::string::npos)
        return BuildError::BadPrompt; // неизвестное поле в шаблоне
    out.request_chars = utf8Length(system) + utf8Length(user);
    if (out.request_chars > cfg.max_request_chars) return BuildError::TooLarge; // не отправляем

    json payload{{"prompt_version", p.version},
                 {"system", system},
                 {"user", user},
                 {"max_output_tokens", cfg.max_output_tokens},
                 {"timeout_ms", cfg.timeout_ms},
                 {"response_format", "json"}};
    out.request = core::LlmRequest{p.prompt_id, payload.dump()};
    return out;
}

std::optional<CriterionScore> criterionFrom(const json& j, const std::string& id, const core::GameConfig::Scoring& sc) {
    if (!j.is_object()) return std::nullopt;
    auto s = j.find("score");
    auto e = j.find("explanation");
    if (s == j.end() || !s->is_number() || e == j.end() || !e->is_string()) return std::nullopt;
    CriterionScore c;
    c.criterion_id = id;
    c.score = std::clamp(static_cast<int>(std::lround(s->get<double>())), sc.scale_min, sc.scale_max);
    c.explanation = e->get<std::string>();
    return c;
}

std::optional<std::string> requiredString(const json& j, const char* key) {
    auto it = j.find(key);
    if (it == j.end() || !it->is_string() || it->get<std::string>().empty()) return std::nullopt;
    return it->get<std::string>();
}

} // namespace

// ---------------------------------------------------------------- настройки

LlmCheckConfig parseLlmCheckConfig(const json& gameConfig) {
    auto it = gameConfig.find("llm_check");
    if (it == gameConfig.end() || !it->is_object()) throw ConfigError("game_config.json: нет раздела llm_check");
    const json& j = *it;
    LlmCheckConfig c;
    c.enabled = cfgGet<bool>(j, "enabled");
    c.provider = cfgGet<std::string>(j, "provider");
    c.max_request_chars = cfgGet<int>(j, "max_request_chars");
    c.max_user_field_chars = cfgGet<int>(j, "max_user_field_chars");
    c.max_context_field_chars = cfgGet<int>(j, "max_context_field_chars");
    c.max_response_chars = cfgGet<int>(j, "max_response_chars");
    c.max_output_tokens = cfgGet<int>(j, "max_output_tokens");
    c.timeout_ms = cfgGet<int>(j, "timeout_ms");
    return c;
}

LlmCheckConfig parseLlmCheckConfig(const std::string& gameConfigText) {
    json j;
    try {
        j = json::parse(gameConfigText);
    } catch (const std::exception& e) {
        throw ConfigError(std::string("game_config.json: ошибка JSON: ") + e.what());
    }
    return parseLlmCheckConfig(j);
}

// ---------------------------------------------------------------- шаблоны

std::optional<PromptTemplate> parsePrompt(const std::string& jsonText) {
    try {
        const json j = json::parse(jsonText);
        PromptTemplate p;
        p.prompt_id = j.at("prompt_id").get<std::string>();
        p.version = j.at("version").get<int>();
        p.mode = j.at("mode").get<int>();
        p.system = joinLines(j.at("system"));
        p.user_template = joinLines(j.at("user"));
        p.truncation_marker = j.at("truncation_marker").get<std::string>();
        if (p.prompt_id.empty() || (p.mode != 4 && p.mode != 5) || p.user_template.empty()) return std::nullopt;
        return p;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

// ---------------------------------------------------------------- конструкция

std::string describeConstruction(const core::Construction& c, const ConstructionNames& names) {
    using core::NodeType;
    switch (c.type) {
    case NodeType::Stratagem: {
        std::string s = std::to_string(c.stratagem_id);
        if (auto it = names.stratagems.find(c.stratagem_id); it != names.stratagems.end())
            s += " «" + it->second + "»";
        return s;
    }
    case NodeType::Strategy: {
        std::string s = c.strategy_id;
        if (auto it = names.strategies.find(c.strategy_id); it != names.strategies.end())
            s += " «" + it->second + "»";
        return s;
    }
    case NodeType::Sequence:
    case NodeType::Parallel: {
        const char* sep = c.type == NodeType::Sequence ? " → " : " ‖ ";
        std::string s = "(";
        for (size_t i = 0; i < c.items.size(); ++i) {
            if (i) s += sep;
            s += describeConstruction(c.items[i], names);
        }
        return s + ")";
    }
    }
    return {};
}

// ---------------------------------------------------------------- сборка запросов

std::variant<BuiltRequest, BuildError> buildMode4Request(const LlmCheckConfig& cfg, const PromptTemplate& p,
                                                         const Mode4Input& in, const core::GameConfig::Scoring& sc) {
    return build(cfg, p, 4,
                 {{"situation", in.situation, false},
                  {"goal", in.goal, false},
                  {"prepared_analysis", in.prepared_analysis, false},
                  {"reference_solution", in.reference_solution, false},
                  {"reference_explanation", in.reference_explanation, false},
                  {"user_solution", in.user_solution, true},
                  {"user_text", in.user_text.value_or(std::string()), true}},
                 sc.mode4_weights, sc);
}

std::variant<BuiltRequest, BuildError> buildMode5Request(const LlmCheckConfig& cfg, const PromptTemplate& p,
                                                         const Mode5Input& in, const core::GameConfig::Scoring& sc) {
    return build(cfg, p, 5,
                 {{"situation", in.situation, false},
                  {"goal", in.goal, false},
                  {"briefing", in.briefing, false},
                  {"prepared_analysis", in.prepared_analysis, false},
                  {"user_analysis", in.user_analysis, true},
                  {"user_elements", in.user_elements, true},
                  {"user_plan", in.user_plan, true}},
                 sc.mode5_weights, sc);
}

// ---------------------------------------------------------------- оценка

int computeTotal(const std::vector<CriterionScore>& criteria, const std::map<std::string, double>& weights,
                 const core::GameConfig::Scoring& sc) {
    double sum = 0, wsum = 0;
    for (const auto& c : criteria) {
        auto it = weights.find(c.criterion_id);
        if (it == weights.end() || it->second <= 0) continue;
        sum += c.score * it->second;
        wsum += it->second;
    }
    if (wsum <= 0) return sc.scale_min;
    return std::clamp(static_cast<int>(std::lround(sum / wsum)), sc.scale_min, sc.scale_max);
}

std::optional<ScoredCheck> parseScoredCheck(const std::string& content, int mode, const LlmCheckConfig& cfg,
                                            const core::GameConfig::Scoring& sc) {
    if (utf8Length(content) > cfg.max_response_chars) return std::nullopt;
    const auto b = content.find('{');
    const auto e = content.rfind('}');
    if (b == std::string::npos || e == std::string::npos || e < b) return std::nullopt;
    json j;
    try {
        j = json::parse(content.substr(b, e - b + 1));
    } catch (const std::exception&) {
        return std::nullopt;
    }
    if (!j.is_object()) return std::nullopt;

    const auto& weights = mode == 5 ? sc.mode5_weights : sc.mode4_weights;
    auto crit = j.find("criteria");
    if (crit == j.end() || !crit->is_object()) return std::nullopt;

    ScoredCheck r;
    for (const auto& [id, w] : weights) {
        (void)w;
        auto it = crit->find(id);
        if (it == crit->end()) return std::nullopt;
        auto c = criterionFrom(*it, id, sc);
        if (!c) return std::nullopt;
        r.criteria.push_back(*c);
    }

    if (auto pm = j.find("plan_matches_strategy"); pm != j.end() && !pm->is_null()) {
        r.plan_matches_strategy = criterionFrom(*pm, "plan_matches_strategy", sc);
        if (!r.plan_matches_strategy) return std::nullopt;
    } else if (mode == 5) {
        return std::nullopt; // в режиме 5 показатель обязателен (спецификация 6.1)
    }

    auto fb = requiredString(j, "feedback");
    if (!fb) return std::nullopt;
    r.feedback = *fb;

    if (mode == 5) {
        r.analysis_feedback = requiredString(j, "analysis_feedback");
        r.elements_feedback = requiredString(j, "elements_feedback");
        r.plan_feedback = requiredString(j, "plan_feedback");
        if (!r.analysis_feedback || !r.elements_feedback || !r.plan_feedback) return std::nullopt;
    }

    // «Соответствие плана стратегии» в общий балл не входит (спецификация 5.1, 6.1, раздел 12).
    auto all = r.criteria;
    if (sc.plan_matches_strategy_affects_total && r.plan_matches_strategy) all.push_back(*r.plan_matches_strategy);
    auto w = weights;
    if (sc.plan_matches_strategy_affects_total && r.plan_matches_strategy && !w.count("plan_matches_strategy"))
        w["plan_matches_strategy"] = 1;
    r.total = computeTotal(all, w, sc);
    return r;
}

// ---------------------------------------------------------------- проверяющий

LlmChecker::LlmChecker(LlmCheckConfig cfg, core::GameConfig::Scoring scoring, core::LlmProvider& provider,
                       core::TokenWallet* wallet)
    : cfg_(std::move(cfg)), scoring_(std::move(scoring)), provider_(provider), wallet_(wallet) {}

CheckOutcome LlmChecker::checkMode4(const PromptTemplate& p, const Mode4Input& in) {
    if (!cfg_.enabled) return {std::nullopt, CheckFailure::Disabled, false};
    return run(p, 4, buildMode4Request(cfg_, p, in, scoring_));
}

CheckOutcome LlmChecker::checkMode5(const PromptTemplate& p, const Mode5Input& in) {
    if (!cfg_.enabled) return {std::nullopt, CheckFailure::Disabled, false};
    return run(p, 5, buildMode5Request(cfg_, p, in, scoring_));
}

CheckOutcome LlmChecker::run(const PromptTemplate&, int mode, const std::variant<BuiltRequest, BuildError>& built) {
    CheckOutcome out;
    if (!provider_.available()) {
        out.failure = CheckFailure::Unavailable;
        return out;
    }
    if (const auto* err = std::get_if<BuildError>(&built)) {
        out.failure = *err == BuildError::TooLarge ? CheckFailure::TooLarge : CheckFailure::BadPrompt;
        return out;
    }
    const auto& req = std::get<BuiltRequest>(built);
    out.input_truncated = req.input_truncated;

    const char* feature = featureForMode(mode);
    // Режим 4: начатую проверку можно завершить даже при уходе баланса в минус (спецификация 5.1).
    const bool allowNegative = mode == 4;
    if (wallet_ && !allowNegative && !wallet_->canStart(feature)) {
        out.failure = CheckFailure::InsufficientTokens;
        return out;
    }

    auto resp = provider_.complete(req.request);
    if (const auto* e = std::get_if<core::LlmError>(&resp)) {
        switch (*e) {
        case core::LlmError::Timeout: out.failure = CheckFailure::Timeout; break;
        case core::LlmError::BadFormat: out.failure = CheckFailure::BadFormat; break;
        case core::LlmError::InsufficientTokens: out.failure = CheckFailure::InsufficientTokens; break;
        case core::LlmError::Unavailable: out.failure = CheckFailure::Unavailable; break;
        }
        return out;
    }
    if (wallet_) wallet_->charge(feature, allowNegative);
    out.result = parseScoredCheck(std::get<core::LlmResponse>(resp).content, mode, cfg_, scoring_);
    if (!out.result) out.failure = CheckFailure::BadFormat;
    return out;
}

} // namespace p36::modes::llm
