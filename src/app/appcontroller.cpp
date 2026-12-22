#include "appcontroller.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QTimer>
#include <functional>
#include <algorithm>

#include "constructormodel.h"
#include "llmclient.h"
#include "localai.h"
#include "core/json_io.h"
#include "modes/learning/recognition.h"
#include "modes/strategies/guess.h"
#include "modes/llm/builtin_check.h"
#include "modes/llm/practice_verdict.h"
#include "modes/llm/studied_tasks.h"
#include "modes/strategies/task32.h"

using namespace p36;
using core::FoundIn;
using core::Node;
using core::NodeType;
using core::Section;
using core::SituationMode;

namespace {

QString q(const std::string& s) { return QString::fromStdString(s); }
std::string u(const QString& s) { return s.toStdString(); }

ConstructorModel* asModel(QObject* o) { return qobject_cast<ConstructorModel*>(o); }

FoundIn foundInFrom(const QString& where) {
    if (where == QLatin1String("3.2")) return FoundIn::Mode32;
    if (where == QLatin1String("4")) return FoundIn::Mode4;
    if (where == QLatin1String("5")) return FoundIn::Mode5;
    return FoundIn::Mode31;
}

} // namespace

AppController::AppController(LocalAi* bot, QObject* parent) : QObject(parent), bot_(bot) {
    try {
        config_ = core::parseConfig(u(readResource(QStringLiteral(":/config/game_config.json"))));
    } catch (const core::ConfigError& e) {
        startupError_ = QString::fromUtf8(e.what());
    }
    progress_ = std::make_unique<core::ProgressService>(config_);
    // 0.0.38 (ответ Fil А8): тестовое подключение LLM к режиму 4. Ошибка раздела llm_check — LLM просто выключена.
    try {
        llmCfg_ = modes::llm::parseLlmCheckConfig(u(readResource(QStringLiteral(":/config/game_config.json"))));
    } catch (const core::ConfigError& e) {
        llmCfg_.enabled = false;
        log_.warn(std::string("llm_check: ") + e.what());
    }
    if (llmCfg_.enabled && !llmCfg_.providers.empty()) {
        mode4Prompt_ = modes::llm::parsePrompt(u(readResource(QStringLiteral(":/prompts/mode4_feedback.json"))));
        if (!mode4Prompt_) log_.warn("prompts/mode4_feedback.json: неверный формат");
        mode5Prompt_ = modes::llm::parsePrompt(u(readResource(QStringLiteral(":/prompts/mode5_check.json"))));
        if (!mode5Prompt_) log_.warn("prompts/mode5_check.json: неверный формат");
    }
    llm_ = new LlmClient(this);
    // 0.2.0: у бота свои критерии и лимиты текста (config/bot_config.json), остальное — из game_config.json.
    try {
        const auto over = nlohmann::json::parse(u(readResource(QStringLiteral(":/config/bot_config.json"))));
        auto game = nlohmann::json::parse(u(readResource(QStringLiteral(":/config/game_config.json"))));
        for (const char* key : {"mode4_weights", "mode5_weights"}) game["scoring"][key] = over.at("scoring").at(key);
        for (const char* key : {"max_user_field_chars", "recommended_user_field_chars"})
            game["llm_check"][key] = over.at("limits").at(key);
        botCfg_ = modes::llm::parseLlmCheckConfig(game);
        botScoring_ = core::parseConfig(game.dump()).scoring;
        botPrompt4_ = modes::llm::parsePrompt(u(readResource(QStringLiteral(":/prompts/bot_mode4.json"))));
        botPrompt5_ = modes::llm::parsePrompt(u(readResource(QStringLiteral(":/prompts/bot_mode5.json"))));
        if (!botPrompt4_ || !botPrompt5_) log_.warn("prompts/bot_mode4.json, bot_mode5.json: неверный формат");
    } catch (const std::exception& e) {
        log_.warn(std::string("bot_config.json: ") + e.what());
    }
    // Обновление с 0.1.x: сетевой сервис был выбран, но ключа нет, — проверяет бот.
    if (!botSelected() && llmApiKey().isEmpty()) QSettings().remove(QStringLiteral("ai/provider"));

    // Бета 0.1.0 (п. 1): кошелёк токенов — баланс и дата последнего начисления в профиле (tokens.json).
    {
        double balance = 0;
        std::string last;
        const std::string text = u(readProfileFile(QStringLiteral("tokens.json")));
        if (auto j = text.empty() ? std::nullopt : core::parseJson(text, "tokens.json", log_); j && j->is_object()) {
            balance = j->value("balance", 0.0);
            last = j->value("last_grant", std::string());
        }
        wallet_ = std::make_unique<core::ConfigTokenWallet>(config_.token_costs, balance, last);
        grantTokens();
    }
    // Бета 0.1.0 (п. 15): пройденная часть круга задач режимов 2 и 3.2 (task_cycle.json).
    const std::string cycleText = u(readProfileFile(QStringLiteral("task_cycle.json")));
    if (auto j = cycleText.empty() ? std::nullopt : core::parseJson(cycleText, "task_cycle.json", log_); j && j->is_object())
        for (auto it = j->begin(); it != j->end(); ++it)
            if (it.value().is_array())
                for (const auto& id : it.value())
                    if (id.is_string()) cycles_[it.key()].insert(id.get<std::string>());

    const QString langCode = config_.default_language.empty() ? QStringLiteral("ru_ru") : q(config_.default_language);
    lang_.loadLanguage("ru_ru", u(readResource(QStringLiteral(":/lang/ru_ru.json"))), log_);
    if (langCode != QLatin1String("ru_ru"))
        lang_.loadLanguage(u(langCode), u(readResource(QStringLiteral(":/lang/%1.json").arg(langCode))), log_);
    lang_.setLanguage(u(langCode));

    repo_.load(u(readResource(QStringLiteral(":/data/stratagems.json"))),
               u(readResource(QStringLiteral(":/data/situations.json"))),
               u(readResource(QStringLiteral(":/data/strategies.json"))), log_);

    if (auto j = core::parseJson(u(readResource(QStringLiteral(":/data/icons.json"))), "icons.json", log_);
        j && j->is_array())
        for (const auto& e : *j)
            if (auto icon = core::iconFromJson(e, log_)) icons_[icon->id] = *icon;

    progress_->set(core::progressFromJson(u(readProfileFile(QStringLiteral("progress.json")))));
    user_.constructions = core::constructionsFromJson(u(readProfileFile(QStringLiteral("user_constructions.json"))));
    user_.analytics = core::analyticsFromJson(u(readProfileFile(QStringLiteral("analytics.json"))));
}

// ---------------------------------------------------------------- хранение

QString AppController::readResource(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        log_.warn("ресурс не найден: " + u(path));
        return {};
    }
    return QString::fromUtf8(f.readAll());
}

QString AppController::profileDir() const {
    // Локально на устройстве; profile_id = "local", пока нет входа через аккаунт (contracts.md, 9).
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return base + QStringLiteral("/profiles/") + q(progress_ ? progress_->get().profile_id : "local");
}

QString AppController::readProfileFile(const QString& name) const {
    QFile f(profileDir() + QLatin1Char('/') + name);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QString::fromUtf8(f.readAll());
}

void AppController::writeProfileFile(const QString& name, const std::string& content) const {
    QDir().mkpath(profileDir());
    QSaveFile f(profileDir() + QLatin1Char('/') + name); // атомарная запись: временный файл + переименование
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write(QByteArray::fromStdString(content));
    f.commit();
}

void AppController::saveProgress() {
    writeProfileFile(QStringLiteral("progress.json"), core::progressToJson(progress_->get()));
    emit progressChanged();
}

void AppController::saveUserData() {
    writeProfileFile(QStringLiteral("user_constructions.json"), core::constructionsToJson(user_.constructions));
    writeProfileFile(QStringLiteral("analytics.json"), core::analyticsToJson(user_.analytics));
}

// ---------------------------------------------------------------- свойства

QString AppController::version() const { return QCoreApplication::applicationVersion(); }
int AppController::studiedCount() const { return static_cast<int>(progress_->get().studied.size()); }
bool AppController::canRecognition() const { return progress_->isUnlocked(Section::Recognition); }
bool AppController::canStrategies() const { return progress_->isUnlocked(Section::Strategies); }
bool AppController::canPractice() const { return progress_->isUnlocked(Section::Practice); }
bool AppController::canGame() const { return progress_->isUnlocked(Section::Game); }

// ---------------------------------------------------------------- язык

QString AppController::t(const QString& key) const { return q(lang_.tr(u(key))); }

QString AppController::s(const std::string& key) const {
    const QString text = t(QString::fromStdString(key));
    return isPlaceholder(text) ? QString() : text;
}

bool AppController::isPlaceholder(const QString& text) const {
    const std::string v = u(text.trimmed());
    return std::find(config_.placeholder_values.begin(), config_.placeholder_values.end(), v)
        != config_.placeholder_values.end();
}

QString AppController::tn(const QString& key, int n) const { return q(lang_.trn(u(key), n)); }

QString AppController::tf(const QString& key, const QVariantMap& args) const {
    std::string text = lang_.tr(u(key));
    for (auto it = args.begin(); it != args.end(); ++it)
        text = core::substitute(text, u(it.key()), u(it.value().toString()));
    return q(text);
}

// ---------------------------------------------------------------- картинки

QString AppController::imageSource(const QString& iconId, const QString& usage) const {
    auto fileFor = [this](const std::string& id) -> QString {
        auto it = icons_.find(id);
        if (it == icons_.end()) return {};
        const QString path = QStringLiteral(":/") + q(it->second.file);
        return QFile::exists(path) ? QStringLiteral("qrc") + path : QString();
    };
    if (QString src = fileFor(u(iconId)); !src.isEmpty()) return src;
    // Заглушка по умолчанию для этого вида записей.
    for (const auto& [id, icon] : icons_)
        if (icon.usage.count(u(usage)) && icon.placeholder && usage != QLatin1String("user_pick")) return fileFor(id);
    return {};
}

bool AppController::darkTheme() const {
    return QSettings().value(QStringLiteral("ui/darkTheme"), false).toBool();
}

void AppController::setDarkTheme(bool dark) {
    if (dark == darkTheme()) return;
    QSettings().setValue(QStringLiteral("ui/darkTheme"), dark);
    emit darkThemeChanged();
}

QString AppController::brandSource(const QString& name) const {
    // Эмблема и иллюстрация с брендом — файлы автора (assets/brand/*.png). Текст бренда в коде не воспроизводится.
    const QString path = QStringLiteral(":/assets/brand/%1.png").arg(name);
    return QFile::exists(path) ? QStringLiteral("qrc") + path : QString();
}

QVariantList AppController::userIcons() const {
    QVariantList list;
    for (const auto& [id, icon] : icons_)
        if (icon.usage.count("user_pick"))
            list.push_back(QVariantMap{{"id", q(id)}, {"source", imageSource(q(id), "user_pick")}, {"name", s(icon.name_key)}});
    return list;
}

// ---------------------------------------------------------------- режим 1

QString AppController::stratagemName(int id) const {
    const auto* st = repo_.stratagem(id);
    if (!st) return QString::number(id);
    // Имени ещё нет (W-S8: «???») — второе название из книги; номер экраны показывают отдельно.
    if (QString name = s(st->name_key); !name.isEmpty()) return name;
    const std::string altKey = "stratagem." + std::to_string(st->id) + ".name_alt";
    return lang_.has(altKey) ? s(altKey) : QString();
}

QString AppController::strategyName(const core::Strategy& str) const {
    // Имени ещё нет — запись конструкции («№7 → №13»).
    const QString name = s(str.name_key);
    return name.isEmpty() ? constructionText(str.construction) : name;
}

QVariantList AppController::stratagemList() const {
    std::vector<const core::Stratagem*> list;
    for (const auto& st : repo_.stratagems()) list.push_back(&st);
    if (config_.study_order.recommended_direction == "descending")
        std::reverse(list.begin(), list.end()); // рекомендуемый порядок 36 → 35 → … (подсказка, не ограничение)
    QVariantList out;
    for (const auto* st : list)
        out.push_back(QVariantMap{{"id", st->id}, {"name", stratagemName(st->id)},
                                  {"image", imageSource(q(st->image_id), "stratagem")},
                                  {"studied", progress_->isStudied(st->id)}});
    return out;
}

QVariantMap AppController::stratagemCard(int id) const {
    const auto* st = repo_.stratagem(id);
    if (!st) return {};
    QVariantMap m{{"id", st->id},
                  {"hanzi", q(st->hanzi)},
                  {"pinyin", q(st->pinyin)},
                  {"name", stratagemName(st->id)},
                  {"essence", s(st->essence_key)},
                  {"mechanism", s(st->mechanism_key)},
                  {"image", imageSource(q(st->image_id), "stratagem")},
                  {"studied", progress_->isStudied(st->id)}};
    // Второе название (W-C1): ключ stratagem.N.name_alt, если он есть.
    const std::string altKey = "stratagem." + std::to_string(st->id) + ".name_alt";
    // Если второе название уже стоит вместо имени (имени нет), отдельно его не повторяем.
    const QString alt = lang_.has(altKey) ? s(altKey) : QString();
    m["nameAlt"] = (alt == m["name"].toString()) ? QString() : alt;
    // 0.0.378: другие народные названия автора (stratagem.N.name_more), если есть.
    const std::string moreKey = "stratagem." + std::to_string(st->id) + ".name_more";
    const QString more = lang_.has(moreKey) ? s(moreKey) : QString();
    m["nameMore"] = more.isEmpty() ? QString() : tf("ui.card.name_more", {{"names", more}});
    QVariantList diffs;
    for (const auto& d : st->differences)
        diffs.push_back(QVariantMap{{"id", d.stratagem_id}, {"name", stratagemName(d.stratagem_id)}, {"text", s(d.text_key)}});
    m["differences"] = diffs;
    QVariantList examples;
    for (const auto& sid : st->example_situation_ids) {
        // Не больше config.study_card.max_examples примеров (alpha-decisions, 3); первыми идут примеры автора.
        if (config_.study_card.max_examples > 0 && examples.size() >= config_.study_card.max_examples) break;
        const auto* sit = repo_.situation(sid);
        if (!sit) continue;
        QVariantMap e = situationBase(*sit);
        if (sit->recognition && !lang_.isTodo(sit->recognition->explanation_key))
            e["breakdown"] = s(sit->recognition->explanation_key);
        examples.push_back(e);
    }
    m["examples"] = examples;
    return m;
}

void AppController::setStudied(int id, bool studied) {
    if (progress_->setStudied(id, studied)) saveProgress();
}

// ---------------------------------------------------------------- режим 2

QVariantList AppController::studiedStratagems() const {
    QVariantList out;
    for (const auto& st : repo_.stratagems())
        if (progress_->isStudied(st.id))
            out.push_back(QVariantMap{{"id", st.id}, {"name", stratagemName(st.id)},
                                      {"image", imageSource(q(st.image_id), "stratagem")}});
    return out;
}

QVariantMap AppController::situationBase(const core::Situation& sit) const {
    return {{"id", q(sit.id)}, {"title", s(sit.title_key)}, {"text", s(sit.text_key)},
            {"icon", imageSource(q(sit.icon_id), "situation")}};
}

QVariantMap AppController::nextRecognition(const QString& currentId) const {
    std::vector<const core::Situation*> eligible;
    for (const auto* sit : repo_.situationsFor(SituationMode::Recognition))
        if (modes::learning::isRecognitionEligible(*sit->recognition, progress_->get().studied)) eligible.push_back(sit);
    const auto* sit = pickNext(eligible, currentId, "2"); // бета 0.1.0: полный круг без повторов
    return sit ? situationBase(*sit) : QVariantMap{};
}

QVariantMap AppController::checkRecognition(const QString& situationId, int primary, const QVariantList& additional) {
    const auto* sit = repo_.situation(u(situationId));
    if (!sit || !sit->recognition) return {};
    modes::learning::RecognitionAnswer answer;
    answer.primary = primary;
    for (const auto& v : additional) answer.additional.push_back(v.toInt());
    const auto r = modes::learning::checkRecognition(answer, *sit->recognition, progress_->get().studied);
    if (progress_->setMode2Result(sit->id, r.verdict)) saveProgress();

    QVariantList correct;
    for (auto id : r.correct_studied) correct.push_back(QVariantMap{{"id", id}, {"name", stratagemName(id)}});
    QVariantList conf;
    for (const auto& c : r.relevant_confusables)
        conf.push_back(QVariantMap{{"name", stratagemName(c.stratagem_id)}, {"text", s(c.explanation_key)}});
    const auto& expKey = sit->recognition->explanation_key;
    return {{"verdict", core::verdictName(r.verdict)},
            {"verdictText", t(QStringLiteral("ui.result.") + core::verdictName(r.verdict))},
            {"correct", correct},
            {"unstudiedNote", r.unstudied_correct_count > 0 ? tn("ui.recognition.unstudied_more", r.unstudied_correct_count)
                                                            : QString()},
            {"explanation", lang_.isTodo(expKey) ? QString() : s(expKey)},
            {"confusables", conf}};
}

QString AppController::mode2StatsText() const {
    const auto st = progress_->mode2Stats();
    return tf("ui.recognition.stats", {{"correct", st.correct}, {"partial", st.partial}, {"incorrect", st.incorrect}});
}

// ---------------------------------------------------------------- конструктор, режим 3

constructor::MatchPolicy AppController::policy() const { return constructor::MatchPolicy::fromConfig(config_); }

QObject* AppController::newConstructor(bool restrictToAvailable) {
    constructor::ConstructionEditor ed(repo_, config_.constructor.allow_repeated_stratagems);
    if (restrictToAvailable) ed.setAvailability(progress_->availability());
    auto* m = new ConstructorModel(this, std::move(ed));
    return m; // владелец — QML (JavaScriptOwnership по умолчанию для возвращаемых объектов без родителя)
}

QVariantMap AppController::elementInfo(const Node& n) const {
    if (n.type == NodeType::Stratagem) {
        const auto* st = repo_.stratagem(n.stratagem_id);
        return {{"type", "stratagem"}, {"id", n.stratagem_id}, {"name", stratagemName(n.stratagem_id)},
                {"image", imageSource(st ? q(st->image_id) : QString(), "stratagem")}};
    }
    const auto* str = repo_.strategy(n.strategy_id);
    return {{"type", "strategy"}, {"id", q(n.strategy_id)}, {"name", str ? strategyName(*str) : q(n.strategy_id)},
            {"image", imageSource(str ? q(str->icon_id) : QString(), "strategy")}};
}

QString AppController::editErrorText(constructor::EditError e) const {
    switch (e) {
    case constructor::EditError::RepeatedStratagem: return t("ui.constructor.error.repeat");
    case constructor::EditError::NotAvailable: return t("ui.constructor.error.not_available");
    case constructor::EditError::None: return {};
    default: return t("ui.constructor.error.generic");
    }
}

QString AppController::constructionText(const core::Construction& c) const {
    switch (c.type) {
    case NodeType::Stratagem: return tf("ui.constructor.number", {{"n", c.stratagem_id}});
    case NodeType::Strategy: {
        const auto* str = repo_.strategy(c.strategy_id);
        return QStringLiteral("«%1»").arg(str ? strategyName(*str) : q(c.strategy_id));
    }
    default: {
        QStringList parts;
        for (const auto& i : c.items) {
            QString p = constructionText(i);
            if (!i.isLeaf()) p = QStringLiteral("(%1)").arg(p);
            parts << p;
        }
        return parts.join(c.type == NodeType::Sequence ? QStringLiteral(" → ") : QStringLiteral(" + "));
    }
    }
}

QVariantList AppController::openedStrategies() const {
    QVariantList out;
    for (const auto& str : repo_.strategies())
        if (progress_->isStrategyOpened(str.id))
            out.push_back(QVariantMap{{"id", q(str.id)}, {"name", strategyName(str)},
                                      {"composition", constructionText(str.construction)},
                                      {"image", imageSource(q(str.icon_id), "strategy")}});
    return out;
}

QVariantMap AppController::mode3Suggestion() {
    const int id = config_.meta_stratagem.mode3_suggest_stratagem_id;
    if (id <= 0 || mode3SuggestionShown_ || !repo_.stratagem(id) || progress_->isStudied(id)) return {};
    mode3SuggestionShown_ = true;
    return {{"id", id}, {"text", tf("ui.mode3.suggest_stratagem", {{"n", id}, {"name", stratagemName(id)}})}};
}

std::set<core::StratagemId> AppController::excludedStratagems(int mode) const {
    // Режимы 3–6 (0.0.378, с 0.0.38 и режим 3 — ответ Fil А5): стратагема 35 — сама механика построения
    // стратегий, режим 3 и есть она, поэтому в выборе её нет.
    if (mode < 3 || mode > 6) return {};
    const auto& ids = config_.meta_stratagem.modes_3_6_excluded_stratagem_ids;
    return {ids.begin(), ids.end()};
}

QVariantList AppController::constructorStratagems(int mode) const {
    const auto excluded = excludedStratagems(mode);
    QVariantList out;
    for (const auto& v : studiedStratagems())
        if (excluded.count(v.toMap().value("id").toInt()) == 0) out.push_back(v);
    return out;
}

QVariantList AppController::constructorStrategies(int mode) const {
    const auto excluded = excludedStratagems(mode);
    if (excluded.empty()) return openedStrategies();
    QVariantList out;
    for (const auto& v : openedStrategies()) {
        const auto* str = repo_.strategy(u(v.toMap().value("id").toString()));
        if (!str) continue;
        const auto ids = constructor::stratagemsOf(str->construction, repo_);
        if (std::none_of(ids.begin(), ids.end(), [&](core::StratagemId id) { return excluded.count(id) != 0; }))
            out.push_back(v);
    }
    return out;
}

bool AppController::isStrategyOpened(const QString& id) const { return progress_->isStrategyOpened(u(id)); }

QVariantMap AppController::strategyCard(const QString& id) const {
    const auto* str = repo_.strategy(u(id));
    if (!str) return {};
    QVariantList examples;
    for (const auto& e : str->examples)
        examples.push_back(QVariantMap{{"text", s(e.text_key)}, {"breakdown", s(e.breakdown_key)}});
    return {{"id", q(str->id)},
            {"name", strategyName(*str)},
            {"image", imageSource(q(str->icon_id), "strategy")},
            {"composition", constructionText(str->construction)},
            {"essence", s(str->essence_key)},
            {"opportunity", s(str->opportunity_key)},
            {"interaction", s(str->interaction_key)},
            {"differenceFromSum", s(str->difference_from_sum_key)},
            {"worksWhen", s(str->works_when_key)},
            {"failsWhen", s(str->fails_when_key)},
            {"summary", s(str->summary_key)},
            {"examples", examples}};
}

void AppController::loadStrategy(QObject* model, const QString& id) const {
    auto* m = asModel(model);
    const auto* str = repo_.strategy(u(id));
    if (!m || !str) return;
    if (!m->load(str->construction)) m->load(Node::strategy(str->id)); // слишком глубокое дерево — целиком
}

QVariantMap AppController::findAndReveal(const core::Construction& c, FoundIn where) {
    const auto r = constructor::findStrategies(c, repo_, policy());
    if (r.matches.empty()) return {{"found", false}};
    const auto& id = r.matches.front();
    const bool isNew = progress_->onStrategyFound(id, where);
    if (isNew) saveProgress();
    const auto* str = repo_.strategy(id);
    return {{"found", true}, {"isNew", isNew}, {"strategyId", q(id)}, {"name", str ? strategyName(*str) : q(id)}};
}

int AppController::exploreMaxSelected() const { return config_.explore.max_selected; }

QVariantMap AppController::matchSelection(const QVariantList& stratagemIds) {
    // 0.0.38 (ответ Fil А2): порядок нажатий — последовательность. Сначала «затем», потом параллельная связь.
    if (stratagemIds.size() < 2) return {{"found", false}};
    std::vector<Node> items;
    for (const auto& v : stratagemIds) items.push_back(Node::stratagem(v.toInt()));
    const auto seq = Node::block(NodeType::Sequence, items);
    if (auto r = findAndReveal(seq, FoundIn::Mode31); r.value("found").toBool()) return r;
    const auto par = Node::block(NodeType::Parallel, std::move(items));
    // Параллельная стратегия не открывается сразу: её предлагается собрать в конструкторе (там она и откроется).
    const bool parallel = !constructor::findStrategies(par, repo_, policy()).matches.empty();
    return {{"found", false}, {"parallelAvailable", parallel}};
}

QVariantMap AppController::matchConstruction(QObject* model) {
    auto* m = asModel(model);
    if (!m || !m->construction()) return {{"found", false}};
    return findAndReveal(*m->construction(), FoundIn::Mode31);
}

bool AppController::markStrategyFound(const QString& id, const QString& where) {
    if (!repo_.strategy(u(id))) return false;
    const bool isNew = progress_->onStrategyFound(u(id), foundInFrom(where));
    if (isNew) saveProgress();
    return isNew;
}

QVariantMap AppController::compareGuess(const QString& strategyId, const QString& text) const {
    const auto* str = repo_.strategy(u(strategyId));
    if (!str) return {};
    const char sep = config_.strategy_guess.synonym_separator.empty() ? '|' : config_.strategy_guess.synonym_separator[0];
    std::vector<modes::strategies::KeywordGroup> groups;
    for (const auto& key : str->keyword_group_keys)
        if (const QString g = s(key); !g.isEmpty()) groups.push_back(modes::strategies::parseGroup(u(g), sep));
    const auto r = modes::strategies::compareGuess(u(text), groups, config_.strategy_guess.close_min_share,
                                                    config_.strategy_guess.right_min_share);
    const QString name = modes::strategies::guessResultName(r);
    return {{"result", name}, {"text", t(QStringLiteral("ui.strategy.guess.") + name)}};
}

QVariantList AppController::userConstructions() const {
    QVariantList out;
    for (const auto& c : user_.constructions)
        out.push_back(QVariantMap{{"id", q(c.id)}, {"name", q(c.name)}, {"description", q(c.description)},
                                  {"image", imageSource(q(c.icon_id), "user_pick")},
                                  {"composition", constructionText(c.construction)}});
    return out;
}

QString AppController::saveUserConstruction(QObject* model, const QString& name, const QString& description,
                                            const QString& iconId, const QString& derivedFrom) {
    auto* m = asModel(model);
    if (!m || !m->construction()) return {};
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    core::UserConstruction c;
    c.id = "uc_" + std::to_string(QDateTime::currentMSecsSinceEpoch());
    c.name = u(name.trimmed().isEmpty() ? t("ui.constructor.untitled") : name.trimmed());
    c.description = u(description);
    c.icon_id = u(iconId);
    c.construction = *m->construction();
    if (!derivedFrom.isEmpty()) c.derived_from = u(derivedFrom);
    c.created_at = c.updated_at = u(now);
    user_.constructions.push_back(c);
    saveUserData();
    emit userConstructionsChanged();
    return q(c.id);
}

void AppController::deleteUserConstruction(const QString& id) {
    auto& list = user_.constructions;
    list.erase(std::remove_if(list.begin(), list.end(), [&](const auto& c) { return c.id == u(id); }), list.end());
    saveUserData();
    emit userConstructionsChanged();
}

bool AppController::loadUserConstruction(QObject* model, const QString& id) const {
    auto* m = asModel(model);
    if (!m) return false;
    for (const auto& c : user_.constructions)
        if (c.id == u(id)) return m->load(c.construction);
    return false;
}

QVariantMap AppController::nextTask32(const QString& currentId) const {
    // 0.0.376: только задачи, все стратагемы эталона которых изучены. Нет таких — пояснение вместо задачи.
    // 0.0.38 (ответ Fil А5): и без задач, в эталоне которых есть 35.
    const auto sel = modes::strategies::selectTasks32(repo_, progress_->get().studied, excludedStratagems(3));
    const auto* sit = pickNext(sel.available, currentId, "3.2");
    if (!sit)
        return {{"none", t(sel.state == modes::strategies::Task32Pool::NoneForStudied
                               ? QStringLiteral("ui.tasks.none_for_studied")
                               : QStringLiteral("ui.tasks.none"))}};
    auto m = situationBase(*sit);
    m["task"] = s(sit->task_3_2->task_key);
    return m;
}

QVariantMap AppController::checkTask32(const QString& situationId, QObject* model) {
    const auto* sit = repo_.situation(u(situationId));
    auto* m = asModel(model);
    if (!sit || !sit->task_3_2 || !m || !m->construction()) return {};
    const bool ok = constructor::matchesReference(*m->construction(), sit->task_3_2->reference_solution, repo_, policy());
    // В 1.0.0 только Correct | Incorrect (config.version_1_0_0_limits.mode3_2_partially_correct = false).
    const auto verdict = ok ? core::Verdict::Correct : core::Verdict::Incorrect;
    QVariantMap r{{"verdict", core::verdictName(verdict)},
                  {"verdictText", t(QStringLiteral("ui.result.") + core::verdictName(verdict))},
                  {"explanation", s(ok ? sit->task_3_2->correct_explanation_key : sit->task_3_2->incorrect_breakdown_key)},
                  {"reference", constructionText(sit->task_3_2->reference_solution)}};
    r["strategy"] = findAndReveal(*m->construction(), FoundIn::Mode32); // результат 3.2 не сохраняется
    return r;
}

void AppController::loadTask32Reference(QObject* model, const QString& situationId) const {
    const auto* sit = repo_.situation(u(situationId));
    // Эталон, который редактор не раскрывает (параллельный блок из последовательностей), не загружается,
    // модель остаётся пустой — экран покажет эталон записью (0.0.373).
    if (auto* m = asModel(model); m && sit && sit->task_3_2) m->load(sit->task_3_2->reference_solution);
}

// ---------------------------------------------------------------- режим 4

QVariantMap AppController::nextPractice(const QString& currentId) const {
    // 0.0.377: как в 3.2 — только задачи, все стратагемы эталона которых изучены; иначе пояснение.
    const auto sel = modes::llm::selectForStudied(repo_, SituationMode::Practice, progress_->get().studied,
                                                 excludedStratagems(4)); // 0.0.378: без задач с 35
    const auto* sit = pickNext(sel.available, currentId, "4");
    if (!sit)
        return {{"none", t(sel.state == modes::llm::StudiedPool::NoneForStudied
                               ? QStringLiteral("ui.practice.none_for_studied")
                               : QStringLiteral("ui.practice.none"))}};
    auto m = situationBase(*sit);
    m["goal"] = sit->goal_key ? s(*sit->goal_key) : QString();
    m["analysis"] = sit->prepared_analysis_key ? s(*sit->prepared_analysis_key) : QString();
    return m;
}

QVariantMap AppController::submitPractice(const QString& situationId, QObject* model, const QString& plan) {
    const auto* sit = repo_.situation(u(situationId));
    auto* m = asModel(model);
    if (!sit || !m || !m->construction()) return {};
    core::AnalyticsRecord rec;
    rec.id = "a_" + std::to_string(QDateTime::currentMSecsSinceEpoch());
    rec.mode = 4;
    rec.situation = sit->id;
    rec.submitted_at = u(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    rec.construction = *m->construction();
    rec.plan = u(plan.trimmed()); // 0.0.38: необязательный «План» (ответ Fil А8)

    QVariantMap r;
    if (sit->practice_4) {
        // Проверка по эталону без LLM. Эталон — один из хороших ответов, поэтому «отличается», а не «неверно».
        // 0.0.38 (ответ Fil А3): третий ответ — «близко к эталону».
        const auto v = modes::llm::comparePractice(*rec.construction, sit->practice_4->reference_solution, repo_,
                                                   policy(), config_.practice_check.partial_min_share);
        rec.verdict = v == modes::llm::PracticeVerdict::Matches ? "correct"
                    : v == modes::llm::PracticeVerdict::Close   ? "partially_correct"
                                                                : "incorrect";
        r["checked"] = true;
        r["matches"] = v == modes::llm::PracticeVerdict::Matches;
        r["verdict"] = QString::fromLatin1(modes::llm::practiceVerdictName(v));
        r["verdictText"] = t(QStringLiteral("ui.practice.verdict.") + modes::llm::practiceVerdictName(v));
        r["reference"] = constructionText(sit->practice_4->reference_solution);
        r["explanation"] = s(sit->practice_4->reference_explanation_key);
    } else {
        r["checked"] = false;
        r["verdictText"] = t("ui.common.check_next_version");
    }
    r["planCheck"] = builtinPlanCheck(plan, &*rec.construction); // 0.1.02: встроенный бот
    user_.analytics.push_back(rec);
    saveUserData();
    r["recordId"] = q(rec.id);
    r["strategy"] = findAndReveal(*rec.construction, FoundIn::Mode4);
    if (progress_->onPracticeCompleted(sit->id)) saveProgress();
    return r;
}

void AppController::loadPracticeReference(QObject* model, const QString& situationId) const {
    const auto* sit = repo_.situation(u(situationId));
    if (auto* m = asModel(model); m && sit && sit->practice_4) m->load(sit->practice_4->reference_solution);
}

// ---------------------------------------------------------------- режим 5

QVariantMap AppController::nextAnalyst(const QString& currentId) const {
    // 0.0.377: только ситуации, все стратагемы эталона которых изучены; иначе пояснение.
    const auto sel = modes::llm::selectForStudied(repo_, SituationMode::Analyst, progress_->get().studied,
                                                 excludedStratagems(5)); // 0.0.378: без ситуаций с 35
    const auto* sit = pickNext(sel.available, currentId, "5");
    if (!sit)
        return {{"none", t(sel.state == modes::llm::StudiedPool::NoneForStudied
                               ? QStringLiteral("ui.analyst.none_for_studied")
                               : QStringLiteral("ui.analyst.none"))}};
    auto m = situationBase(*sit);
    QVariantList briefing;
    if (sit->briefing) {
        const auto& b = *sit->briefing;
        const std::pair<const char*, const std::optional<core::LangKey>*> fields[] = {
            {"role", &b.role_key},           {"participants", &b.participants_key},
            {"objects", &b.objects_key},     {"resources", &b.resources_key},
            {"circumstances", &b.circumstances_key}, {"constraints", &b.constraints_key}};
        for (const auto& [name, key] : fields)
            if (*key) briefing.push_back(QVariantMap{{"label", t(QStringLiteral("ui.analyst.briefing.") + name)},
                                                     {"text", s(**key)}});
    }
    m["briefing"] = briefing;
    m["analysis"] = sit->prepared_analysis_key ? s(*sit->prepared_analysis_key) : QString();
    return m;
}

QVariantMap AppController::submitAnalyst(const QString& situationId, const QString& analysis, QObject* model,
                                         const QString& plan) {
    const auto* sit = repo_.situation(u(situationId));
    if (!sit) return {};
    core::AnalyticsRecord rec;
    rec.id = "a_" + std::to_string(QDateTime::currentMSecsSinceEpoch());
    rec.mode = 5;
    rec.situation = sit->id;
    rec.submitted_at = u(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (auto* m = asModel(model)) rec.construction = m->construction();
    rec.analysis = u(analysis);
    rec.plan = u(plan);
    // Альфа: три части сохраняются вместе; проверка LLM появится в бете.
    user_.analytics.push_back(rec);
    saveUserData();
    QVariantMap r{{"message", llmReady() ? QString() : t("ui.analyst.check_next_version")}, {"recordId", q(rec.id)}};
    // 0.1.02: встроенный бот без ИИ — сверка стратегических элементов с эталоном и поиск стратагем в плане.
    const core::Construction* ref = sit->practice_4 ? &sit->practice_4->reference_solution
                                  : sit->task_3_2   ? &sit->task_3_2->reference_solution : nullptr;
    if (rec.construction && ref) {
        const auto v = modes::llm::comparePractice(*rec.construction, *ref, repo_, policy(),
                                                   config_.practice_check.partial_min_share);
        r["verdict"] = QString::fromLatin1(modes::llm::practiceVerdictName(v));
        r["verdictText"] = t(QStringLiteral("ui.practice.verdict.") + modes::llm::practiceVerdictName(v));
        r["reference"] = constructionText(*ref);
    }
    if (rec.construction) r["planCheck"] = builtinPlanCheck(plan, &*rec.construction);
    if (rec.construction) r["strategy"] = findAndReveal(*rec.construction, FoundIn::Mode5);
    return r;
}

// ---------------------------------------------------------------- общее

int AppController::textWarningChars(int mode) const {
    return mode == 5 ? config_.text_limits.mode5_warning_chars : config_.text_limits.mode4_warning_chars;
}

int AppController::textHardLimitChars(int mode) const {
    return mode == 5 ? config_.text_limits.mode5_hard_limit_chars : config_.text_limits.mode4_hard_limit_chars;
}

void AppController::resetProgress() {
    progress_->reset();
    user_ = core::UserData{};
    QFile::remove(profileDir() + QStringLiteral("/free_game.json")); // ответы режима 6 (пишет LocalAi)
    cycles_.clear();
    saveTaskCycles();
    saveUserData();
    saveProgress();
    emit userConstructionsChanged();
}

QString AppController::dataLog() const {
    QStringList lines;
    for (const auto& e : log_.entries()) lines << q(e);
    return lines.join(QLatin1Char('\n'));
}

// ---------------------------------------------------------------- выбор задач (0.0.38, ответ Fil А6)

const core::Situation* AppController::pickNext(const std::vector<const core::Situation*>& list,
                                               const QString& currentId, const std::string& mode) const {
    const auto& cm = config_.task_selection.cycle_modes;
    if (std::find(cm.begin(), cm.end(), mode) != cm.end()) { // бета 0.1.0 (п. 15): режим 2 и 3.2
        const auto* sit = core::pickCycle(list, cycles_[mode], u(currentId),
                                          [] { return QRandomGenerator::global()->generateDouble(); },
                                          mode == "3.2" ? &config_.task_selection : nullptr);
        saveTaskCycles();
        return sit;
    }
    auto& recent = recent_[mode];
    if (!currentId.isEmpty()) recent.push(u(currentId), config_.task_selection.recent_exclude_count);
    const auto* sit = core::pickTask(list, recent.ids(), config_.task_selection,
                                     [] { return QRandomGenerator::global()->generateDouble(); });
    if (sit) recent.push(sit->id, config_.task_selection.recent_exclude_count);
    return sit;
}

// ---------------------------------------------------------------- LLM, тестовое подключение (0.0.38, ответ Fil А8)

// 0.1.02: ИИ-наставник. Поставщик, адрес, модель и ключ игрока — в настройках устройства (ai/<поставщик>/…).
// Ключ разработчика в приложении не хранится и не передаётся.

bool AppController::llmEnabled() const { return llmCfg_.enabled && !llmCfg_.providers.empty() && mode4Prompt_; }

QString AppController::aiProvider() const {
    const QString p = QSettings().value(QStringLiteral("ai/provider"), q(llmCfg_.provider)).toString();
    return llmCfg_.providers.count(u(p)) ? p : q(llmCfg_.provider);
}

modes::llm::LlmCheckConfig::ProviderProfile AppController::aiProfile() const {
    const QString id = aiProvider();
    auto it = llmCfg_.providers.find(u(id));
    if (it == llmCfg_.providers.end()) return {};
    auto p = it->second;
    QSettings st;
    const QString url = st.value(QStringLiteral("ai/%1/url").arg(id)).toString().trimmed();
    const QString model = st.value(QStringLiteral("ai/%1/model").arg(id)).toString().trimmed();
    if (!url.isEmpty()) p.url = u(url);
    if (!model.isEmpty()) p.model = u(model);
    return p;
}

QString AppController::llmApiKey() const {
    return QSettings().value(QStringLiteral("ai/%1/key").arg(aiProvider())).toString().trimmed();
}

bool AppController::botSelected() const { return aiProvider() == QLatin1String("bot"); }

const std::optional<modes::llm::PromptTemplate>& AppController::prompt(int mode) const {
    if (botSelected()) return mode == 4 ? botPrompt4_ : botPrompt5_;
    return mode == 4 ? mode4Prompt_ : mode5Prompt_;
}

bool AppController::llmReady() const {
    if (botSelected()) return llmEnabled() && bot_ && bot_->available();
    const auto p = aiProfile();
    return llmEnabled() && !llmApiKey().isEmpty() && !p.url.empty() && !p.model.empty();
}

void AppController::setLlmApiKey(const QString& key) {
    // Ключ хранится только в настройках устройства: не в прогрессе, не в базах и не в репозитории.
    const QString name = QStringLiteral("ai/%1/key").arg(aiProvider());
    if (key.trimmed().isEmpty()) QSettings().remove(name);
    else QSettings().setValue(name, key.trimmed());
    emit llmChanged();
}

QVariantList AppController::aiProviders() const {
    QVariantList out;
    for (const char* id : {"bot", "claude", "openai", "deepseek", "custom"}) {
        auto it = llmCfg_.providers.find(id);
        if (it == llmCfg_.providers.end()) continue;
        out.push_back(QVariantMap{{"id", id}, {"name", t(QStringLiteral("ui.ai.provider.") + id)},
                                  {"defaultModel", q(it->second.model)}, {"needsUrl", it->second.url.empty()},
                                  {"help", id == std::string("bot") ? QString() : t(QStringLiteral("ui.ai.help.") + id)}});
    }
    return out;
}

QVariantMap AppController::aiSettings() const {
    const QString id = aiProvider();
    QSettings st;
    return {{"provider", id},
            {"url", st.value(QStringLiteral("ai/%1/url").arg(id)).toString()},
            {"model", st.value(QStringLiteral("ai/%1/model").arg(id)).toString()},
            {"keySet", !llmApiKey().isEmpty()},
            {"ready", llmReady()}};
}

void AppController::saveAiSettings(const QString& provider, const QString& url, const QString& model, const QString& key) {
    if (!llmCfg_.providers.count(u(provider))) return;
    QSettings st;
    st.setValue(QStringLiteral("ai/provider"), provider);
    auto put = [&st, &provider](const char* name, const QString& v) {
        const QString k = QStringLiteral("ai/%1/%2").arg(provider, QLatin1String(name));
        if (v.trimmed().isEmpty()) st.remove(k); else st.setValue(k, v.trimmed());
    };
    put("url", url);
    put("model", model);
    if (!key.trimmed().isEmpty()) put("key", key);
    emit llmChanged();
}

void AppController::selectAiProvider(const QString& provider) {
    if (!llmCfg_.providers.count(u(provider))) return;
    QSettings().setValue(QStringLiteral("ai/provider"), provider);
    emit llmChanged();
}

bool AppController::aiHintNeeded(int mode) {
    // Режим 6 проверяет только бот, поэтому выбранный сетевой сервис на него не влияет.
    if ((mode == 6 ? bot_ && bot_->available() : llmReady()) || aiHintShown_.count(mode)) return false;
    aiHintShown_.insert(mode);
    return true;
}

QVariantMap AppController::builtinPlanCheck(const QString& plan, const core::Construction* c) const {
    // 0.1.02: встроенный бот — какие выбранные стратагемы упомянуты в «Плане» (номер «№N» или название).
    if (plan.trimmed().isEmpty() || !c) return {};
    std::map<core::StratagemId, std::vector<std::string>> names;
    for (const auto& st : repo_.stratagems()) {
        auto& list = names[st.id];
        auto add = [&list](const QString& v) {
            for (QString part : v.split(QRegularExpression(QStringLiteral("[/«»|]")), Qt::SkipEmptyParts)) {
                part = part.trimmed().toLower();
                if (part.size() >= 4) list.push_back(u(part));
            }
        };
        add(stratagemName(st.id));
        for (const char* suffix : {".name_alt", ".name_more"}) {
            const std::string key = "stratagem." + std::to_string(st.id) + suffix;
            if (lang_.has(key)) add(s(key));
        }
    }
    const auto ids = constructor::stratagemsOf(*c, repo_);
    const auto r = modes::llm::checkPlanMentions(u(plan.toLower()), ids, names);
    auto list = [this](const std::vector<core::StratagemId>& v) {
        QStringList out;
        for (auto id : v) out << tf("ui.constructor.number", {{"n", id}}) + QStringLiteral(" «") + stratagemName(id) + QStringLiteral("»");
        return out.join(QStringLiteral(", "));
    };
    QStringList lines;
    if (!r.mentioned.empty()) lines << tf("ui.bot.plan_mentioned", {{"list", list(r.mentioned)}});
    if (!r.missing.empty()) lines << tf("ui.bot.plan_missing", {{"list", list(r.missing)}});
    if (!r.extra.empty()) lines << tf("ui.bot.plan_extra", {{"list", list(r.extra)}});
    return {{"text", lines.join(QLatin1Char('\n'))}, {"allMentioned", r.missing.empty()}};
}

modes::llm::ConstructionNames AppController::constructionNames() const {
    modes::llm::ConstructionNames names;
    for (const auto& st : repo_.stratagems()) names.stratagems[st.id] = u(stratagemName(st.id));
    for (const auto& str : repo_.strategies()) names.strategies[str.id] = u(strategyName(str));
    return names;
}

QVariantList AppController::userConstructionsFor(int mode) const {
    // Конструкции, которые нельзя собрать в этом режиме (неизученная стратагема, закрытая стратегия, №35),
    // не предлагаются: раньше нажатие на них молча очищало решение (0.0.381).
    const auto excluded = excludedStratagems(mode);
    const auto& opened = progress_->get();
    QVariantList out;
    const auto all = userConstructions();
    for (size_t i = 0; i < user_.constructions.size(); ++i) {
        const auto& c = user_.constructions[i];
        bool ok = true;
        std::function<void(const Node&)> walk = [&](const Node& n) {
            if (!ok) return;
            if (n.type == NodeType::Stratagem) ok = opened.studied.count(n.stratagem_id) && !excluded.count(n.stratagem_id);
            else if (n.type == NodeType::Strategy) {
                ok = progress_->isStrategyOpened(n.strategy_id);
                if (ok)
                    if (const auto* str = repo_.strategy(n.strategy_id)) walk(str->construction);
            } else
                for (const auto& it : n.items) walk(it);
        };
        walk(c.construction);
        if (ok) out.push_back(all[static_cast<int>(i)]);
    }
    return out;
}

bool AppController::requestPracticeFeedback(const QString& situationId, QObject* model, const QString& plan,
                                            const QString& recordId) {
    const auto* sit = repo_.situation(u(situationId));
    auto* m = asModel(model);
    if (!llmReady() || !prompt(4) || !sit || !m || !m->construction()) return false;
    modes::llm::Mode4Input in;
    in.situation = u(s(sit->text_key));
    in.goal = sit->goal_key ? u(s(*sit->goal_key)) : std::string();
    in.prepared_analysis = sit->prepared_analysis_key ? u(s(*sit->prepared_analysis_key)) : std::string();
    const auto names = constructionNames();
    if (sit->practice_4) {
        in.reference_solution = modes::llm::describeConstruction(sit->practice_4->reference_solution, names);
        in.reference_explanation = u(s(sit->practice_4->reference_explanation_key));
    }
    in.user_solution = modes::llm::describeConstruction(*m->construction(), names);
    if (!plan.trimmed().isEmpty()) in.user_text = u(plan.trimmed());
    sendLlmCheck(4, modes::llm::buildMode4Request(checkCfg(), *prompt(4), in, scoring()), recordId);
    return true;
}

bool AppController::requestAnalystFeedback(const QString& situationId, const QString& analysis, QObject* model,
                                           const QString& plan, const QString& recordId) {
    const auto* sit = repo_.situation(u(situationId));
    auto* m = asModel(model);
    if (!llmReady() || !prompt(5) || !sit) return false;
    // Режим 5: аналитика, стратегические элементы и план уходят одним запросом, оцениваются раздельно.
    modes::llm::Mode5Input in;
    in.situation = u(s(sit->text_key));
    in.goal = sit->goal_key ? u(s(*sit->goal_key)) : std::string();
    if (sit->briefing) {
        const auto& br = *sit->briefing;
        const std::pair<const char*, const std::optional<core::LangKey>*> fields[] = {
            {"role", &br.role_key},           {"participants", &br.participants_key},
            {"objects", &br.objects_key},     {"resources", &br.resources_key},
            {"circumstances", &br.circumstances_key}, {"constraints", &br.constraints_key}};
        for (const auto& [name, key] : fields)
            if (*key) in.briefing += u(t(QStringLiteral("ui.analyst.briefing.") + name) + ": " + s(**key)) + "\n";
    }
    in.prepared_analysis = sit->prepared_analysis_key ? u(s(*sit->prepared_analysis_key)) : std::string();
    in.user_analysis = u(analysis.trimmed());
    if (m && m->construction()) in.user_elements = modes::llm::describeConstruction(*m->construction(), constructionNames());
    in.user_plan = u(plan.trimmed());
    sendLlmCheck(5, modes::llm::buildMode5Request(checkCfg(), *prompt(5), in, scoring()), recordId);
    return true;
}

void AppController::sendLlmCheck(int mode,
                                 const std::variant<modes::llm::BuiltRequest, modes::llm::BuildError>& built,
                                 const QString& recordId) {
    grantTokens();
    if (mode != 4 && !wallet_->canStart(modes::llm::featureForMode(mode))) {
        QTimer::singleShot(0, this, [this, mode] {
            emit llmFeedback({{"mode", mode}, {"ok", false}, {"error", t("ui.llm.error.tokens")}});
        });
        return;
    }
    if (std::holds_alternative<modes::llm::BuildError>(built)) {
        QTimer::singleShot(0, this, [this, mode] {
            emit llmFeedback({{"mode", mode}, {"ok", false}, {"error", t("ui.llm.error.too_large")}});
        });
        return;
    }
    const auto& req = std::get<modes::llm::BuiltRequest>(built);
    const bool truncated = req.input_truncated;
    if (botSelected()) { // 0.2.0: проверка на телефоне, в сеть ничего не уходит
        const auto payload = nlohmann::json::parse(req.request.payload_json, nullptr, false);
        bot_->checkMessage(payload.is_object() ? payload.value("user", std::string()) : std::string(),
                           [this, mode, truncated, recordId](const QString& scored, const QString& error) {
            const auto check = error.isEmpty()
                ? modes::llm::parseScoredCheck(scored.toStdString(), mode, botCfg_, botScoring_) : std::nullopt;
            if (check) return acceptCheck(mode, *check, truncated, recordId, true);
            emit llmFeedback({{"mode", mode}, {"ok", false}, {"bot", true},
                              {"error", error.isEmpty() ? t("ui.mentor.error.model") : error}});
        });
        return;
    }
    const auto profile = aiProfile();
    const QByteArray body =
        QByteArray::fromStdString(modes::llm::providerRequestBody(llmCfg_, profile, profile.model, req.request));
    llm_->post(q(profile.url), q(profile.api), llmApiKey(), q(llmCfg_.api_version), body, llmCfg_.timeout_ms,
               [this, mode, truncated, recordId, profile](bool ok, int status, const QByteArray& data) {
        auto fail = [&](const QString& text) { emit llmFeedback({{"mode", mode}, {"ok", false}, {"error", text}}); };
        if (!ok) return fail(t("ui.llm.error.network"));
        const auto api = modes::llm::parseProviderResponse(profile, data.toStdString());
        if (!api.error.empty() || status >= 400)
            return fail(tf(status == 401 ? QStringLiteral("ui.llm.error.key") : QStringLiteral("ui.llm.error.api"),
                           {{"status", status}, {"message", q(api.error)}}));
        const auto check = api.text ? modes::llm::parseScoredCheck(*api.text, mode, llmCfg_, config_.scoring) : std::nullopt;
        if (!check) return fail(t("ui.llm.error.format"));
        acceptCheck(mode, *check, truncated, recordId, false);
    });
}

void AppController::acceptCheck(int mode, const modes::llm::ScoredCheck& check, bool truncated, const QString& recordId,
                                bool byBot) {
    // Бета 0.1.0 (п. 1): списание за проверку; режим 4 может уйти в минус (спецификация 5.1).
    wallet_->charge(modes::llm::featureForMode(mode), mode == 4);
    saveTokens();

    // Балл и разбор — в личную аналитику (4.1), к той же отправке.
    for (auto& rec : user_.analytics)
        if (rec.id == u(recordId)) {
            rec.llm_score = check.total;
            rec.llm_feedback = check.feedback;
            saveUserData();
            break;
        }
    QVariantList criteria;
    for (const auto& c : check.criteria)
        criteria.push_back(QVariantMap{{"label", t(QStringLiteral("ui.llm.criterion.") + q(c.criterion_id))},
                                       {"score", c.score}, {"text", q(c.explanation)}});
    QVariantMap r{{"mode", mode},
                  {"ok", true},
                  {"bot", byBot},
                  {"total", check.total},
                  {"totalText", tf("ui.llm.total", {{"score", check.total}, {"max", config_.scoring.scale_max}})},
                  {"criteria", criteria},
                  {"feedback", q(check.feedback)},
                  {"truncated", truncated ? t("ui.llm.truncated") : QString()}};
    QVariantList parts; // режим 5: раздельные разборы трёх частей
    const std::pair<const char*, const std::optional<std::string>*> sections[] = {
        {"ui.analyst.analysis", &check.analysis_feedback},
        {"ui.analyst.elements", &check.elements_feedback},
        {"ui.analyst.plan", &check.plan_feedback}};
    for (const auto& [key, text] : sections)
        if (*text) parts.push_back(QVariantMap{{"label", t(key)}, {"text", q(**text)}});
    r["parts"] = parts;
    if (check.plan_matches_strategy)
        r["planMatches"] = QVariantMap{{"label", t("ui.llm.criterion.plan_matches_strategy")},
                                       {"score", check.plan_matches_strategy->score},
                                       {"text", q(check.plan_matches_strategy->explanation)}};
    emit llmFeedback(r);
}

// ---------------------------------------------------------------- токены и круг задач (бета 0.1.0)

void AppController::grantTokens() {
    const std::string today = u(QDate::currentDate().toString(Qt::ISODate));
    if (wallet_ && wallet_->grantDaily(today, config_.tokens.daily_grant)) saveTokens();
}

void AppController::saveTokens() {
    nlohmann::json j{{"balance", wallet_->balance()}, {"last_grant", wallet_->lastGrant()}};
    writeProfileFile(QStringLiteral("tokens.json"), j.dump());
    emit tokensChanged();
}

QString AppController::tokenBalanceText() const {
    return tf("ui.settings.tokens_balance", {{"n", QString::number(wallet_ ? wallet_->balance() : 0, 'f', 6)}});
}

void AppController::saveTaskCycles() const {
    nlohmann::json j = nlohmann::json::object();
    for (const auto& [mode, ids] : cycles_) j[mode] = std::vector<std::string>(ids.begin(), ids.end());
    writeProfileFile(QStringLiteral("task_cycle.json"), j.dump());
}

