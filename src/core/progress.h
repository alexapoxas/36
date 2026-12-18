// Прогресс игрока и правила доступа (contracts.md, 7; альфа: docs/alpha-decisions.md, 2).
// Хранится локально на устройстве; формат — JSON с полем schema_version.
#pragma once

#include <map>
#include <set>
#include <string>

#include "config.h"
#include "model.h"

namespace p36::core {

enum class Verdict { Correct, PartiallyCorrect, Incorrect };
const char* verdictName(Verdict v); // "correct" | "partial" | "incorrect"

enum class FoundIn { Mode31, Mode32, Mode4, Mode5 };
const char* foundInName(FoundIn f); // "3.1" | "3.2" | "4" | "5"

// Разделы и вкладки, доступ к которым зависит от прогресса.
enum class Section { Study, Recognition, Strategies, Practice, Game };

struct Availability { // contracts.md, 5.2
    std::set<StratagemId> stratagems;
    std::set<StrategyId> strategies;
};

struct Progress {
    static constexpr int kSchemaVersion = 1; // версия формата файла прогресса
    int schema_version = kSchemaVersion;
    std::string profile_id = "local";
    std::set<StratagemId> studied;
    std::map<StrategyId, std::string> opened_strategies; // id → где найдена ("3.1", "3.2", "4", "5")
    std::map<SituationId, Verdict> mode2_last;            // только последний результат
    std::set<SituationId> practices_completed;            // режим 4: задания, по которым отправлено решение
};

std::string progressToJson(const Progress& p);
// Пустой или битый текст → новый прогресс. Неизвестные поля игнорируются; версия новее текущей → новый прогресс.
Progress progressFromJson(const std::string& text);

class ProgressService {
public:
    explicit ProgressService(const GameConfig& config) : config_(config) {}

    const Progress& get() const { return progress_; }
    void set(Progress p) { progress_ = std::move(p); }
    void reset() { progress_ = Progress{}; }

    // Каждая операция возвращает true, если прогресс изменился (нужно сохранить).
    bool setStudied(StratagemId id, bool studied); // альфа: отметку можно снять
    bool onStrategyFound(const StrategyId& id, FoundIn where);
    bool setMode2Result(const SituationId& id, Verdict v);
    bool onPracticeCompleted(const SituationId& id);

    bool isStudied(StratagemId id) const { return progress_.studied.count(id) > 0; }
    bool isStrategyOpened(const StrategyId& id) const { return progress_.opened_strategies.count(id) > 0; }

    Availability availability() const;
    bool isUnlocked(Section s) const;

    struct Mode2Stats { int correct = 0, partial = 0, incorrect = 0; };
    Mode2Stats mode2Stats() const;

private:
    const GameConfig& config_;
    Progress progress_;
};

} // namespace p36::core
