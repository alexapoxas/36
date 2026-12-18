#include "config.h"

#include <nlohmann/json.hpp>

namespace p36::core {

namespace {

using json = nlohmann::json;

const json& sub(const json& j, const char* key, const std::string& path) {
    auto it = j.find(key);
    if (it == j.end() || !it->is_object()) throw ConfigError("game_config.json: нет раздела " + path + key);
    return *it;
}

template <class T> T get(const json& j, const char* key, const std::string& path) {
    auto it = j.find(key);
    if (it == j.end()) throw ConfigError("game_config.json: нет ключа " + path + key);
    try {
        return it->get<T>();
    } catch (const std::exception&) {
        throw ConfigError("game_config.json: неверный тип ключа " + path + key);
    }
}

std::map<std::string, double> weights(const json& j, const char* key, const std::string& path) {
    std::map<std::string, double> out;
    const auto& w = sub(j, key, path);
    for (auto it = w.begin(); it != w.end(); ++it) {
        if (!it.value().is_number()) throw ConfigError("game_config.json: вес не число: " + path + key + "." + it.key());
        out[it.key()] = it.value().get<double>();
    }
    return out;
}

} // namespace

GameConfig parseConfig(const std::string& jsonText) {
    json j;
    try {
        j = json::parse(jsonText);
    } catch (const std::exception& e) {
        throw ConfigError(std::string("game_config.json: ошибка JSON: ") + e.what());
    }
    GameConfig c;
    c.default_language = get<std::string>(j, "default_language", "");

    const auto& u = sub(j, "unlock", "");
    c.unlock.recognition_min_studied = get<int>(u, "recognition_min_studied", "unlock.");
    c.unlock.strategies_min_studied = get<int>(u, "strategies_min_studied", "unlock.");
    c.unlock.practice_min_opened_strategies = get<int>(u, "practice_min_opened_strategies", "unlock.");
    c.unlock.game_min_completed_practices = get<int>(u, "game_min_completed_practices", "unlock.");

    const auto& so = sub(j, "study_order", "");
    c.study_order.recommended_direction = get<std::string>(so, "recommended_direction", "study_order.");
    c.study_order.first_stratagem = get<int>(so, "first_stratagem", "study_order.");

    const auto& tl = sub(j, "text_limits", "");
    c.text_limits.mode4_warning_chars = get<int>(tl, "mode4_warning_chars", "text_limits.");
    c.text_limits.mode4_hard_limit_chars = get<int>(tl, "mode4_hard_limit_chars", "text_limits.");
    c.text_limits.mode5_warning_chars = get<int>(tl, "mode5_warning_chars", "text_limits.");
    c.text_limits.mode5_hard_limit_chars = get<int>(tl, "mode5_hard_limit_chars", "text_limits.");

    const auto& tc = sub(j, "token_costs", "");
    for (auto it = tc.begin(); it != tc.end(); ++it)
        if (it.value().is_number_integer()) c.token_costs[it.key()] = it.value().get<int>();
    if (!c.token_costs.count("default")) throw ConfigError("game_config.json: нет ключа token_costs.default");

    const auto& sc = sub(j, "scoring", "");
    c.scoring.scale_min = get<int>(sc, "scale_min", "scoring.");
    c.scoring.scale_max = get<int>(sc, "scale_max", "scoring.");
    c.scoring.mode4_weights = weights(sc, "mode4_weights", "scoring.");
    c.scoring.mode5_weights = weights(sc, "mode5_weights", "scoring.");
    c.scoring.plan_matches_strategy_affects_total = get<bool>(sc, "plan_matches_strategy_affects_total", "scoring.");

    const auto& ts = sub(j, "task_selection", "");
    c.task_selection.mode3_2_order = get<std::string>(ts, "mode3_2_order", "task_selection.");
    c.task_selection.mode3_2_allow_repeats = get<bool>(ts, "mode3_2_allow_repeats", "task_selection.");

    const auto& l = sub(j, "version_1_0_0_limits", "");
    c.limits.mode3_2_partially_correct = get<bool>(l, "mode3_2_partially_correct", "version_1_0_0_limits.");
    c.limits.mode4_hints_before_submit = get<bool>(l, "mode4_hints_before_submit", "version_1_0_0_limits.");
    c.limits.mode4_attempts_per_task = get<int>(l, "mode4_attempts_per_task", "version_1_0_0_limits.");
    c.limits.mode6 = get<std::string>(l, "mode6", "version_1_0_0_limits.");
    c.limits.google_auth = get<bool>(l, "google_auth", "version_1_0_0_limits.");
    c.limits.sync = get<bool>(l, "sync", "version_1_0_0_limits.");

    const auto& cm = sub(j, "construction_match", "");
    c.construction_match.parallel_order_matters = get<bool>(cm, "parallel_order_matters", "construction_match.");
    c.construction_match.flatten_nested_blocks = get<bool>(cm, "flatten_nested_blocks", "construction_match.");
    c.construction_match.expand_strategy_leaves = get<bool>(cm, "expand_strategy_leaves", "construction_match.");

    const auto& ct = sub(j, "constructor", "");
    c.constructor.allow_repeated_stratagems = get<bool>(ct, "allow_repeated_stratagems", "constructor.");

    const auto& sg = sub(j, "strategy_guess_matching", "");
    c.strategy_guess.close_min_share = get<double>(sg, "close_min_share", "strategy_guess_matching.");
    c.strategy_guess.right_min_share = get<double>(sg, "right_min_share", "strategy_guess_matching.");
    c.strategy_guess.synonym_separator = get<std::string>(sg, "synonym_separator", "strategy_guess_matching.");
    return c;
}

} // namespace p36::core
