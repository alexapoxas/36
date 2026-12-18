// Тесты логики режимов без UI: режим 2 и сравнение догадки в режиме 3.
#include <doctest/doctest.h>

#include "modes/learning/recognition.h"
#include "modes/strategies/guess.h"

using namespace p36;
using core::Verdict;
using modes::learning::checkRecognition;
using modes::learning::isRecognitionEligible;

namespace {
core::RecognitionData data(int primary, std::vector<int> additional) {
    core::RecognitionData d;
    d.primary = primary;
    d.additional = std::move(additional);
    d.confusable = {{6, "c.six"}};
    return d;
}
} // namespace

TEST_CASE("режим 2: одна верная стратагема") {
    auto d = data(36, {});
    std::set<int> studied{36, 35};
    CHECK(checkRecognition({36, {}}, d, studied).verdict == Verdict::Correct);
    CHECK(checkRecognition({35, {}}, d, studied).verdict == Verdict::Incorrect);
    CHECK(checkRecognition({36, {35}}, d, studied).verdict == Verdict::PartiallyCorrect); // верная + лишняя
    CHECK(checkRecognition({35, {36}}, d, studied).verdict == Verdict::PartiallyCorrect);
}

TEST_CASE("режим 2: две верные, изучена одна — выбор изученной = правильно, со строкой про неизученную") {
    auto d = data(36, {35});
    auto r = checkRecognition({36, {}}, d, {36});
    CHECK(r.verdict == Verdict::Correct);
    CHECK(r.unstudied_correct_count == 1);
    CHECK(r.correct_studied == std::vector<int>{36});
}

TEST_CASE("режим 2: две верные, изучены обе, выбрана одна = частично") {
    auto d = data(36, {35});
    std::set<int> studied{36, 35};
    CHECK(checkRecognition({36, {}}, d, studied).verdict == Verdict::PartiallyCorrect);
    CHECK(checkRecognition({35, {}}, d, studied).verdict == Verdict::PartiallyCorrect);
    CHECK(checkRecognition({36, {35}}, d, studied).verdict == Verdict::Correct);
    CHECK(checkRecognition({35, {36}}, d, studied).verdict == Verdict::Correct);
    CHECK(checkRecognition({35, {36}}, d, studied).unstudied_correct_count == 0);
}

TEST_CASE("режим 2: путаемые стратагемы объясняются, если выбраны ошибочно") {
    auto d = data(36, {});
    auto r = checkRecognition({6, {}}, d, {36, 6});
    CHECK(r.verdict == Verdict::Incorrect);
    REQUIRE(r.relevant_confusables.size() == 1);
    CHECK(r.relevant_confusables[0].stratagem_id == 6);
}

TEST_CASE("режим 2: ситуация показывается, если изучена хотя бы одна верная") {
    auto d = data(36, {35});
    CHECK(isRecognitionEligible(d, {35}));
    CHECK_FALSE(isRecognitionEligible(d, {1, 2}));
}

TEST_CASE("режим 3: сравнение догадки по ключевым словам") {
    using namespace modes::strategies;
    std::vector<KeywordGroup> g{parseGroup("развед|выведа|сведени", '|'), parseGroup("удар|давл|уязвим", '|'),
                                parseGroup("ширм|прикрыт|маскир", '|')};
    CHECK(normalizeText("ЁЛКА, Разведка!") == "елка разведка");
    CHECK(g[0].synonyms.size() == 3);
    CHECK(compareGuess("Ничего общего", g, 0.4, 0.7) == GuessResult::NotQuite);
    CHECK(compareGuess("Сначала РАЗВЕДКА", g, 0.4, 0.7) == GuessResult::NotQuite); // 1/3 < 0.4
    CHECK(compareGuess("Разведка, потом давление", g, 0.4, 0.7) == GuessResult::Close);
    CHECK(compareGuess("Под прикрытием собрать сведения и ударить по уязвимому месту", g, 0.4, 0.7) ==
          GuessResult::Right);
    CHECK(compareGuess("что угодно", {}, 0.4, 0.7) == GuessResult::NotQuite);
    // Основа сравнивается с началом слова, а не с серединой.
    CHECK(compareGuess("подавление", {parseGroup("давл", '|')}, 0.5, 1.0) == GuessResult::NotQuite);
}
