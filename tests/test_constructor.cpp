// Тесты конструктора: операции редактора и сверка с базой №3.
#include <doctest/doctest.h>

#include "constructor/editor.h"
#include "constructor/match.h"
#include "core/content.h"

using namespace p36::core;
using namespace p36::constructor;

namespace {

const char* kStratagems = R"([
 {"id":1,"name_key":"s.a"},{"id":2,"name_key":"s.a"},{"id":3,"name_key":"s.a"},
 {"id":34,"name_key":"s.a"},{"id":35,"name_key":"s.a"},{"id":36,"name_key":"s.a"}])";
const char* kStrategies = R"([
 {"id":"str_seq","name_key":"x.y","construction":{"type":"sequence","items":[{"type":"stratagem","id":1},{"type":"stratagem","id":2}]}},
 {"id":"str_par","name_key":"x.y","construction":{"type":"parallel","items":[{"type":"stratagem","id":36},{"type":"stratagem","id":35}]}},
 {"id":"str_mix","name_key":"x.y","construction":{"type":"sequence","items":[
    {"type":"parallel","items":[{"type":"stratagem","id":36},{"type":"stratagem","id":35}]},{"type":"stratagem","id":34}]}},
 {"id":"str_nested","name_key":"x.y","construction":{"type":"parallel","items":[
    {"type":"sequence","items":[{"type":"stratagem","id":1},{"type":"stratagem","id":2}]},{"type":"stratagem","id":3}]}}
])";

ContentRepository makeRepo() {
    ContentRepository repo;
    Log log;
    repo.load(kStratagems, "[]", kStrategies, log);
    REQUIRE(log.entries().empty());
    return repo;
}

Node s(int id) { return Node::stratagem(id); }

} // namespace

TEST_CASE("сверка: последовательность важна, порядок в параллельном блоке — нет") {
    auto repo = makeRepo();
    MatchPolicy p;
    auto seq12 = Node::block(NodeType::Sequence, {s(1), s(2)});
    auto seq21 = Node::block(NodeType::Sequence, {s(2), s(1)});
    auto par12 = Node::block(NodeType::Parallel, {s(1), s(2)});
    CHECK(findStrategies(seq12, repo, p).matches == std::vector<StrategyId>{"str_seq"});
    CHECK(findStrategies(seq21, repo, p).matches.empty()); // «не описано», а не «невозможно»
    CHECK(findStrategies(par12, repo, p).matches.empty());
    CHECK(findStrategies(Node::block(NodeType::Parallel, {s(35), s(36)}), repo, p).matches ==
          std::vector<StrategyId>{"str_par"});

    // Вложенные однотипные блоки схлопываются.
    auto nested = Node::block(NodeType::Sequence,
                              {Node::block(NodeType::Parallel, {Node::block(NodeType::Parallel, {s(35), s(36)}), }), s(34)});
    // (блок из одного элемента в nested нарушает инвариант, поэтому строим корректно:)
    nested = Node::block(NodeType::Sequence, {Node::block(NodeType::Parallel, {s(35), s(36)}), s(34)});
    CHECK(findStrategies(nested, repo, p).matches == std::vector<StrategyId>{"str_mix"});
    auto deep = Node::block(NodeType::Sequence, {Node::block(NodeType::Sequence, {s(1), s(2)}), s(3)});
    auto flat = Node::block(NodeType::Sequence, {s(1), s(2), s(3)});
    CHECK(equivalent(deep, flat, repo, p));

    // Стратегия-лист не разворачивается (A-10) — флаг меняет поведение.
    auto withLeaf = Node::block(NodeType::Sequence, {Node::strategy("str_seq"), s(3)});
    CHECK_FALSE(equivalent(withLeaf, flat, repo, p));
    MatchPolicy expand = p;
    expand.expand_strategy_leaves = true;
    CHECK(equivalent(withLeaf, flat, repo, expand));

    MatchPolicy ordered = p;
    ordered.parallel_order_matters = true;
    CHECK(findStrategies(Node::block(NodeType::Parallel, {s(35), s(36)}), repo, ordered).matches.empty());
}

TEST_CASE("редактор: шаги, параллельный блок, перенос целиком, удаление") {
    auto repo = makeRepo();
    ConstructionEditor ed(repo, false);
    CHECK_FALSE(ed.toConstruction());
    CHECK(ed.insertStep(0, s(36)) == EditError::None);
    CHECK(*ed.toConstruction() == s(36));
    CHECK(ed.addToBlock(0, s(35)) == EditError::None);
    CHECK(*ed.toConstruction() == Node::block(NodeType::Parallel, {s(36), s(35)}));
    CHECK(ed.insertStep(1, s(34)) == EditError::None);
    CHECK(findStrategies(*ed.toConstruction(), repo, {}).matches == std::vector<StrategyId>{"str_mix"});

    // Вставка в середину.
    CHECK(ed.insertStep(1, s(1)) == EditError::None);
    REQUIRE(ed.steps().size() == 3);
    CHECK(ed.steps()[1].elements[0] == s(1));

    // Параллельный блок переносится целиком.
    CHECK(ed.moveStep(0, 2) == EditError::None);
    CHECK(ed.steps()[2].elements.size() == 2);
    CHECK(ed.steps()[0].elements[0] == s(1));
    CHECK(ed.moveStep(5, 0) == EditError::InvalidIndex);

    // Связь: последовательно → параллельно и обратно.
    CHECK(ed.joinWithNext(0) == EditError::None); // [1,34] [36,35]
    CHECK(ed.steps().size() == 2);
    CHECK(ed.steps()[0].isParallel());
    CHECK(ed.splitAfter(0, 0) == EditError::None); // [1] [34] [36,35]
    CHECK(ed.steps().size() == 3);
    CHECK(ed.splitAfter(0, 0) == EditError::InvalidIndex);

    // Удаление: пустой шаг исчезает, блок из одного элемента становится одиночным шагом.
    CHECK(ed.removeElement(0, 0) == EditError::None);
    CHECK(ed.steps().size() == 2);
    CHECK(ed.removeElement(1, 1) == EditError::None);
    CHECK(*ed.toConstruction() == Node::block(NodeType::Sequence, {s(34), s(36)}));
}

TEST_CASE("редактор: повтор стратагемы запрещён, в том числе внутри стратегии") {
    auto repo = makeRepo();
    ConstructionEditor ed(repo, false);
    ed.insertStep(0, s(1));
    CHECK(ed.insertStep(1, s(1)) == EditError::RepeatedStratagem);
    CHECK(ed.addToBlock(0, Node::strategy("str_seq")) == EditError::RepeatedStratagem);
    CHECK(ed.insertStep(1, Node::strategy("str_par")) == EditError::None);
    CHECK(ed.insertStep(2, s(36)) == EditError::RepeatedStratagem);

    ConstructionEditor free(repo, true);
    free.insertStep(0, s(1));
    CHECK(free.insertStep(1, s(1)) == EditError::None);
}

TEST_CASE("редактор: доступны только изученные стратагемы и открытые стратегии") {
    auto repo = makeRepo();
    ConstructionEditor ed(repo, false);
    Availability a;
    a.stratagems = {36};
    a.strategies = {"str_seq"};
    ed.setAvailability(a);
    CHECK(ed.insertStep(0, s(35)) == EditError::NotAvailable);
    CHECK(ed.insertStep(0, s(36)) == EditError::None);
    CHECK(ed.insertStep(1, Node::strategy("str_par")) == EditError::NotAvailable);
    CHECK(ed.insertStep(1, Node::strategy("str_seq")) == EditError::None);
}

TEST_CASE("редактор: загрузка официальной конструкции и её изменение не трогает базу") {
    auto repo = makeRepo();
    ConstructionEditor ed(repo, false);
    const auto* mix = repo.strategy("str_mix");
    REQUIRE(mix);
    CHECK(ed.load(mix->construction));
    CHECK(*ed.toConstruction() == mix->construction);
    ed.splitAfter(0, 0); // параллель → последовательность
    CHECK(*ed.toConstruction() != mix->construction);
    CHECK(repo.strategy("str_mix")->construction.items[0].type == NodeType::Parallel);

    CHECK_FALSE(ed.load(repo.strategy("str_nested")->construction)); // глубже двух уровней
    CHECK(ed.load(Node::block(NodeType::Sequence, {Node::block(NodeType::Sequence, {s(1), s(2)}), s(3)})));
    CHECK(ed.steps().size() == 3);
}
