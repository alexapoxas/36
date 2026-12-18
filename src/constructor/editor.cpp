#include "editor.h"

#include <algorithm>
#include <set>

namespace p36::constructor {

using core::NodeType;

bool ConstructionEditor::isRepeat(const Node& element) const {
    if (allowRepeats_) return false;
    std::set<core::StratagemId> used;
    for (const auto& s : steps_)
        for (const auto& e : s.elements)
            for (auto id : stratagemsOf(e, *repo_)) used.insert(id);
    for (auto id : stratagemsOf(element, *repo_))
        if (used.count(id)) return true;
    return false;
}

EditError ConstructionEditor::canInsert(const Node& element) const {
    if (!element.isLeaf()) return EditError::NotALeaf;
    if (availability_) {
        const bool ok = element.type == NodeType::Stratagem
                            ? availability_->stratagems.count(element.stratagem_id) > 0
                            : availability_->strategies.count(element.strategy_id) > 0;
        if (!ok) return EditError::NotAvailable;
    }
    if (isRepeat(element)) return EditError::RepeatedStratagem;
    return EditError::None;
}

EditError ConstructionEditor::insertStep(size_t index, const Node& element) {
    if (index > steps_.size()) return EditError::InvalidIndex;
    if (auto e = canInsert(element); e != EditError::None) return e;
    steps_.insert(steps_.begin() + static_cast<long>(index), Step{{element}});
    return EditError::None;
}

EditError ConstructionEditor::addToBlock(size_t step, const Node& element) {
    if (step >= steps_.size()) return EditError::InvalidIndex;
    if (auto e = canInsert(element); e != EditError::None) return e;
    steps_[step].elements.push_back(element);
    return EditError::None;
}

EditError ConstructionEditor::removeElement(size_t step, size_t element) {
    if (step >= steps_.size() || element >= steps_[step].elements.size()) return EditError::InvalidIndex;
    auto& els = steps_[step].elements;
    els.erase(els.begin() + static_cast<long>(element));
    if (els.empty()) steps_.erase(steps_.begin() + static_cast<long>(step));
    return EditError::None;
}

EditError ConstructionEditor::moveStep(size_t from, size_t to) {
    if (from >= steps_.size() || to >= steps_.size()) return EditError::InvalidIndex;
    if (from == to) return EditError::None;
    Step s = std::move(steps_[from]);
    steps_.erase(steps_.begin() + static_cast<long>(from));
    steps_.insert(steps_.begin() + static_cast<long>(to), std::move(s));
    return EditError::None;
}

EditError ConstructionEditor::joinWithNext(size_t step) {
    if (step + 1 >= steps_.size()) return EditError::InvalidIndex;
    auto& a = steps_[step].elements;
    auto& b = steps_[step + 1].elements;
    a.insert(a.end(), b.begin(), b.end());
    steps_.erase(steps_.begin() + static_cast<long>(step) + 1);
    return EditError::None;
}

EditError ConstructionEditor::splitAfter(size_t step, size_t element) {
    if (step >= steps_.size()) return EditError::InvalidIndex;
    auto& els = steps_[step].elements;
    if (element + 1 >= els.size()) return EditError::InvalidIndex;
    Step tail{std::vector<Node>(els.begin() + static_cast<long>(element) + 1, els.end())};
    els.erase(els.begin() + static_cast<long>(element) + 1, els.end());
    steps_.insert(steps_.begin() + static_cast<long>(step) + 1, std::move(tail));
    return EditError::None;
}

std::optional<core::Construction> ConstructionEditor::toConstruction() const {
    if (steps_.empty()) return std::nullopt;
    auto stepNode = [](const Step& s) {
        return s.elements.size() == 1 ? s.elements.front() : Node::block(NodeType::Parallel, s.elements);
    };
    if (steps_.size() == 1) return stepNode(steps_.front());
    std::vector<Node> items;
    for (const auto& s : steps_) items.push_back(stepNode(s));
    return Node::block(NodeType::Sequence, std::move(items));
}

bool ConstructionEditor::load(const core::Construction& c) {
    std::vector<Step> steps;
    auto parallelStep = [](const Node& p, Step& out) {
        for (const auto& e : p.items) {
            if (e.isLeaf()) out.elements.push_back(e);
            else if (e.type == NodeType::Parallel) {
                for (const auto& x : e.items) {
                    if (!x.isLeaf()) return false;
                    out.elements.push_back(x);
                }
            } else return false;
        }
        return true;
    };
    std::function<bool(const Node&)> addSeqItem = [&](const Node& n) -> bool {
        if (n.isLeaf()) {
            steps.push_back(Step{{n}});
            return true;
        }
        if (n.type == NodeType::Parallel) {
            Step s;
            if (!parallelStep(n, s)) return false;
            steps.push_back(std::move(s));
            return true;
        }
        for (const auto& x : n.items) // вложенная последовательность разворачивается
            if (!addSeqItem(x)) return false;
        return true;
    };
    if (c.type == NodeType::Parallel) {
        Step s;
        if (!parallelStep(c, s)) return false;
        steps.push_back(std::move(s));
    } else if (!addSeqItem(c)) {
        return false;
    }
    steps_ = std::move(steps);
    return true;
}

} // namespace p36::constructor
