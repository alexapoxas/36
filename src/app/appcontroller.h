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
#include <optional>
#include <set>

#include "constructor/editor.h"
#include "constructor/match.h"
#include "core/config.h"
#include "core/content.h"
#include "core/lang.h"
#include "core/progress.h"
#include "core/task_pick.h"
#include "core/userdata.h"
#include "modes/llm/llm_check.h"

class ConstructorModel;
class LlmClient;
class LocalAi;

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
    // 0.0.38 (ответ Fil А8): тестовое подключение LLM к режиму 4. llmEnabled — включено в конфиге,
    // llmReady — ещё и введён ключ API (хранится в настройках устройства).
    Q_PROPERTY(bool llmEnabled READ llmEnabled CONSTANT)
    Q_PROPERTY(bool llmReady READ llmReady NOTIFY llmChanged)
    Q_PROPERTY(bool botSelected READ botSelected NOTIFY llmChanged) // 0.2.0: проверяет бот на телефоне
    // Бета 0.1.0 (п. 1): баланс токенов (формально: 1 в день, действие — 0,000001).
    Q_PROPERTY(QString tokenBalanceText READ tokenBalanceText NOTIFY tokensChanged)

public:
    explicit AppController(LocalAi* bot, QObject* parent = nullptr);

    QString version() const;
    int studiedCount() const;
    bool canRecognition() const;
    bool canStrategies() const;
    bool canPractice() const;
    bool canGame() const;
    QString startupError() const { return startupError_; }
    bool darkTheme() const;
    void setDarkTheme(bool dark);
    bool llmEnabled() const;
    bool llmReady() const;
    bool botSelected() const;
    Q_INVOKABLE void setLlmApiKey(const QString& key);
    // 0.1.02: ИИ-наставник — поставщик (claude | openai | deepseek | custom), свои адрес и модель.
    Q_INVOKABLE QVariantList aiProviders() const;          // [{id, name, defaultModel, needsUrl}]
    Q_INVOKABLE QVariantMap aiSettings() const;            // {provider, url, model, keySet}
    Q_INVOKABLE void saveAiSettings(const QString& provider, const QString& url, const QString& model,
                                    const QString& key);
    // Окно «нужен ИИ» при входе в режимы 5 и 6: true — показать (ИИ не подключён, в этом запуске ещё не показывали).
    Q_INVOKABLE bool aiHintNeeded(int mode);
    Q_INVOKABLE void selectAiProvider(const QString& provider);
    QString tokenBalanceText() const;
    // Бета 0.1.0 (п. 5): сколько знаков текста игрока уходит в проверку и сколько рекомендуется.
    Q_INVOKABLE int llmMaxUserChars() const { return checkCfg().max_user_field_chars; }
    Q_INVOKABLE int llmRecommendedUserChars() const { return checkCfg().recommended_user_field_chars; }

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
    // Простой выбор в 3.1.1 (0.0.38, ответ Fil А2): порядок нажатий = «затем». Сначала ищется последовательная
    // стратегия; если её нет, а параллельная есть — {parallelAvailable: true}, её предлагается собрать в конструкторе.
    Q_INVOKABLE QVariantMap matchSelection(const QVariantList& stratagemIds);
    Q_INVOKABLE int exploreMaxSelected() const;
    Q_INVOKABLE QVariantMap matchConstruction(QObject* model);
    // Отмечает стратегию открытой; true, если открыта впервые.
    Q_INVOKABLE bool markStrategyFound(const QString& id, const QString& where);
    Q_INVOKABLE QVariantMap compareGuess(const QString& strategyId, const QString& text) const;
    // 0.0.378: при входе в режим 3 предложить изучить стратагему config.meta_stratagem.mode3_suggest_stratagem_id (35).
    // Пустой ответ — не предлагать (уже изучена, уже предлагали в этом запуске или выключено в конфиге);
    // иначе {id, text}. Предложение показывается один раз за запуск приложения.
    Q_INVOKABLE QVariantMap mode3Suggestion();

    // ---- Конструктор в режимах 3–6 (0.0.378) ----
    // Что можно выбрать в конструкторе режима mode: изученные стратагемы и открытые стратегии;
    // в режимах 4–6 без стратагем config.meta_stratagem.modes_4_6_excluded_stratagem_ids (35)
    // и без стратегий, в состав которых они входят.
    Q_INVOKABLE QVariantList constructorStratagems(int mode) const;
    Q_INVOKABLE QVariantList constructorStrategies(int mode) const;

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
    // plan — необязательный текст игрока «План» (0.0.38, ответ Fil А8).
    Q_INVOKABLE QVariantMap submitPractice(const QString& situationId, QObject* model, const QString& plan);
    // Проверка LLM (0.0.381, «включить полностью»): false — не отправлено (нет ключа или выключено).
    // Ответ — сигнал llmFeedback({mode, ok, …}); балл и разбор сохраняются в запись recordId (4.1).
    Q_INVOKABLE bool requestPracticeFeedback(const QString& situationId, QObject* model, const QString& plan,
                                             const QString& recordId);
    Q_INVOKABLE bool requestAnalystFeedback(const QString& situationId, const QString& analysis, QObject* model,
                                            const QString& plan, const QString& recordId);
    // Личные конструкции, которые можно взять за основу в режиме mode (все элементы доступны).
    Q_INVOKABLE QVariantList userConstructionsFor(int mode) const;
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
    void llmChanged();
    void tokensChanged();
    void llmFeedback(const QVariantMap& result);

private:
    std::set<p36::core::StratagemId> excludedStratagems(int mode) const; // 0.0.38: режимы 3–6 без 35
    // 0.0.38 (ответ Fil А6): случайная задача без нескольких последних; mode — "3.2", "4", "5".
    const p36::core::Situation* pickNext(const std::vector<const p36::core::Situation*>& list, const QString& currentId,
                                         const std::string& mode) const;
    QString llmApiKey() const;
    QString aiProvider() const;
    const p36::modes::llm::LlmCheckConfig& checkCfg() const { return botSelected() ? botCfg_ : llmCfg_; }
    const p36::core::GameConfig::Scoring& scoring() const { return botSelected() ? botScoring_ : config_.scoring; }
    const std::optional<p36::modes::llm::PromptTemplate>& prompt(int mode) const;
    p36::modes::llm::LlmCheckConfig::ProviderProfile aiProfile() const; // профиль с адресом и моделью игрока
    QVariantMap builtinPlanCheck(const QString& plan, const p36::core::Construction* c) const;
    void grantTokens();
    void saveTokens();
    void saveTaskCycles() const;
    void sendLlmCheck(int mode, const std::variant<p36::modes::llm::BuiltRequest, p36::modes::llm::BuildError>& built,
                      const QString& recordId);
    // Принятый разбор: списание, запись в личную аналитику, показ на экране.
    void acceptCheck(int mode, const p36::modes::llm::ScoredCheck& check, bool truncated, const QString& recordId, bool byBot);
    p36::modes::llm::ConstructionNames constructionNames() const;
    QString readResource(const QString& path);
    QString profileDir() const;
    QString readProfileFile(const QString& name) const;
    void writeProfileFile(const QString& name, const std::string& content) const;
    void saveProgress();
    void saveUserData();
    // Текст записи базы по ключу; заглушка ("TODO", "???" — config.content_placeholders) даёт пустую строку,
    // и экран скрывает такой блок (0.0.373).
    QString s(const std::string& key) const;
    bool isPlaceholder(const QString& text) const;
    QString strategyName(const p36::core::Strategy& str) const;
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
    std::set<int> aiHintShown_; // 0.1.02: окно «нужен ИИ» — один раз за запуск для режима
    bool mode3SuggestionShown_ = false; // 0.0.378: предложение изучить 35 — один раз за запуск
    mutable std::map<std::string, p36::core::RecentTasks> recent_; // 0.0.38: последние задачи по режимам
    p36::modes::llm::LlmCheckConfig llmCfg_, botCfg_; // botCfg_, botScoring_ — с наложением bot_config.json
    p36::core::GameConfig::Scoring botScoring_;
    std::optional<p36::modes::llm::PromptTemplate> mode4Prompt_, mode5Prompt_, botPrompt4_, botPrompt5_;
    LlmClient* llm_ = nullptr;
    LocalAi* bot_ = nullptr;
    std::unique_ptr<p36::core::ConfigTokenWallet> wallet_;               // бета 0.1.0
    mutable std::map<std::string, std::set<p36::core::SituationId>> cycles_; // бета 0.1.0: круг без повторов
};
