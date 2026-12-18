// Редактор конструкции для телефона (альфа).
//
// Конструкция показывается как список шагов сверху вниз (последовательность).
// Шаг — один элемент или параллельный блок из нескольких элементов. Блок перемещается целиком.
// Это двухуровневая форма дерева common.schema.json#construction:
//   1 шаг из 1 элемента   → лист;
//   1 шаг из N элементов  → parallel;
//   несколько шагов       → sequence из листов и parallel-блоков.
// Более глубокие деревья (например, parallel из sequence) редактор не разворачивает:
// такую стратегию можно вставить целиком как элемент-стратегию.
#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "core/model.h"
#include "core/progress.h"
#include "match.h"

namespace p36::constructor {

using core::Node;

enum class EditError { None, InvalidIndex, RepeatedStratagem, NotAvailable, NotALeaf };

struct Step {
    std::vector<Node> elements; // листья: стратагема или стратегия
    bool isParallel() const { return elements.size() > 1; }
};

class ConstructionEditor {
public:
    // repo нужен, чтобы раскрывать стратегии при проверке повторов; availability — что можно вставлять
    // (nullptr — без ограничения, например для показа официальной стратегии).
    ConstructionEditor(const ContentRepository& repo, bool allowRepeats)
        : repo_(&repo), allowRepeats_(allowRepeats) {}

    void setAvailability(std::optional<core::Availability> a) { availability_ = std::move(a); }

    const std::vector<Step>& steps() const { return steps_; }
    bool empty() const { return steps_.empty(); }
    void clear() { steps_.clear(); }

    // Проверка элемента до вставки: повтор стратагемы, доступность.
    EditError canInsert(const Node& element) const;

    EditError insertStep(size_t index, const Node& element);       // новый шаг на позицию index (0..size)
    EditError addToBlock(size_t step, const Node& element);         // элемент параллельно к шагу
    EditError removeElement(size_t step, size_t element);           // пустой шаг удаляется
    EditError moveStep(size_t from, size_t to);                     // шаг/блок целиком
    EditError joinWithNext(size_t step);                            // связь step→step+1 становится параллельной
    EditError splitAfter(size_t step, size_t element);              // элементы после element — отдельным шагом ниже

    std::optional<core::Construction> toConstruction() const;       // пусто → nullopt
    // false, если дерево глубже двухуровневой формы.
    bool load(const core::Construction& c);

private:
    bool isRepeat(const Node& element) const;
    const ContentRepository* repo_;
    bool allowRepeats_;
    std::optional<core::Availability> availability_;
    std::vector<Step> steps_;
};

} // namespace p36::constructor
