// ContentRepository — три общие базы, только чтение (contracts.md, 3.1).
// Загрузка из текста JSON: чтение файлов (ресурсы Qt, диск) — дело вызывающей стороны.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "log.h"
#include "model.h"

namespace p36::core {

class ContentRepository {
public:
    // Ошибки данных не роняют приложение: запись пропускается, событие — в log.
    void load(const std::string& stratagemsJson, const std::string& situationsJson,
              const std::string& strategiesJson, Log& log);

    const std::vector<Stratagem>& stratagems() const { return stratagems_; } // по возрастанию id
    const Stratagem* stratagem(StratagemId id) const;
    const Situation* situation(const SituationId& id) const;
    const Strategy* strategy(const StrategyId& id) const;
    std::vector<const Situation*> situationsFor(SituationMode mode) const;
    const std::vector<Strategy>& strategies() const { return strategies_; }

private:
    std::vector<Stratagem> stratagems_;
    std::vector<Situation> situations_;
    std::vector<Strategy> strategies_;
    std::map<StratagemId, size_t> stratagemIndex_;
    std::map<SituationId, size_t> situationIndex_;
    std::map<StrategyId, size_t> strategyIndex_;
};

} // namespace p36::core
