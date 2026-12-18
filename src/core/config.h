// GameConfig — типизированное отражение config/game_config.json (contracts.md, 6).
// Нет ключа или неверный тип → ConfigError с понятным сообщением (A-12): значений по умолчанию в коде нет.
#pragma once

#include <map>
#include <stdexcept>
#include <string>

namespace p36::core {

struct ConfigError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct GameConfig {
    std::string default_language;

    struct Unlock { // альфа: docs/alpha-decisions.md, раздел 2
        int recognition_min_studied = 0;
        int strategies_min_studied = 0;
        int practice_min_opened_strategies = 0;
        int game_min_completed_practices = 0;
    } unlock;

    struct StudyOrder {
        std::string recommended_direction; // "descending" | "ascending"
        int first_stratagem = 0;
    } study_order;

    struct TextLimits {
        int mode4_warning_chars = 0, mode4_hard_limit_chars = 0;
        int mode5_warning_chars = 0, mode5_hard_limit_chars = 0;
    } text_limits;

    std::map<std::string, int> token_costs;

    struct Scoring {
        int scale_min = 0, scale_max = 0;
        std::map<std::string, double> mode4_weights, mode5_weights;
        bool plan_matches_strategy_affects_total = false;
    } scoring;

    struct TaskSelection {
        std::string mode3_2_order;
        bool mode3_2_allow_repeats = true;
    } task_selection;

    struct Limits {
        bool mode3_2_partially_correct = false;
        bool mode4_hints_before_submit = false;
        int mode4_attempts_per_task = 0;
        std::string mode6;
        bool google_auth = false, sync = false;
    } limits;

    struct ConstructionMatch { // временная политика сверки (A-10, W-01)
        bool parallel_order_matters = false;
        bool flatten_nested_blocks = true;
        bool expand_strategy_leaves = false;
    } construction_match;

    struct Constructor {
        bool allow_repeated_stratagems = false; // альфа: повтор запрещён
    } constructor;

    struct StrategyGuess { // альфа: упрощённое сравнение по ключевым словам (1.0.1)
        double close_min_share = 0, right_min_share = 0;
        std::string synonym_separator;
    } strategy_guess;
};

GameConfig parseConfig(const std::string& jsonText); // бросает ConfigError

} // namespace p36::core
