// Модель конструктора для QML: шаги (последовательность) и параллельные блоки.
// Логика — в p36::constructor::ConstructionEditor (без Qt), здесь только мост к QML.
#pragma once

#include <QAbstractListModel>
#include <QVariantList>

#include "constructor/editor.h"

class AppController;

class ConstructorModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY changed)
    Q_PROPERTY(bool empty READ isEmpty NOTIFY changed)
    Q_PROPERTY(bool readOnly READ readOnly WRITE setReadOnly NOTIFY readOnlyChanged)

public:
    enum Roles { ElementsRole = Qt::UserRole + 1, ParallelRole };

    ConstructorModel(AppController* app, p36::constructor::ConstructionEditor editor, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool isEmpty() const { return editor_.empty(); }
    bool readOnly() const { return readOnly_; }
    void setReadOnly(bool r);

    // Возвращают пустую строку при успехе или текст сообщения для игрока.
    Q_INVOKABLE QString canInsert(const QString& type, const QVariant& id) const;
    Q_INVOKABLE QString insertStep(int index, const QString& type, const QVariant& id);
    Q_INVOKABLE QString addToBlock(int step, const QString& type, const QVariant& id);
    Q_INVOKABLE void removeElement(int step, int element);
    Q_INVOKABLE void moveStep(int from, int to);
    Q_INVOKABLE void joinWithNext(int step);
    Q_INVOKABLE void splitAfter(int step, int element);
    Q_INVOKABLE void clear();

    std::optional<p36::core::Construction> construction() const { return editor_.toConstruction(); }
    bool load(const p36::core::Construction& c);
    const p36::constructor::ConstructionEditor& editor() const { return editor_; }

signals:
    void changed();
    void readOnlyChanged();

private:
    QString apply(p36::constructor::EditError e);
    void reset();
    AppController* app_;
    p36::constructor::ConstructionEditor editor_;
    bool readOnly_ = false;
};
