// Заготовка LLM-проверки режимов 4 и 5 (патч 0.0.35, contracts.md 8.3 и 10).
//
// ВЫКЛЮЧЕНА по умолчанию: config.llm_check.enabled = false. Пока флаг выключен, LlmChecker
// не собирает запрос и не обращается к LlmProvider. В приложение модуль не подключён:
// библиотека p36_llm собирается отдельно и используется только тестами. Реализации
// провайдера с сетью нет (Q-08: модель и требования к локальной LLM не выбраны).
//
// Экономия токенов: каждое поле запроса обрезается по лимитам из config.llm_check,
// весь запрос не длиннее max_request_chars (иначе он не отправляется), ответ не длиннее
// max_response_chars. Тексты запросов к LLM — в prompts/*.json, не в коде.
#pragma once

#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "core/config.h"
#include "core/ext.h"
#include "core/model.h"
#include <nlohmann/json.hpp>

namespace p36::modes::llm {

// ---- Настройки (config/game_config.json, раздел llm_check) ----

struct LlmCheckConfig {
    bool enabled = false;          // главный выключатель; по умолчанию false
    std::string provider;          // "none" — провайдер не выбран (Q-08)
    int max_request_chars = 0;     // весь запрос (system + user) после подстановки
    int max_user_field_chars = 0;  // каждое поле, которое написал игрок
    int max_context_field_chars = 0; // каждое подготовленное поле (ситуация, анализ, эталон)
    int max_response_chars = 0;    // ответ длиннее — считается неверным форматом
    int max_output_tokens = 0;     // передаётся провайдеру как потолок ответа
    int timeout_ms = 0;
};

// Бросает core::ConfigError, если раздела или ключа нет (значений по умолчанию в коде нет, A-12).
LlmCheckConfig parseLlmCheckConfig(const nlohmann::json& gameConfig);
LlmCheckConfig parseLlmCheckConfig(const std::string& gameConfigText);

// ---- Шаблон запроса (prompts/*.json) ----

struct PromptTemplate {
    std::string prompt_id;
    int version = 0;
    int mode = 0;                  // 4 или 5
    std::string system;            // строки массива "system", склеенные через \n
    std::string user_template;     // строки массива "user", {{поле}} — подстановка
    std::string truncation_marker; // дописывается к обрезанному полю
};

// nullopt — файл не соответствует формату (см. prompts/README.md).
std::optional<PromptTemplate> parsePrompt(const std::string& jsonText);

// ---- Входные данные (тексты уже переведены через Localizer вызывающей стороной) ----

struct Mode4Input {
    std::string situation, goal, prepared_analysis;
    std::string reference_solution, reference_explanation; // эталон: один из хороших ответов (W-C5)
    std::string user_solution;                              // describeConstruction(...)
    std::optional<std::string> user_text;                   // дополнительное поле (W-05)
};

struct Mode5Input {
    std::string situation, goal, briefing, prepared_analysis; // prepared_analysis — скрытый эталон (W-C5)
    std::string user_analysis, user_elements, user_plan;      // три части уходят ОДНИМ запросом
};

// Компактная запись конструкции для запроса: "36 → (35 ‖ 34)".
// Названия из names добавляются в «»; без них — только номера стратагем и id стратегий.
struct ConstructionNames {
    std::map<core::StratagemId, std::string> stratagems;
    std::map<core::StrategyId, std::string> strategies;
};
std::string describeConstruction(const core::Construction& c, const ConstructionNames& names = {});

// ---- Сборка запроса ----

struct BuiltRequest {
    core::LlmRequest request;   // payload_json: {"system","user","max_output_tokens","timeout_ms","response_format":"json"}
    bool input_truncated = false;
    int request_chars = 0;
};

enum class BuildError { TooLarge, BadPrompt };

std::variant<BuiltRequest, BuildError> buildMode4Request(const LlmCheckConfig&, const PromptTemplate&,
                                                         const Mode4Input&, const core::GameConfig::Scoring&);
std::variant<BuiltRequest, BuildError> buildMode5Request(const LlmCheckConfig&, const PromptTemplate&,
                                                         const Mode5Input&, const core::GameConfig::Scoring&);

// ---- Результат проверки (contracts.md 8.3) ----

struct CriterionScore {
    std::string criterion_id; // ключ из config.scoring.mode4_weights / mode5_weights
    int score = 0;            // в шкале scale_min..scale_max
    std::string explanation;  // текст LLM
};

struct ScoredCheck {
    int total = 0;
    std::vector<CriterionScore> criteria;
    std::optional<CriterionScore> plan_matches_strategy; // отдельно, в total не входит
    std::string feedback;                                // разбор наставника
    std::optional<std::string> analysis_feedback, elements_feedback, plan_feedback; // режим 5
};

// Взвешенное среднее по весам режима; результат в шкале config.scoring (Q-05: формула временная).
int computeTotal(const std::vector<CriterionScore>& criteria, const std::map<std::string, double>& weights,
                 const core::GameConfig::Scoring& scoring);

// Разбор ответа LLM: JSON (допускается обёртка ```json ... ```). Нет критерия из весов,
// неверный тип или ответ длиннее max_response_chars → nullopt.
std::optional<ScoredCheck> parseScoredCheck(const std::string& content, int mode, const LlmCheckConfig&,
                                            const core::GameConfig::Scoring&);

// ---- Проверяющий ----

enum class CheckFailure { Disabled, Unavailable, Timeout, BadFormat, InsufficientTokens, TooLarge, BadPrompt };

struct CheckOutcome {
    std::optional<ScoredCheck> result;
    std::optional<CheckFailure> failure; // при ошибке введённое игроком не теряется: оно у вызывающей стороны
    bool input_truncated = false;
};

class LlmChecker {
public:
    // wallet может быть nullptr (токены не учитываются).
    LlmChecker(LlmCheckConfig cfg, core::GameConfig::Scoring scoring, core::LlmProvider& provider,
               core::TokenWallet* wallet = nullptr);

    bool enabled() const { return cfg_.enabled; }
    CheckOutcome checkMode4(const PromptTemplate&, const Mode4Input&);
    CheckOutcome checkMode5(const PromptTemplate&, const Mode5Input&);

private:
    CheckOutcome run(const PromptTemplate&, int mode, const std::variant<BuiltRequest, BuildError>& built);

    LlmCheckConfig cfg_;
    core::GameConfig::Scoring scoring_;
    core::LlmProvider& provider_;
    core::TokenWallet* wallet_;
};

// Ключи стоимости в config.token_costs.
inline const char* featureForMode(int mode) { return mode == 5 ? "mode5_check" : "mode4_feedback"; }

} // namespace p36::modes::llm
