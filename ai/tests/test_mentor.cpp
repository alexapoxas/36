#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <fstream>
#include <set>
#include <sstream>

#include "core/config.h"
#include "core/lang.h"
#include "core/log.h"
#include "mentor.h"
#include "modes/llm/llm_check.h"

using namespace p36;
using nlohmann::json;

namespace {

std::string slurp(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
const std::string kMain = P36_MAIN_DIR, kAi = P36_AI_DIR;

struct World {
    core::Log log;
    core::ContentRepository repo;
    core::Localizer lang;
    json ai = json::parse(slurp(kAi + "/config/ai_config.json"));
    json game = json::parse(slurp(kMain + "/config/game_config.json"));
    std::unique_ptr<ai::Mentor> mentor;
    World() {
        repo.load(slurp(kMain + "/data/stratagems.json"), slurp(kMain + "/data/situations.json"),
                  slurp(kMain + "/data/strategies.json"), log);
        auto words = json::parse(slurp(kMain + "/lang/ru_ru.json"));
        words.update(json::parse(slurp(kAi + "/lang/ai_ru_ru.json")));
        lang.loadLanguage("ru_ru", words.dump(), log);
        lang.setLanguage("ru_ru");
        for (const auto& key : {"mode4_weights", "mode5_weights"}) game["scoring"][key] = ai["game_config"]["scoring"][key];
        game["llm_check"].update(ai["game_config"]["llm_check"], true);
        mentor = std::make_unique<ai::Mentor>(ai::parseMentorConfig(ai, game), *ai::parsePrompts(slurp(kAi + "/prompts/local_mentor.json")),
                                              repo, constructor::MatchPolicy{}, [this](const std::string& k) { return lang.tr(k); });
    }
};
World& world() { static World w; return w; }

} // namespace

TEST_CASE("запись конструкции читается обратно для всех эталонов базы") {
    auto& w = world();
    modes::llm::ConstructionNames names;
    for (const auto& s : w.repo.stratagems()) names.stratagems[s.id] = w.lang.tr(s.name_key);
    for (const auto& s : w.repo.strategies()) names.strategies[s.id] = w.lang.tr(s.name_key);
    const constructor::MatchPolicy strict{true, false, false};
    int n = 0;
    auto check = [&](const core::Construction& c) {
        const auto back = ai::parseConstruction(modes::llm::describeConstruction(c, names));
        REQUIRE(back);
        CHECK(constructor::equivalent(*back, c, w.repo, strict));
        ++n;
    };
    for (const auto& s : w.repo.situations()) if (s.practice_4) check(s.practice_4->reference_solution);
    for (const auto& s : w.repo.strategies()) {
        core::Construction leaf;
        leaf.type = core::NodeType::Strategy;
        leaf.strategy_id = s.id;
        check(leaf);
    }
    CHECK(n > 100);
}

TEST_CASE("испорченная запись конструкции не принимается") {
    for (const char* bad : {"", "(1 → 2", "(1 → 2 ‖ 3)", "1 2", "«1»", "(1 →)", "123", "1 «без конца"}) CHECK_FALSE(ai::parseConstruction(bad));
}

TEST_CASE("запрос основного приложения доходит до наставника без потерь (режимы 4 и 5)") {
    auto& w = world();
    const auto cfg = modes::llm::parseLlmCheckConfig(w.game);
    const auto scoring = core::parseConfig(w.game.dump()).scoring;
    auto userText = [](const modes::llm::BuiltRequest& r) { return json::parse(r.request.payload_json).at("user").get<std::string>(); };

    const auto p4 = modes::llm::parsePrompt(slurp(kAi + "/prompts/mode4_feedback.json"));
    REQUIRE(p4);
    modes::llm::Mode4Input in4{"Ситуация", "Цель", "Анализ", "(1 → 2)", "Почему", "(2 → 1)", std::string("Мой план\nв две строки")};
    const auto b4 = modes::llm::buildMode4Request(cfg, *p4, in4, scoring);
    REQUIRE(std::holds_alternative<modes::llm::BuiltRequest>(b4));
    const auto f4 = ai::parseFields(userText(std::get<modes::llm::BuiltRequest>(b4)));
    REQUIRE(f4);
    CHECK(f4->mode == 4);
    CHECK(f4->situation == "Ситуация");
    CHECK(f4->reference_solution == "(1 → 2)");
    CHECK(f4->user_solution == "(2 → 1)");
    CHECK(f4->user_plan == "Мой план\nв две строки");

    const auto p5 = modes::llm::parsePrompt(slurp(kAi + "/prompts/mode5_check.json"));
    REQUIRE(p5);
    modes::llm::Mode5Input in5{"Ситуация", "Цель", "Роль", "Анализ", "Мой анализ", "(1 ‖ 2)", "Мой план"};
    const auto b5 = modes::llm::buildMode5Request(cfg, *p5, in5, scoring);
    REQUIRE(std::holds_alternative<modes::llm::BuiltRequest>(b5));
    const auto f5 = ai::parseFields(userText(std::get<modes::llm::BuiltRequest>(b5)));
    REQUIRE(f5);
    CHECK(f5->mode == 5);
    CHECK(f5->user_analysis == "Мой анализ");
    CHECK(f5->user_plan == "Мой план");
    CHECK_FALSE(ai::parseFields("просто текст"));
}

TEST_CASE("ответ наставника принимает разбор основного приложения") {
    auto& w = world();
    const auto cfg = modes::llm::parseLlmCheckConfig(w.game);
    const auto scoring = core::parseConfig(w.game.dump()).scoring;
    ai::CheckResult r;
    r.choice = ai::Level::Partly;
    r.choice_by_reference = true;
    r.missing = {2};
    r.plan = ai::Level::Partly;
    r.steps = {{1, true, 1.0}, {4, false, -3.0}};
    r.goal_ok = true;
    const auto four = modes::llm::parseScoredCheck(w.mentor->toScoredCheckJson(r, 4), 4, cfg, scoring);
    REQUIRE(four);
    CHECK(four->total == w.mentor->score(ai::Level::Partly));
    REQUIRE(four->plan_matches_strategy);
    CHECK(four->plan_matches_strategy->explanation.find("№4") != std::string::npos);
    CHECK(four->feedback.find("№2") != std::string::npos);

    r.analysis = ai::Level::Yes;
    CHECK(modes::llm::parseScoredCheck(w.mentor->toScoredCheckJson(r, 5), 5, cfg, scoring));

    ai::CheckResult noPlan; // план в режиме 4 необязателен
    noPlan.choice = ai::Level::Yes;
    noPlan.choice_by_reference = true;
    const auto res = modes::llm::parseScoredCheck(w.mentor->toScoredCheckJson(noPlan, 4), 4, cfg, scoring);
    REQUIRE(res);
    CHECK_FALSE(res->plan_matches_strategy);
}

TEST_CASE("выбор без плана сверяется с эталоном без модели") {
    auto& w = world();
    ai::LlamaEngine engine(ai::EngineConfig{}); // модель не загружена: обращение к ней дало бы ошибку
    ai::CheckInput in;
    in.mode = 4;
    in.reference_solution = "(1 → 2)";
    const std::pair<const char*, ai::Level> cases[] = {
        {"(1 → 2)", ai::Level::Yes}, {"(2 → 1)", ai::Level::Partly}, {"(5 → 6)", ai::Level::Partly}};
    for (const auto& [solution, level] : cases) {
        in.user_solution = solution;
        const auto r = w.mentor->check(engine, in);
        CHECK(r.error.empty());
        REQUIRE(r.choice);
        CHECK(*r.choice == level);
        CHECK_FALSE(r.plan);
    }
    in.user_plan = "Победить."; // слишком короткий план не засчитывается и модель не занимает
    const auto r = w.mentor->check(engine, in);
    CHECK(r.error.empty());
    REQUIRE(r.plan);
    CHECK(*r.plan == ai::Level::No);
}

TEST_CASE("все тексты, ключи которых есть в коде наставника, есть в языковом файле") {
    auto& w = world();
    const std::string code = slurp(kAi + "/src/mentor.cpp");
    int n = 0;
    for (const char* prefix : {"\"level.", "\"choice.", "\"plan.", "\"analysis.", "\"advice."})
        for (size_t at = code.find(prefix); at != std::string::npos; at = code.find(prefix, at + 1)) {
            const std::string key = "ui.mentor." + code.substr(at + 1, code.find('"', at + 1) - at - 1);
            CHECK_MESSAGE(w.lang.has(key), key);
            ++n;
        }
    CHECK(n > 20);
}
