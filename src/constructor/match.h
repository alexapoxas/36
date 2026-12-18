// Сверка конструкции с базой №3 (contracts.md, 5.4). Перебор и генерация комбинаций запрещены:
// конструкция сравнивается только с описанными записями базы. Пустой результат = «не описано», не «невозможно».
#pragma once

#include <set>
#include <string>
#include <vector>

#include "core/config.h"
#include "core/content.h"
#include "core/model.h"

namespace p36::constructor {

using core::Construction;
using core::ContentRepository;

struct MatchPolicy { // флаги — из config.construction_match (A-10, W-01)
    bool parallel_order_matters = false;
    bool flatten_nested_blocks = true;
    bool expand_strategy_leaves = false;

    static MatchPolicy fromConfig(const core::GameConfig& c) {
        return {c.construction_match.parallel_order_matters, c.construction_match.flatten_nested_blocks,
                c.construction_match.expand_strategy_leaves};
    }
};

// Каноническая строка конструкции: равные строки = эквивалентные конструкции.
std::string canonical(const Construction& c, const ContentRepository& repo, const MatchPolicy& policy);
bool equivalent(const Construction& a, const Construction& b, const ContentRepository& repo, const MatchPolicy& policy);

struct MatchResult { std::vector<core::StrategyId> matches; };
MatchResult findStrategies(const Construction& c, const ContentRepository& repo, const MatchPolicy& policy);
bool matchesReference(const Construction& user, const Construction& reference, const ContentRepository& repo,
                      const MatchPolicy& policy);

// Все стратагемы конструкции, стратегии-листы раскрываются по базе (для запрета повторов).
std::vector<core::StratagemId> stratagemsOf(const Construction& c, const ContentRepository& repo);

} // namespace p36::constructor
