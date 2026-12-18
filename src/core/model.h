// Проект 36 — модели официальных баз и конструкции (docs/contracts.md, разделы 2–4).
// Без зависимостей от UI. Текст для пользователя — только ключи lang (LangKey).
#pragma once

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace p36::core {

using StratagemId = int;                // 1..36
using SituationId = std::string;        // "sit_*"
using StrategyId = std::string;         // "str_*"
using UserConstructionId = std::string; // "uc_*"
using LangKey = std::string;

// ---- Конструкция (common.schema.json#construction) ----

enum class NodeType { Stratagem, Strategy, Sequence, Parallel };

struct Node {
    NodeType type = NodeType::Stratagem;
    StratagemId stratagem_id = 0; // только для Stratagem
    StrategyId strategy_id;       // только для Strategy
    std::vector<Node> items;      // только для Sequence/Parallel

    static Node stratagem(StratagemId id);
    static Node strategy(const StrategyId& id);
    static Node block(NodeType type, std::vector<Node> items);

    bool isLeaf() const { return type == NodeType::Stratagem || type == NodeType::Strategy; }
    bool operator==(const Node& o) const;
    bool operator!=(const Node& o) const { return !(*this == o); }
};
using Construction = Node;

const char* nodeTypeName(NodeType t);                    // "stratagem" | "strategy" | "sequence" | "parallel"
std::optional<NodeType> nodeTypeFromName(const std::string& s);

// ---- База №1 ----

struct Difference {
    StratagemId stratagem_id = 0;
    LangKey text_key;
};

// ---- Каталог картинок и иконок (data/icons.json) ----

struct Icon {
    std::string id;
    std::string file; // путь от корня репозитория: data/images/...
    std::set<std::string> usage; // "stratagem" | "strategy" | "situation" | "user_pick"
    LangKey name_key;
    bool placeholder = true;
};

struct Stratagem {
    StratagemId id = 0;
    std::string hanzi;
    std::string pinyin;
    LangKey name_key, essence_key, mechanism_key;
    std::vector<Difference> differences;
    std::vector<SituationId> example_situation_ids;
    std::string image_id; // data/icons.json; пусто — заглушка
    bool verified = false;
};

// ---- База №2 ----

struct Confusable {
    StratagemId stratagem_id = 0;
    LangKey explanation_key;
};

struct RecognitionData { // режим 2
    StratagemId primary = 0;
    std::vector<StratagemId> additional;
    LangKey explanation_key;
    std::vector<Confusable> confusable;
};

struct ReferenceTask { // режим 3.2 (task_3_2)
    LangKey task_key;
    Construction reference_solution;
    LangKey correct_explanation_key, incorrect_breakdown_key;
};

struct PracticeReference { // режим 4 (practice_4): эталон — один из хороших ответов
    Construction reference_solution;
    LangKey reference_explanation_key;
};

struct Briefing { // режим 5, все поля необязательны
    std::optional<LangKey> role_key, participants_key, objects_key, resources_key,
        circumstances_key, constraints_key;
};

enum class SituationMode { Recognition, Task32, Practice, Analyst };
const char* situationModeName(SituationMode m); // "2" | "3.2" | "4" | "5"

struct Situation {
    SituationId id;
    LangKey title_key, text_key;
    std::set<SituationMode> modes;
    std::optional<Briefing> briefing;
    std::optional<LangKey> goal_key, prepared_analysis_key;
    std::optional<RecognitionData> recognition;
    std::optional<ReferenceTask> task_3_2;
    std::optional<PracticeReference> practice_4;
    std::vector<StratagemId> illustrates_stratagem_ids;
    std::vector<StrategyId> illustrates_strategy_ids;
    std::string icon_id;
    bool verified = false;
};

// ---- База №3 ----

struct StrategyExample {
    LangKey text_key, breakdown_key;
    std::optional<SituationId> situation_id;
};

struct Strategy {
    StrategyId id;
    LangKey name_key;
    Construction construction;
    LangKey essence_key, opportunity_key, interaction_key, difference_from_sum_key,
        works_when_key, fails_when_key, summary_key;
    std::vector<StrategyExample> examples;
    std::vector<LangKey> keyword_group_keys; // альфа: группы основ слов для сравнения догадки игрока
    std::string icon_id;
    bool verified = false;
};

} // namespace p36::core
