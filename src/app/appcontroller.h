// Мост между логикой (p36_logic, без Qt) и QML. В QML доступен как контекстное свойство App.
// Здесь нет правил игры: они в src/core, src/constructor, src/modes. Здесь — чтение ресурсов,
// локальное хранение и упаковка данных для экранов.
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <map>
#include <memory>

#include "constructor/editor.h"
#include "constructor/match.h"
#include "core/config.h"
#include "core/content.h"
#include "core/lang.h"
#include "core/progress.h"
#include "core/userdata.h"

class ConstructorModel;

class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(int studiedCount READ studiedCount NOTIFY progressChanged)
    Q_PROPERTY(bool canRecognition READ canRecognition NOTIFY progressChanged)
    Q_PROPERTY(bool canStrategies READ canStrategies NOTIFY progressChanged)
    Q_PROPERTY(bool canPractice READ canPractice NOTIFY progressChanged)
    Q_PROPERTY(bool canGame READ canGame NOTIFY progressChanged)
    Q_PROPERTY(QString startupError READ startupError CONSTANT)
    // Оформление (0.0.34): тёмная тема. Хранится в настройках устройства, не в прогрессе.
    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY darkThemeChanged)

public:
    explicit AppController(QObject* parent = nullptr);

    QString version() const;
    int studiedCount() const;
    bool canRecognition() const;
    bool canStrategies() const;
    bool canPractice() const;
    bool canGame() const;
    QString startupError() const { return startupError_; }
    bool darkTheme() const;
    void setDarkTheme(bool dark);

    // ---- Язык ----
    Q_INVOKABLE QString t(const QString& key) const;
    Q_INVOKABLE QString tn(const QString& key, int n) const;         // множественное число, {n}
    Q_INVOKABLE QString tf(const QString& key, const QVariantMap& args) const; // подстановка {имя}

    // ---- Картинки ----
    Q_INVOKABLE QString imageSource(const QString& iconId, const QString& usage) const;
    Q_INVOKABLE QString brandSource(const QString& name) const; // emblem | illustration; пусто — заглушка
    Q_INVOKABLE QVariantList userIcons() const;

    // ---- Режим 1 ----
    Q_INVOKABLE QVariantList stratagemList() const;
    Q_INVOKABLE QVariantMap stratagemCard(int id) const;
    Q_INVOKABLE void setStudied(int id, bool studied);
    Q_INVOKABLE QString stratagemName(int id) const;

    // ---- Режим 2 ----
    Q_INVOKABLE QVariantList studiedStratagems() const;
    Q_INVOKABLE QVariantMap nextRecognition(const QString& currentId) const;
    Q_INVOKABLE QVariantMap checkRecognition(const QString& situationId, int primary, const QVariantList& additional);
    Q_INVOKABLE QString mode2StatsText() const;

    // ---- Режим 3 ----
    Q_INVOKABLE QObject* newConstructor(bool restrictToAvailable);
    Q_INVOKABLE QVariantList openedStrategies() const;
    Q_INVOKABLE QVariantMap strategyCard(const QString& id) const;
    Q_INVOKABLE bool isStrategyOpened(const QString& id) const;
    Q_INVOKABLE void loadStrategy(QObject* model, const QString& id) const;
    // Простой выбор в 3.1.1: две и более стратагемы = параллельная связь (alpha-decisions, 5).
    Q_INVOKABLE QVariantMap matchSelection(const QVariantList& stratagemIds);
    Q_INVOKABLE QVariantMap matchConstruction(QObject* model);
    // Отмечает стратегию открытой; true, если открыта впервые.
    Q_INVOKABLE bool markStrategyFound(const QString& id, const QString& where);
    Q_INVOKABLE QVariantMap compareGuess(const QString& strategyId, const QString& text) const;

    Q_INVOKABLE QVariantList userConstructions() const;
    Q_INVOKABLE QString saveUserConstruction(QObject* model, const QString& name, const QString& description,
                                             const QString& iconId, const QString& derivedFrom);
    Q_INVOKABLE void deleteUserConstruction(const QString& id);
    Q_INVOKABLE bool loadUserConstruction(QObject* model, const QString& id) const;

    Q_INVOKABLE QVariantMap nextTask32(const QString& currentId) const;
    Q_INVOKABLE QVariantMap checkTask32(const QString& situationId, QObject* model);
    Q_INVOKABLE void loadTask32Reference(QObject* model, const QString& situationId) const;

    // ---- Режим 4 ----
    Q_INVOKABLE QVariantMap nextPractice(const QString& currentId) const;
    Q_INVOKABLE QVariantMap submitPractice(const QString& situationId, QObject* model);
    Q_INVOKABLE void loadPracticeReference(QObject* model, const QString& situationId) const;

    // ---- Режим 5 ----
    Q_INVOKABLE QVariantMap nextAnalyst(const QString& currentId) const;
    Q_INVOKABLE QVariantMap submitAnalyst(const QString& situationId, const QString& analysis, QObject* model,
                                          const QString& plan);

    // ---- Общее ----
    Q_INVOKABLE int textWarningChars(int mode) const;
    Q_INVOKABLE int textHardLimitChars(int mode) const;
    Q_INVOKABLE void resetProgress();
    Q_INVOKABLE QString dataLog() const;

    // Для ConstructorModel.
    QVariantMap elementInfo(const p36::core::Node& n) const;
    QString editErrorText(p36::constructor::EditError e) const;

signals:
    void progressChanged();
    void userConstructionsChanged();
    void darkThemeChanged();

private:
    QString readResource(const QString& path);
    QString profileDir() const;
    QString readProfileFile(const QString& name) const;
    void writeProfileFile(const QString& name, const std::string& content) const;
    void saveProgress();
    void saveUserData();
    QString s(const std::string& key) const { return t(QString::fromStdString(key)); }
    QString constructionText(const p36::core::Construction& c) const;
    QVariantMap situationBase(const p36::core::Situation& s) const;
    QVariantMap findAndReveal(const p36::core::Construction& c, p36::core::FoundIn where);
    p36::constructor::MatchPolicy policy() const;

    p36::core::Log log_;
    p36::core::GameConfig config_;
    p36::core::ContentRepository repo_;
    p36::core::Localizer lang_;
    std::unique_ptr<p36::core::ProgressService> progress_;
    p36::core::UserData user_;
    std::map<std::string, p36::core::Icon> icons_;
    QString startupError_;
};
