#include "model.h"

namespace p36::core {

Node Node::stratagem(StratagemId id) {
    Node n;
    n.type = NodeType::Stratagem;
    n.stratagem_id = id;
    return n;
}

Node Node::strategy(const StrategyId& id) {
    Node n;
    n.type = NodeType::Strategy;
    n.strategy_id = id;
    return n;
}

Node Node::block(NodeType type, std::vector<Node> items) {
    Node n;
    n.type = type;
    n.items = std::move(items);
    return n;
}

bool Node::operator==(const Node& o) const {
    if (type != o.type) return false;
    switch (type) {
    case NodeType::Stratagem: return stratagem_id == o.stratagem_id;
    case NodeType::Strategy: return strategy_id == o.strategy_id;
    default: return items == o.items;
    }
}

const char* nodeTypeName(NodeType t) {
    switch (t) {
    case NodeType::Stratagem: return "stratagem";
    case NodeType::Strategy: return "strategy";
    case NodeType::Sequence: return "sequence";
    case NodeType::Parallel: return "parallel";
    }
    return "";
}

std::optional<NodeType> nodeTypeFromName(const std::string& s) {
    if (s == "stratagem") return NodeType::Stratagem;
    if (s == "strategy") return NodeType::Strategy;
    if (s == "sequence") return NodeType::Sequence;
    if (s == "parallel") return NodeType::Parallel;
    return std::nullopt;
}

const char* situationModeName(SituationMode m) {
    switch (m) {
    case SituationMode::Recognition: return "2";
    case SituationMode::Task32: return "3.2";
    case SituationMode::Practice: return "4";
    case SituationMode::Analyst: return "5";
    }
    return "";
}

} // namespace p36::core
