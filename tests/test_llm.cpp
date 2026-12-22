// Заготовка LLM-проверки режимов 4–5 (0.0.35): выключена по умолчанию, лимиты, разбор ответа.
// Настоящей LLM нет: провайдер — подставной, считает вызовы.
#include <doctest/doctest.h>

#include "core/config.h"
#include "helpers.h"
#include "modes/llm/llm_check.h"

using namespace p36;
using namespace p36::modes::llm;

namespace {

struct FakeProvider final : core::LlmProvider {
    bool up = true;
    std::string answer;
    std::optional<core::LlmError> error;
    int calls = 0;
    core::LlmRequest last;
    bool available() const override { return up; }
    std::variant<core::LlmResponse, core::LlmError> complete(const core::LlmRequest& r) override {
        ++calls;
        last = r;
        if (error) return *error;
        return core::LlmResponse{answer};
    }
};

core::GameConfig gameConfig() { return core::parseConfig(readFile("config/game_config.json")); }
LlmCheckConfig llmConfig() { return parseLlmCheckConfig(readFile("config/game_config.json")); }
PromptTemplate prompt(const char* file) {
    auto p = parsePrompt(readFile(std::string("prompts/") + file));
    REQUIRE(p);
    return *p;
}

Mode4Input mode4() {
    Mode4Input in;
    in.situation = "Ситуация";
    in.goal = "Цель";
    in.prepared_analysis = "Анализ";
    in.reference_solution = "36";
    in.reference_explanation = "Почему";
    in.user_solution = "(36 → 35)";
    return in;
}

Mode5Input mode5() {
    Mode5Input in;
    in.situation = "Ситуация";
    in.goal = "Цель";
    in.briefing = "Роль";
    in.prepared_analysis = "Анализ";
    in.user_analysis = "Моя аналитика";
    in.user_elements = "(36 ‖ 35)";
    in.user_plan = "Мой план";
    return in;
}

const char* kMode4Answer = R"(```json
{"criteria": {"opportunity_search": {"score": 80, "explanation": "a"},
              "choice_justification": {"score": 60, "explanation": "b"},
              "construction_logic": {"score": 70, "explanation": "c"}},
 "plan_matches_strategy": {"score": 1, "explanation": "d"},
 "feedback": "разбор"}
```)";

const char* kMode5Answer = R"({"criteria": {
  "analysis_quality": {"score": 50, "explanation": "a"}, "opportunity_search": {"score": 50, "explanation": "a"},
  "choice_justification": {"score": 50, "explanation": "a"}, "construction_logic": {"score": 50, "explanation": "a"},
  "plan_quality": {"score": 100, "explanation": "a"}},
 "plan_matches_strategy": {"score": 1, "explanation": "план не по стратегии"},
 "analysis_feedback": "x", "elements_feedback": "y", "plan_feedback": "z", "feedback": "общий"})";

} // namespace

TEST_CASE("0.0.38: LLM в конфиге — тестовое подключение (ответ А8), поля Messages API заданы") {
    auto cfg = llmConfig();
    CHECK(cfg.enabled);
    CHECK(cfg.provider == "bot"); // 0.2.0: по умолчанию проверяет бот на телефоне
    for (const char* id : {"bot", "claude", "openai", "deepseek", "custom"}) REQUIRE(cfg.providers.count(id));
    CHECK(cfg.providers.at("claude").api == "anthropic");
    CHECK(cfg.providers.at("deepseek").api == "openai");
    for (const char* id : {"claude", "openai", "deepseek"}) {
        CHECK(cfg.providers.at(id).url.rfind("https://", 0) == 0);
        CHECK_FALSE(cfg.providers.at(id).model.empty());
    }
    CHECK(cfg.providers.at("custom").url.empty()); // адрес и модель вводит игрок
    CHECK_FALSE(cfg.api_version.empty());
    CHECK(cfg.max_request_chars > 0);
    CHECK(cfg.max_user_field_chars > 0);
}

TEST_CASE("LLM-заготовка: выключенная проверка не обращается к провайдеру") {
    FakeProvider fake;
    fake.answer = kMode4Answer;
    auto off = llmConfig();
    off.enabled = false; // выключатель config.llm_check.enabled
    LlmChecker checker(off, gameConfig().scoring, fake);
    auto r4 = checker.checkMode4(prompt("mode4_feedback.json"), mode4());
    auto r5 = checker.checkMode5(prompt("mode5_check.json"), mode5());
    CHECK(r4.failure == CheckFailure::Disabled);
    CHECK(r5.failure == CheckFailure::Disabled);
    CHECK(fake.calls == 0);
}

TEST_CASE("LLM-заготовка: шаблоны из prompts/ собираются без лишних полей и в пределах лимита") {
    auto cfg = llmConfig();
    auto sc = gameConfig().scoring;
    auto b4 = buildMode4Request(cfg, prompt("mode4_feedback.json"), mode4(), sc);
    REQUIRE(std::holds_alternative<BuiltRequest>(b4));
    const auto& req = std::get<BuiltRequest>(b4);
    CHECK(req.request.prompt_id == "mode4_feedback");
    CHECK(req.request_chars <= cfg.max_request_chars);
    auto payload = nlohmann::json::parse(req.request.payload_json);
    CHECK(payload["user"].get<std::string>().find("(36 → 35)") != std::string::npos);
    CHECK(payload["system"].get<std::string>().find("{{") == std::string::npos);
    CHECK(payload["max_output_tokens"] == cfg.max_output_tokens);

    auto b5 = buildMode5Request(cfg, prompt("mode5_check.json"), mode5(), sc);
    REQUIRE(std::holds_alternative<BuiltRequest>(b5));
    // Шаблон режима 4 для режима 5 не подходит.
    CHECK(std::get<BuildError>(buildMode5Request(cfg, prompt("mode4_feedback.json"), mode5(), sc)) ==
          BuildError::BadPrompt);
}

TEST_CASE("LLM-заготовка: худший случай (все поля по максимуму) укладывается в max_request_chars") {
    auto cfg = llmConfig();
    auto sc = gameConfig().scoring;
    const std::string huge(30000, 'a');
    auto in = mode5();
    in.situation = in.goal = in.briefing = in.prepared_analysis = huge;
    in.user_analysis = in.user_elements = in.user_plan = huge;
    auto b = buildMode5Request(cfg, prompt("mode5_check.json"), in, sc);
    REQUIRE(std::holds_alternative<BuiltRequest>(b));
    CHECK(std::get<BuiltRequest>(b).input_truncated);
    CHECK(std::get<BuiltRequest>(b).request_chars <= cfg.max_request_chars);
}

TEST_CASE("LLM-заготовка: обрезка считает символы, а не байты, и не рвёт UTF-8") {
    auto cfg = llmConfig();
    cfg.max_user_field_chars = 3;
    auto in = mode4();
    in.user_text = "абвгд";
    auto b = buildMode4Request(cfg, prompt("mode4_feedback.json"), in, gameConfig().scoring);
    REQUIRE(std::holds_alternative<BuiltRequest>(b));
    auto user = nlohmann::json::parse(std::get<BuiltRequest>(b).request.payload_json)["user"].get<std::string>();
    CHECK(user.find("абв […]") != std::string::npos);
    CHECK(user.find("абвг") == std::string::npos);
}

TEST_CASE("LLM-заготовка: слишком большой запрос не отправляется") {
    FakeProvider fake;
    auto cfg = llmConfig();
    cfg.enabled = true;
    cfg.max_request_chars = 50;
    LlmChecker checker(cfg, gameConfig().scoring, fake);
    auto r = checker.checkMode4(prompt("mode4_feedback.json"), mode4());
    CHECK(r.failure == CheckFailure::TooLarge);
    CHECK(fake.calls == 0);
}

TEST_CASE("LLM-заготовка: режим 4 — разбор ответа, общий балл без «соответствия плана»") {
    FakeProvider fake;
    fake.answer = kMode4Answer;
    auto cfg = llmConfig();
    cfg.enabled = true;
    LlmChecker checker(cfg, gameConfig().scoring, fake);
    auto r = checker.checkMode4(prompt("mode4_feedback.json"), mode4());
    REQUIRE(r.result);
    CHECK(fake.calls == 1);
    CHECK(r.result->total == 70); // (80 + 60 + 70) / 3; plan_matches_strategy = 1 не учитывается
    REQUIRE(r.result->plan_matches_strategy);
    CHECK(r.result->plan_matches_strategy->score == 1);
    CHECK(r.result->feedback == "разбор");
}

TEST_CASE("LLM-заготовка: режим 5 — три части одним запросом, оценки раздельно") {
    FakeProvider fake;
    fake.answer = kMode5Answer;
    auto cfg = llmConfig();
    cfg.enabled = true;
    LlmChecker checker(cfg, gameConfig().scoring, fake);
    auto r = checker.checkMode5(prompt("mode5_check.json"), mode5());
    REQUIRE(r.result);
    CHECK(fake.calls == 1);
    auto user = nlohmann::json::parse(fake.last.payload_json)["user"].get<std::string>();
    CHECK(user.find("Моя аналитика") != std::string::npos);
    CHECK(user.find("(36 ‖ 35)") != std::string::npos);
    CHECK(user.find("Мой план") != std::string::npos);
    CHECK(r.result->total == 60); // (50*4 + 100) / 5
    CHECK(r.result->analysis_feedback == "x");
    CHECK(r.result->elements_feedback == "y");
    CHECK(r.result->plan_feedback == "z");
}

TEST_CASE("LLM-заготовка: неверный ответ и ошибки провайдера не теряют ввод и дают понятную ошибку") {
    auto cfg = llmConfig();
    cfg.enabled = true;
    auto sc = gameConfig().scoring;
    auto p = prompt("mode5_check.json");

    FakeProvider noJson;
    noJson.answer = "не JSON";
    CHECK(LlmChecker(cfg, sc, noJson).checkMode5(p, mode5()).failure == CheckFailure::BadFormat);

    FakeProvider missingPart; // в режиме 5 нет отзыва по плану
    missingPart.answer = R"({"criteria": {}, "feedback": "x"})";
    CHECK(LlmChecker(cfg, sc, missingPart).checkMode5(p, mode5()).failure == CheckFailure::BadFormat);

    FakeProvider down;
    down.up = false;
    CHECK(LlmChecker(cfg, sc, down).checkMode5(p, mode5()).failure == CheckFailure::Unavailable);
    CHECK(down.calls == 0);

    FakeProvider timeout;
    timeout.error = core::LlmError::Timeout;
    CHECK(LlmChecker(cfg, sc, timeout).checkMode5(p, mode5()).failure == CheckFailure::Timeout);

    FakeProvider tooLong;
    tooLong.answer = std::string(cfg.max_response_chars + 1, ' ') + kMode5Answer;
    CHECK(LlmChecker(cfg, sc, tooLong).checkMode5(p, mode5()).failure == CheckFailure::BadFormat);
}

TEST_CASE("LLM-заготовка: баллы приводятся к шкале конфига") {
    auto sc = gameConfig().scoring;
    std::vector<CriterionScore> c{{"opportunity_search", 100, ""}, {"choice_justification", 1, ""}};
    std::map<std::string, double> w{{"opportunity_search", 3}, {"choice_justification", 1}};
    CHECK(computeTotal(c, w, sc) == 75); // (300 + 1) / 4 = 75.25
    CHECK(computeTotal({}, w, sc) == sc.scale_min);
}

TEST_CASE("LLM-заготовка: запись конструкции для запроса") {
    using core::Node;
    using core::NodeType;
    auto c = Node::block(NodeType::Sequence,
                         {Node::stratagem(36), Node::block(NodeType::Parallel, {Node::stratagem(35), Node::strategy("str_x")})});
    CHECK(describeConstruction(c) == "(36 → (35 ‖ str_x))");
    ConstructionNames n;
    n.stratagems[36] = "Бегство";
    CHECK(describeConstruction(Node::stratagem(36), n) == "36 «Бегство»");
}

TEST_CASE("LLM-заготовка: режим 4 может уйти в минус по токенам, режим 5 — нет") {
    auto cfg = llmConfig();
    cfg.enabled = true;
    auto gc = gameConfig();
    auto costs = gc.token_costs;
    costs["mode4_feedback"] = 5;
    costs["mode5_check"] = 5;
    core::ConfigTokenWallet wallet(costs); // баланс 0

    FakeProvider f4;
    f4.answer = kMode4Answer;
    auto r4 = LlmChecker(cfg, gc.scoring, f4, &wallet).checkMode4(prompt("mode4_feedback.json"), mode4());
    CHECK(r4.result);
    CHECK(wallet.balance() == doctest::Approx(-5));

    FakeProvider f5;
    f5.answer = kMode5Answer;
    auto r5 = LlmChecker(cfg, gc.scoring, f5, &wallet).checkMode5(prompt("mode5_check.json"), mode5());
    CHECK(r5.failure == CheckFailure::InsufficientTokens);
    CHECK(f5.calls == 0);
}
