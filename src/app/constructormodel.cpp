#include "constructormodel.h"

#include "appcontroller.h"

using p36::constructor::EditError;
using p36::core::Node;

namespace {

std::optional<Node> makeNode(const QString& type, const QVariant& id) {
    if (type == QLatin1String("stratagem")) return Node::stratagem(id.toInt());
    if (type == QLatin1String("strategy")) return Node::strategy(id.toString().toStdString());
    return std::nullopt;
}

} // namespace

ConstructorModel::ConstructorModel(AppController* app, p36::constructor::ConstructionEditor editor, QObject* parent)
    : QAbstractListModel(parent), app_(app), editor_(std::move(editor)) {}

int ConstructorModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(editor_.steps().size());
}

QVariant ConstructorModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= rowCount()) return {};
    const auto& step = editor_.steps()[static_cast<size_t>(index.row())];
    if (role == ParallelRole) return step.isParallel();
    if (role == ElementsRole) {
        QVariantList list;
        for (const auto& e : step.elements) list.push_back(app_->elementInfo(e));
        return list;
    }
    return {};
}

QHash<int, QByteArray> ConstructorModel::roleNames() const {
    return {{ElementsRole, "elements"}, {ParallelRole, "parallel"}};
}

void ConstructorModel::setReadOnly(bool r) {
    if (r == readOnly_) return;
    readOnly_ = r;
    emit readOnlyChanged();
}

QString ConstructorModel::apply(EditError e) {
    if (e == EditError::None) {
        reset();
        return {};
    }
    return app_->editErrorText(e);
}

void ConstructorModel::reset() {
    beginResetModel();
    endResetModel();
    emit changed();
}

QString ConstructorModel::canInsert(const QString& type, const QVariant& id) const {
    auto n = makeNode(type, id);
    if (!n) return app_->editErrorText(EditError::NotALeaf);
    const auto e = editor_.canInsert(*n);
    return e == EditError::None ? QString() : app_->editErrorText(e);
}

QString ConstructorModel::insertStep(int index, const QString& type, const QVariant& id) {
    if (readOnly_) return {};
    auto n = makeNode(type, id);
    if (!n || index < 0) return app_->editErrorText(EditError::NotALeaf);
    return apply(editor_.insertStep(static_cast<size_t>(index), *n));
}

QString ConstructorModel::addToBlock(int step, const QString& type, const QVariant& id) {
    if (readOnly_) return {};
    auto n = makeNode(type, id);
    if (!n || step < 0) return app_->editErrorText(EditError::NotALeaf);
    return apply(editor_.addToBlock(static_cast<size_t>(step), *n));
}

void ConstructorModel::removeElement(int step, int element) {
    if (readOnly_ || step < 0 || element < 0) return;
    apply(editor_.removeElement(static_cast<size_t>(step), static_cast<size_t>(element)));
}

void ConstructorModel::moveStep(int from, int to) {
    if (readOnly_ || from < 0 || to < 0) return;
    apply(editor_.moveStep(static_cast<size_t>(from), static_cast<size_t>(to)));
}

void ConstructorModel::joinWithNext(int step) {
    if (readOnly_ || step < 0) return;
    apply(editor_.joinWithNext(static_cast<size_t>(step)));
}

void ConstructorModel::splitAfter(int step, int element) {
    if (readOnly_ || step < 0 || element < 0) return;
    apply(editor_.splitAfter(static_cast<size_t>(step), static_cast<size_t>(element)));
}

void ConstructorModel::clear() {
    if (readOnly_) return;
    editor_.clear();
    reset();
}

bool ConstructorModel::load(const p36::core::Construction& c) {
    const bool ok = editor_.load(c);
    reset();
    return ok;
}
