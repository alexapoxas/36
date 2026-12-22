// ИИ-наставник 0.2.0: проверка ответа игрока локальной моделью в режимах 4, 5 и 6. Без Qt.
//
// Маленькая модель плохо ставит оценку «одним махом», поэтому проверка разложена:
//  1) стратагемы и порядок сверяет с эталоном программа (practice_verdict), модель тут не нужна;
//  2) план: по каждой выбранной стратагеме модель отвечает на вопрос «есть ли такое действие в плане?»,
//     и отдельно — «ведёт ли план к цели?». Ответ — уверенность, пороги в config/ai_config.json;
//  3) вывод («верно», «частично», «неверно») собирает программа из этих ответов;
//  4) объяснение тоже собирает программа — из ответов модели и проверенных текстов базы. Свободный текст
//     моделей такого размера проверялся и отклонён: они придумывали причины (docs/model-report.md).
#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "constructor/match.h"
#include "core/content.h"
#include "core/model.h"
#include "llama_engine.h"
#include <nlohmann/json.hpp>

namespace p36::ai {

enum class Level { No, Partly, Yes };

struct MentorConfig { // config/ai_config.json, раздел mentor
    double plan_step_min = 0, plan_goal_min = 0;                  // пороги уверенности ln(да/нет)
    double plan_goal_min_free = 0;                                 // то же без эталона (режим 6)
    double analysis_yes = 0, analysis_no = 0;
    int score_yes = 0, score_partly = 0, score_no = 0;             // уровень → число для «Личной аналитики»
    double partial_min_share = 0;                                  // practice_check из game_config.json
    int max_essence_chars = 0, max_reference_chars = 0, min_text_chars = 0;
    int timeout_ms = 0;
};
MentorConfig parseMentorConfig(const nlohmann::json& aiConfig, const nlohmann::json& gameConfig);
EngineConfig parseEngineConfig(const nlohmann::json& aiConfig);

// Тексты запросов к модели — prompts/local_mentor.json: ключ → текст с {полями}.
using Prompts = std::map<std::string, std::string>;
std::optional<Prompts> parsePrompts(const std::string& json);

struct CheckInput {
    int mode = 4;
    std::string situation, goal, briefing, prepared_analysis, reference_solution, reference_explanation;
    std::string user_solution, user_analysis, user_plan;
};

// Запрос основного приложения (prompts/mode4_feedback.json, mode5_check.json этой папки): поля с метками <<<имя>>>.
std::optional<CheckInput> parseFields(const std::string& userMessage);

// Обратное к modes::llm::describeConstruction: «(1 «…» → 2 «…»)». nullopt — запись не разобрана.
std::optional<core::Construction> parseConstruction(const std::string& text);

struct StepCheck {
    core::StratagemId id = 0;
    bool found = false;
    double confidence = 0;
};

struct CheckResult {
    std::optional<Level> choice, plan, analysis; // nullopt — части нет (например, план не написан)
    bool choice_by_reference = false;            // вывод о стратагемах сделан сверкой с эталоном, иначе — по плану
    std::vector<core::StratagemId> missing, extra; // относительно эталона
    std::vector<StepCheck> steps;
    std::optional<bool> goal_ok;
    std::map<std::string, double> confidence;     // analysis_v, goal_v — для подбора порогов
    std::string error;                            // timeout | model | input; пусто — проверка выполнена
    GenStats stats;
};

class Mentor {
public:
    using Text = std::function<std::string(const std::string& key)>; // тексты игроку и базы (lang)
    Mentor(MentorConfig cfg, Prompts prompts, const core::ContentRepository& repo, constructor::MatchPolicy policy,
           Text text)
        : cfg_(cfg), prompts_(std::move(prompts)), repo_(repo), policy_(policy), text_(std::move(text)) {}

    CheckResult check(LlamaEngine& engine, const CheckInput& in, const std::function<void(double)>& progress = {}) const;

    // Разбор для игрока и ответ в формате modes::llm::parseScoredCheck (его ждёт основное приложение).
    std::string planText(const CheckResult& r) const;
    std::string choiceText(const CheckResult& r) const;
    std::string analysisText(const CheckResult& r) const;
    std::string advice(const CheckResult& r) const; // что исправить: одно-два предложения
    std::string levelText(Level l) const;
    int score(Level l) const;
    std::string toScoredCheckJson(const CheckResult& r, int mode) const;

    const MentorConfig& config() const { return cfg_; }

private:
    std::string card(core::StratagemId id) const;
    std::string shownCard(core::StratagemId id) const; // то же для игрока, без служебных пометок
    std::string label(core::StratagemId id) const;
    std::string fill(const std::string& key, const std::map<std::string, std::string>& values) const;
    std::string say(const std::string& key, const std::map<std::string, std::string>& values = {}) const;

    MentorConfig cfg_;
    Prompts prompts_;
    const core::ContentRepository& repo_;
    constructor::MatchPolicy policy_;
    Text text_;
};

} // namespace p36::ai
