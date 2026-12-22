// Бот — локальный ИИ в приложении (0.2.0): где лежит модель, загрузка, очередь проверок в отдельном потоке.
// В QML доступен как Bot; в режимах 4 и 5 к нему обращается AppController.
#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <atomic>
#include <functional>
#include <memory>
#include <thread>

#include "core/lang.h"
#include "core/log.h"
#include "mentor.h"

class LocalAi : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)              // модель есть в приложении
    Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)
    Q_PROPERTY(double progress READ progress NOTIFY statusChanged)  // 0..1 текущего этапа
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(int maxUserChars READ maxUserChars CONSTANT)         // сколько знаков поля игрока уходит в проверку
    Q_PROPERTY(QString lastStats READ lastStats NOTIFY statusChanged)

public:
    explicit LocalAi(QObject* parent = nullptr);
    ~LocalAi() override;

    bool available() const { return available_; }
    int maxUserChars() const { return maxUserChars_; }
    bool busy() const { return busy_; }
    double progress() const { return progress_; }
    QString statusText() const;
    QString lastStats() const { return lastStats_; }
    QString startupError() const { return startupError_; }

    // Запрос режимов 4 и 5: message — поля с метками. done — в UI-потоке: ответ в формате ScoredCheck или ошибка.
    using Done = std::function<void(const QString& scoredJson, const QString& error)>;
    void checkMessage(const std::string& message, Done done);

    // Режим 6: своя ситуация игрока. Ответ — сигнал freeFeedback. false — проверять нечем или нечего.
    Q_INVOKABLE bool checkFree(const QString& situation, const QString& goal, QObject* constructorModel,
                               const QString& plan);
    // Замер скорости на этом телефоне: проверка образца ответа. Результат — в lastStats.
    Q_INVOKABLE bool benchmark();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE QString levelName(int score) const; // число оценки → «Верно», «Частично верно», «Неверно»
    Q_INVOKABLE int levelIndex(int score) const;    // 2, 1, 0

signals:
    void statusChanged();
    void freeFeedback(const QVariantMap& result);

private:
    enum class Stage { Idle, Copying, Loading, Checking };
    struct Job {
        p36::ai::CheckInput input;
        std::function<void(const p36::ai::CheckResult&, const QString& error)> done;
    };
    bool run(Job job);
    void setStage(Stage s, double progress);
    bool ensureLoaded(QString* error); // рабочий поток
    QString errorText(const std::string& code) const;
    QString tr36(const char* key) const;
    void saveFree(const p36::ai::CheckInput& in, const p36::ai::CheckResult& r) const;

    bool available_ = false, busy_ = false;
    Stage stage_ = Stage::Idle;
    int maxUserChars_ = 0;
    double progress_ = 0;
    qint64 lastEmitMs_ = 0;
    QString lastStats_, startupError_;
    p36::core::Log log_;
    p36::core::ContentRepository repo_;
    p36::core::Localizer lang_;
    std::unique_ptr<p36::ai::Mentor> mentor_;
    std::unique_ptr<p36::ai::LlamaEngine> engine_;
    std::thread worker_;
    std::atomic<bool> quitting_{false};
};
