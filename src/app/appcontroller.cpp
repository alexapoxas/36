#include "appcontroller.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <algorithm>

#include "constructormodel.h"
#include "core/json_io.h"
#include "modes/learning/recognition.h"
#include "modes/strategies/guess.h"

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

// Случайная ситуация из списка, по возможности не текущая (Q-06: случайный выбор без ограничений).
const core::Situation* pickRandom(const std::vector<const core::Situation*>& list, const QString& currentId) {
    if (list.empty()) return nullptr;
    std::vector<const core::Situation*> pool;
    for (const auto* s : list)
        if (q(s->id) != currentId) pool.push_back(s);
    if (pool.empty()) pool = list;
    return pool[QRandomGenerator::global()->bounded(static_cast<int>(pool.size()))];
}

FoundIn foundInFrom(const QString& where) {
    if (where == QLatin1String("3.2")) return FoundIn::Mode32;
    if (where == QLatin1String("4")) return FoundIn::Mode4;
    if (where == QLatin1String("5")) return FoundIn::Mode5;
    return FoundIn::Mode31;
}

} // namespace

AppController::AppController(QObject* parent) : QObject(parent) {
    try {
        config_ = core::parseConfig(u(readResource(QStringLiteral(":/config/game_config.json"))));
    } catch (const core::ConfigError& e) {
        startupError_ = QString::fromUtf8(e.what());
    }
    progress_ = std::make_unique<core::ProgressService>(config_);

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
    return st ? s(st->name_key) : QString::number(id);
}

QVariantList AppController::stratagemList() const {
    std::vector<const core::Stratagem*> list;
    for (const auto& st : repo_.stratagems()) list.push_back(&st);
    if (config_.study_order.recommended_direction == "descending")
        std::reverse(list.begin(), list.end()); // рекомендуемый порядок 36 → 35 → … (подсказка, не ограничение)
    QVariantList out;
    for (const auto* st : list)
        out.push_back(QVariantMap{{"id", st->id}, {"name", s(st->name_key)},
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
                  {"name", s(st->name_key)},
                  {"essence", s(st->essence_key)},
                  {"mechanism", s(st->mechanism_key)},
                  {"image", imageSource(q(st->image_id), "stratagem")},
                  {"studied", progress_->isStudied(st->id)}};
    // Второе название (W-C1): ключ stratagem.N.name_alt, если он есть.
    const std::string altKey = "stratagem." + std::to_string(st->id) + ".name_alt";
    m["nameAlt"] = lang_.has(altKey) ? q(lang_.tr(altKey)) : QString();
    QVariantList diffs;
    for (const auto& d : st->differences)
        diffs.push_back(QVariantMap{{"id", d.stratagem_id}, {"name", stratagemName(d.stratagem_id)}, {"text", s(d.text_key)}});
    m["differences"] = diffs;
    QVariantList examples;
    for (const auto& sid : st->example_situation_ids) {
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
            out.push_back(QVariantMap{{"id", st.id}, {"name", s(st.name_key)},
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
    const auto* sit = pickRandom(eligible, currentId);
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
    return {{"type", "strategy"}, {"id", q(n.strategy_id)}, {"name", str ? s(str->name_key) : q(n.strategy_id)},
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
        return QStringLiteral("«%1»").arg(str ? s(str->name_key) : q(c.strategy_id));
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
            out.push_back(QVariantMap{{"id", q(str.id)}, {"name", s(str.name_key)},
                                      {"composition", constructionText(str.construction)},
                                      {"image", imageSource(q(str.icon_id), "strategy")}});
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
            {"name", s(str->name_key)},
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
    return {{"found", true}, {"isNew", isNew}, {"strategyId", q(id)}, {"name", str ? s(str->name_key) : q(id)}};
}

QVariantMap AppController::matchSelection(const QVariantList& stratagemIds) {
    if (stratagemIds.size() < 2) return {{"found", false}};
    std::vector<Node> items;
    for (const auto& v : stratagemIds) items.push_back(Node::stratagem(v.toInt()));
    const auto c = Node::block(NodeType::Parallel, std::move(items));
    return findAndReveal(c, FoundIn::Mode31);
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
    for (const auto& key : str->keyword_group_keys) groups.push_back(modes::strategies::parseGroup(lang_.tr(key), sep));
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
    const auto* sit = pickRandom(repo_.situationsFor(SituationMode::Task32), currentId);
    if (!sit) return {};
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
    if (auto* m = asModel(model); m && sit && sit->task_3_2) m->load(sit->task_3_2->reference_solution);
}

// ---------------------------------------------------------------- режим 4

QVariantMap AppController::nextPractice(const QString& currentId) const {
    const auto* sit = pickRandom(repo_.situationsFor(SituationMode::Practice), currentId);
    if (!sit) return {};
    auto m = situationBase(*sit);
    m["goal"] = sit->goal_key ? s(*sit->goal_key) : QString();
    m["analysis"] = sit->prepared_analysis_key ? s(*sit->prepared_analysis_key) : QString();
    return m;
}

QVariantMap AppController::submitPractice(const QString& situationId, QObject* model) {
    const auto* sit = repo_.situation(u(situationId));
    auto* m = asModel(model);
    if (!sit || !m || !m->construction()) return {};
    core::AnalyticsRecord rec;
    rec.id = "a_" + std::to_string(QDateTime::currentMSecsSinceEpoch());
    rec.mode = 4;
    rec.situation = sit->id;
    rec.submitted_at = u(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    rec.construction = *m->construction();

    QVariantMap r;
    if (sit->practice_4) {
        // Альфа: проверка по эталону без LLM. Эталон — один из хороших ответов, поэтому «отличается», а не «неверно».
        const bool same = constructor::matchesReference(*rec.construction, sit->practice_4->reference_solution, repo_, policy());
        rec.verdict = same ? "correct" : "incorrect";
        r["checked"] = true;
        r["matches"] = same;
        r["verdictText"] = t(same ? "ui.practice.matches_reference" : "ui.practice.differs_reference");
        r["reference"] = constructionText(sit->practice_4->reference_solution);
        r["explanation"] = s(sit->practice_4->reference_explanation_key);
    } else {
        r["checked"] = false;
        r["verdictText"] = t("ui.common.check_next_version");
    }
    user_.analytics.push_back(rec);
    saveUserData();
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
    const auto* sit = pickRandom(repo_.situationsFor(SituationMode::Analyst), currentId);
    if (!sit) return {};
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
    QVariantMap r{{"message", t("ui.analyst.check_next_version")}};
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
    saveUserData();
    saveProgress();
    emit userConstructionsChanged();
}

QString AppController::dataLog() const {
    QStringList lines;
    for (const auto& e : log_.entries()) lines << q(e);
    return lines.join(QLatin1Char('\n'));
}
