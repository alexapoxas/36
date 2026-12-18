#include "match.h"

#include <algorithm>

namespace p36::constructor {

using core::Node;
using core::NodeType;

namespace {

void collectCanon(const Node& n, const ContentRepository& repo, const MatchPolicy& p, NodeType parentType,
                  std::vector<std::string>& out, int depth);

std::string canonImpl(const Node& n, const ContentRepository& repo, const MatchPolicy& p, int depth) {
    if (depth > 32) return "!"; // защита от циклических ссылок стратегий
    switch (n.type) {
    case NodeType::Stratagem: return "s" + std::to_string(n.stratagem_id);
    case NodeType::Strategy:
        if (p.expand_strategy_leaves)
            if (const auto* s = repo.strategy(n.strategy_id)) return canonImpl(s->construction, repo, p, depth + 1);
        return "S:" + n.strategy_id;
    default: {
        std::vector<std::string> parts;
        for (const auto& c : n.items) collectCanon(c, repo, p, n.type, parts, depth + 1);
        if (n.type == NodeType::Parallel && !p.parallel_order_matters) std::sort(parts.begin(), parts.end());
        std::string out = n.type == NodeType::Sequence ? "seq(" : "par(";
        for (size_t i = 0; i < parts.size(); ++i) out += (i ? "," : "") + parts[i];
        return out + ")";
    }
    }
}

void collectCanon(const Node& n, const ContentRepository& repo, const MatchPolicy& p, NodeType parentType,
                  std::vector<std::string>& out, int depth) {
    const Node* node = &n;
    if (p.expand_strategy_leaves && n.type == NodeType::Strategy)
        if (const auto* s = repo.strategy(n.strategy_id)) node = &s->construction;
    if (p.flatten_nested_blocks && !node->isLeaf() && node->type == parentType) {
        for (const auto& c : node->items) collectCanon(c, repo, p, parentType, out, depth + 1);
        return;
    }
    out.push_back(canonImpl(*node, repo, p, depth));
}

void collectStratagems(const Node& n, const ContentRepository& repo, std::vector<core::StratagemId>& out, int depth) {
    if (depth > 32) return;
    switch (n.type) {
    case NodeType::Stratagem: out.push_back(n.stratagem_id); break;
    case NodeType::Strategy:
        if (const auto* s = repo.strategy(n.strategy_id)) collectStratagems(s->construction, repo, out, depth + 1);
        break;
    default:
        for (const auto& c : n.items) collectStratagems(c, repo, out, depth + 1);
    }
}

} // namespace

std::string canonical(const Construction& c, const ContentRepository& repo, const MatchPolicy& policy) {
    return canonImpl(c, repo, policy, 0);
}

bool equivalent(const Construction& a, const Construction& b, const ContentRepository& repo, const MatchPolicy& policy) {
    return canonical(a, repo, policy) == canonical(b, repo, policy);
}

MatchResult findStrategies(const Construction& c, const ContentRepository& repo, const MatchPolicy& policy) {
    MatchResult r;
    const auto key = canonical(c, repo, policy);
    for (const auto& s : repo.strategies())
        if (canonical(s.construction, repo, policy) == key) r.matches.push_back(s.id);
    return r;
}

bool matchesReference(const Construction& user, const Construction& reference, const ContentRepository& repo,
                      const MatchPolicy& policy) {
    return equivalent(user, reference, repo, policy);
}

std::vector<core::StratagemId> stratagemsOf(const Construction& c, const ContentRepository& repo) {
    std::vector<core::StratagemId> out;
    collectStratagems(c, repo, out, 0);
    return out;
}

} // namespace p36::constructor
