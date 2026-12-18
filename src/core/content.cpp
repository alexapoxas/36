#include "content.h"

#include <algorithm>
#include <functional>

#include "json_io.h"

namespace p36::core {

namespace {

template <class T, class F>
void loadArray(const std::string& text, const std::string& source, Log& log, F parse, std::vector<T>& out) {
    auto j = parseJson(text, source, log);
    if (!j) return;
    if (!j->is_array()) {
        log.warn(source + ": ожидается массив");
        return;
    }
    for (const auto& item : *j)
        if (auto rec = parse(item, log)) out.push_back(*rec);
}

bool referencesOk(const Node& n, const ContentRepository& repo) {
    switch (n.type) {
    case NodeType::Stratagem: return repo.stratagem(n.stratagem_id) != nullptr;
    case NodeType::Strategy: return repo.strategy(n.strategy_id) != nullptr;
    default:
        return std::all_of(n.items.begin(), n.items.end(),
                           [&](const Node& c) { return referencesOk(c, repo); });
    }
}

} // namespace

void ContentRepository::load(const std::string& stratagemsJson, const std::string& situationsJson,
                             const std::string& strategiesJson, Log& log) {
    stratagems_.clear();
    situations_.clear();
    strategies_.clear();
    stratagemIndex_.clear();
    situationIndex_.clear();
    strategyIndex_.clear();

    std::vector<Stratagem> st;
    loadArray(stratagemsJson, "stratagems.json", log, stratagemFromJson, st);
    std::sort(st.begin(), st.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
    for (auto& s : st) {
        if (s.id < 1 || s.id > 36 || stratagemIndex_.count(s.id)) {
            log.warn("stratagem " + std::to_string(s.id) + ": неверный или повторный номер, пропущена");
            continue;
        }
        stratagemIndex_[s.id] = stratagems_.size();
        stratagems_.push_back(std::move(s));
    }

    std::vector<Strategy> str;
    loadArray(strategiesJson, "strategies.json", log, strategyFromJson, str);
    for (auto& s : str) {
        if (strategyIndex_.count(s.id)) {
            log.warn("strategy " + s.id + ": повторный id, пропущена");
            continue;
        }
        strategyIndex_[s.id] = strategies_.size();
        strategies_.push_back(std::move(s));
    }

    std::vector<Situation> sit;
    loadArray(situationsJson, "situations.json", log, situationFromJson, sit);
    for (auto& s : sit) {
        if (situationIndex_.count(s.id)) {
            log.warn("situation " + s.id + ": повторный id, пропущена");
            continue;
        }
        situationIndex_[s.id] = situations_.size();
        situations_.push_back(std::move(s));
    }

    // Ссылки между базами: битые конструкции отключают запись/режим.
    std::vector<Strategy> okStrategies;
    for (auto& s : strategies_) {
        if (referencesOk(s.construction, *this)) okStrategies.push_back(s);
        else log.warn("strategy " + s.id + ": ссылка на несуществующий элемент, пропущена");
    }
    strategies_ = std::move(okStrategies);
    strategyIndex_.clear();
    for (size_t i = 0; i < strategies_.size(); ++i) strategyIndex_[strategies_[i].id] = i;

    for (auto& s : situations_) {
        if (s.task_3_2 && !referencesOk(s.task_3_2->reference_solution, *this)) {
            log.warn("situation " + s.id + ": task_3_2 ссылается на несуществующий элемент — режим 3.2 отключён");
            s.task_3_2.reset();
            s.modes.erase(SituationMode::Task32);
        }
        if (s.practice_4 && !referencesOk(s.practice_4->reference_solution, *this)) {
            log.warn("situation " + s.id + ": practice_4 ссылается на несуществующий элемент — эталон отключён");
            s.practice_4.reset();
        }
    }
}

const Stratagem* ContentRepository::stratagem(StratagemId id) const {
    auto it = stratagemIndex_.find(id);
    return it == stratagemIndex_.end() ? nullptr : &stratagems_[it->second];
}

const Situation* ContentRepository::situation(const SituationId& id) const {
    auto it = situationIndex_.find(id);
    return it == situationIndex_.end() ? nullptr : &situations_[it->second];
}

const Strategy* ContentRepository::strategy(const StrategyId& id) const {
    auto it = strategyIndex_.find(id);
    return it == strategyIndex_.end() ? nullptr : &strategies_[it->second];
}

std::vector<const Situation*> ContentRepository::situationsFor(SituationMode mode) const {
    std::vector<const Situation*> out;
    for (const auto& s : situations_)
        if (s.modes.count(mode)) out.push_back(&s);
    return out;
}

} // namespace p36::core
