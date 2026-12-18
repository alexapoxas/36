// Тесты ядра: загрузка баз, lang, конфиг, прогресс и правила доступа.
#include <doctest/doctest.h>

#include "core/config.h"
#include "core/content.h"
#include "core/json_io.h"
#include "core/lang.h"
#include "core/progress.h"
#include "core/userdata.h"
#include "helpers.h"

using namespace p36::core;

TEST_CASE("реальные базы, lang и конфиг загружаются без ошибок") {
    Log log;
    ContentRepository repo;
    repo.load(readFile("data/stratagems.json"), readFile("data/situations.json"), readFile("data/strategies.json"), log);
    for (const auto& e : log.entries()) MESSAGE(e);
    CHECK(!repo.stratagems().empty());
    CHECK(log.entries().empty());

    Localizer lang;
    CHECK(lang.loadLanguage("ru_ru", readFile("lang/ru_ru.json"), log));
    for (const auto& s : repo.stratagems()) CHECK(lang.has(s.name_key));

    CHECK_NOTHROW(parseConfig(readFile("config/game_config.json")));
}

TEST_CASE("битые записи пропускаются, приложение не падает") {
    Log log;
    ContentRepository repo;
    repo.load(R"([{"id":1,"name_key":"a.b"},{"id":99,"name_key":"a.c"},{"hanzi":"x"},{"id":1,"name_key":"a.d"}])",
              R"([{"id":"sit_a","modes":["2"]}])",
              R"([{"id":"str_x","name_key":"a.b","construction":{"type":"sequence","items":[{"type":"stratagem","id":1},{"type":"stratagem","id":5}]}},
                  {"id":"str_y","name_key":"a.b","construction":{"type":"parallel","items":[{"type":"stratagem","id":1}]}}])",
              log);
    CHECK(repo.stratagems().size() == 1);       // 99 вне диапазона, без id, повтор
    CHECK(repo.strategies().empty());           // ссылка на 5, блок из одного элемента
    REQUIRE(repo.situation("sit_a"));
    CHECK(repo.situationsFor(SituationMode::Recognition).empty()); // режим 2 без recognition отключён
    CHECK(log.entries().size() >= 5);

    Log log2;
    repo.load("{not json", "[]", "[]", log2);
    CHECK(repo.stratagems().empty());
    CHECK(!log2.entries().empty());
}

TEST_CASE("конструкция: JSON туда и обратно") {
    auto j = json::parse(R"({"type":"sequence","items":[{"type":"stratagem","id":36},
        {"type":"parallel","items":[{"type":"stratagem","id":35},{"type":"strategy","id":"str_a"}]}]})");
    auto c = constructionFromJson(j);
    REQUIRE(c);
    CHECK(constructionToJson(*c) == j);
    CHECK_FALSE(constructionFromJson(json::parse(R"({"type":"sequence","items":[{"type":"stratagem","id":1}]})")));
    CHECK_FALSE(constructionFromJson(json::parse(R"({"type":"loop"})")));
}

TEST_CASE("lang: запасной язык, ключ вместо строки, множественное число") {
    Log log;
    Localizer l;
    l.loadLanguage("ru_ru", R"({"a.b":"Привет","n.one":"{n} стратагема","n.few":"{n} стратагемы","n.many":"{n} стратагем","t":"TODO"})", log);
    l.loadLanguage("en_us", R"({"a.b":"Hello"})", log);
    l.setLanguage("en_us");
    CHECK(l.tr("a.b") == "Hello");
    CHECK(l.trn("n", 1) == "1 стратагема"); // нет в en_us → ru_ru
    l.setLanguage("ru_ru");
    CHECK(l.tr("missing.key") == "missing.key");
    CHECK(l.trn("n", 2) == "2 стратагемы");
    CHECK(l.trn("n", 5) == "5 стратагем");
    CHECK(l.trn("n", 11) == "11 стратагем");
    CHECK(l.trn("n", 21) == "21 стратагема");
    CHECK(l.trn("n", 22) == "22 стратагемы");
    CHECK(l.trn("n", 112) == "112 стратагем");
    CHECK(l.isTodo("t"));
    CHECK_FALSE(l.isTodo("a.b"));
}

TEST_CASE("конфиг: нет ключа — понятная ошибка") {
    auto text = readFile("config/game_config.json");
    auto j = json::parse(text);
    j["unlock"].erase("strategies_min_studied");
    CHECK_THROWS_AS(parseConfig(j.dump()), ConfigError);
    try {
        parseConfig(j.dump());
    } catch (const ConfigError& e) {
        CHECK(std::string(e.what()).find("unlock.strategies_min_studied") != std::string::npos);
    }
}

TEST_CASE("доступ к разделам по правилам альфы") {
    const auto cfg = parseConfig(readFile("config/game_config.json"));
    ProgressService p(cfg);
    CHECK(p.isUnlocked(Section::Study));
    CHECK_FALSE(p.isUnlocked(Section::Recognition));
    CHECK_FALSE(p.isUnlocked(Section::Strategies));
    CHECK_FALSE(p.isUnlocked(Section::Practice));
    CHECK_FALSE(p.isUnlocked(Section::Game));

    CHECK(p.setStudied(36, true));
    CHECK_FALSE(p.setStudied(36, true));
    CHECK(p.isUnlocked(Section::Recognition));
    CHECK_FALSE(p.isUnlocked(Section::Strategies));
    p.setStudied(35, true);
    CHECK(p.isUnlocked(Section::Strategies));

    CHECK(p.onStrategyFound("str_a", FoundIn::Mode31));
    CHECK_FALSE(p.onStrategyFound("str_a", FoundIn::Mode32)); // место первой находки не меняется
    CHECK(p.get().opened_strategies.at("str_a") == "3.1");
    CHECK(p.isUnlocked(Section::Practice));
    CHECK_FALSE(p.isUnlocked(Section::Game));
    p.onPracticeCompleted("sit_x");
    CHECK(p.isUnlocked(Section::Game));

    // Отметку «Изучено» можно снять; открытые стратегии остаются.
    CHECK(p.setStudied(35, false));
    CHECK_FALSE(p.isUnlocked(Section::Strategies));
    CHECK(p.isStrategyOpened("str_a"));
}

TEST_CASE("прогресс: сохранение и загрузка с версией формата") {
    const auto cfg = parseConfig(readFile("config/game_config.json"));
    ProgressService p(cfg);
    p.setStudied(36, true);
    p.onStrategyFound("str_a", FoundIn::Mode4);
    p.setMode2Result("sit_a", Verdict::PartiallyCorrect);
    p.setMode2Result("sit_b", Verdict::Correct);
    p.setMode2Result("sit_b", Verdict::Incorrect); // хранится только последний
    p.onPracticeCompleted("sit_c");
    const auto text = progressToJson(p.get());
    CHECK(text.find("\"schema_version\": 1") != std::string::npos);

    auto back = progressFromJson(text);
    CHECK(back.studied == p.get().studied);
    CHECK(back.opened_strategies == p.get().opened_strategies);
    CHECK(back.mode2_last == p.get().mode2_last);
    CHECK(back.practices_completed == p.get().practices_completed);

    ProgressService q(cfg);
    q.set(back);
    auto st = q.mode2Stats();
    CHECK(st.correct == 0);
    CHECK(st.partial == 1);
    CHECK(st.incorrect == 1);

    CHECK(progressFromJson("").studied.empty());
    CHECK(progressFromJson(R"({"schema_version":999,"studied":[1]})").studied.empty());
}

TEST_CASE("личные конструкции и аналитика: сохранение отдельно от базы") {
    UserConstruction u;
    u.id = "uc_1";
    u.name = "Моя";
    u.icon_id = "user_01";
    u.construction = Node::block(NodeType::Parallel, {Node::stratagem(36), Node::stratagem(35)});
    u.derived_from = "str_a";
    auto back = constructionsFromJson(constructionsToJson({u}));
    REQUIRE(back.size() == 1);
    CHECK(back[0].construction == u.construction);
    CHECK(back[0].derived_from == u.derived_from);
    CHECK(back[0].icon_id == "user_01");

    AnalyticsRecord r;
    r.id = "a1";
    r.mode = 5;
    r.situation = "sit_x";
    r.analysis = "анализ";
    r.plan = "план";
    r.construction = Node::stratagem(36);
    auto rb = analyticsFromJson(analyticsToJson({r}));
    REQUIRE(rb.size() == 1);
    CHECK(rb[0].analysis == "анализ");
    CHECK(rb[0].mode == 5);
}
