#include "localai.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QMetaObject>
#include <QSaveFile>
#include <QStandardPaths>

#include "constructormodel.h"
#include "core/config.h"
#include "modelfile.h"
#include "modes/llm/llm_check.h"

using namespace p36;


namespace {

std::string resource(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll().toStdString();
}

QString q(const std::string& s) { return QString::fromStdString(s); }

} // namespace

LocalAi::LocalAi(QObject* parent) : QObject(parent) {
    lang_.loadLanguage("ru_ru", resource(QStringLiteral(":/lang/ru_ru.json")), log_);
    lang_.setLanguage("ru_ru");
    repo_.load(resource(QStringLiteral(":/data/stratagems.json")), resource(QStringLiteral(":/data/situations.json")),
               resource(QStringLiteral(":/data/strategies.json")), log_);
    try {
        const std::string gameText = resource(QStringLiteral(":/config/game_config.json"));
        const auto game = nlohmann::json::parse(gameText);
        const auto ai = nlohmann::json::parse(resource(QStringLiteral(":/config/bot_config.json")));
        const auto prompts = ai::parsePrompts(resource(QStringLiteral(":/prompts/bot_questions.json")));
        if (!prompts) throw core::ConfigError("prompts/bot_questions.json");
        mentor_ = std::make_unique<ai::Mentor>(ai::parseMentorConfig(ai, game), *prompts, repo_,
                                               constructor::MatchPolicy::fromConfig(core::parseConfig(gameText)),
                                               [this](const std::string& key) { return lang_.tr(key); });
        maxUserChars_ = ai.at("limits").at("max_user_field_chars").get<int>();
        engine_ = std::make_unique<ai::LlamaEngine>(ai::parseEngineConfig(ai));
    } catch (const std::exception& e) {
        startupError_ = QString::fromUtf8(e.what());
    }
    available_ = mentor_ && engine_ && modelfile::exists();
}

LocalAi::~LocalAi() {
    quitting_ = true;
    cancel();
    if (worker_.joinable()) worker_.join();
}

QString LocalAi::tr36(const char* key) const { return q(lang_.tr(key)); }

QString LocalAi::errorText(const std::string& code) const {
    for (const char* known : {"missing", "space", "io", "timeout", "input", "busy"})
        if (code == known) return q(lang_.tr("ui.mentor.error." + code));
    return tr36("ui.mentor.error.model");
}

QString LocalAi::statusText() const {
    const char* key = stage_ == Stage::Copying ? "ui.mentor.stage.copying"
                    : stage_ == Stage::Loading ? "ui.mentor.stage.loading"
                    : stage_ == Stage::Checking ? "ui.mentor.stage.checking"
                    : available_ ? "ui.mentor.stage.ready" : "ui.mentor.stage.missing";
    return q(core::substitute(lang_.tr(key), "percent", std::to_string(static_cast<int>(progress_ * 100))));
}

void LocalAi::setStage(Stage s, double progress) {
    QMetaObject::invokeMethod(this, [this, s, progress] {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const bool newStage = s != stage_;
        stage_ = s;
        progress_ = progress;
        if (!newStage && now - lastEmitMs_ < 200) return; // экран не перерисовывается на каждый шаг
        lastEmitMs_ = now;
        emit statusChanged();
    }, Qt::QueuedConnection);
}

bool LocalAi::ensureLoaded(QString* error) {
    if (engine_->loaded()) return true;
    setStage(Stage::Loading, 0);
    QString code;
    const auto src = modelfile::open([this](double p) { setStage(Stage::Copying, p); return !quitting_.load(); }, &code);
    if (!src.ok()) {
        *error = errorText(code.toStdString());
        return false;
    }
    setStage(Stage::Loading, 0);
    const bool ok = src.file ? engine_->loadFile(src.file) : engine_->loadPath(src.path.toStdString());
    if (src.file) std::fclose(src.file);
    if (!ok) {
        qWarning().noquote() << "[P36] модель:" << q(engine_->error());
        *error = errorText("model");
    }
    return ok;
}

bool LocalAi::run(Job job) {
    if (!available_ || busy_) return false;
    if (worker_.joinable()) worker_.join(); // прошлая проверка уже закончилась (busy_ == false)
    busy_ = true;
    emit statusChanged();
    worker_ = std::thread([this, job = std::move(job)] {
        QString error;
        ai::CheckResult r;
        if (ensureLoaded(&error)) {
            setStage(Stage::Checking, 0);
            r = mentor_->check(*engine_, job.input, [this](double p) { setStage(Stage::Checking, p); });
            if (!r.error.empty()) {
                error = errorText(r.error);
                qWarning().noquote() << "[P36] проверка:" << q(r.error) << q(engine_->error());
            }
        }
        if (quitting_) return;
        QMetaObject::invokeMethod(this, [this, r, error, done = job.done] {
            busy_ = false;
            stage_ = Stage::Idle;
            progress_ = 0;
            if (r.stats.ms > 0) {
                auto num = [](double v, int digits) { return QString::number(v, 'f', digits).toStdString(); };
                std::string s = lang_.tr("ui.mentor.stats");
                s = core::substitute(s, "seconds", num(r.stats.ms / 1000, 0));
                s = core::substitute(s, "read", num(r.stats.tokens * 1000.0 / r.stats.ms, 1));
                s = core::substitute(s, "threads", std::to_string(engine_->threads()));
                lastStats_ = q(s);
                qInfo().noquote() << "[P36]" << lastStats_;
            }
            done(r, error);
            emit statusChanged();
        }, Qt::QueuedConnection);
    });
    return true;
}

void LocalAi::cancel() {
    if (engine_) engine_->cancel();
}

void LocalAi::checkMessage(const std::string& message, Done done) {
    auto in = ai::parseFields(message);
    if (in && in->reference_solution.empty()) // режим 5 эталон в запрос не кладёт: берём из базы по ситуации
        for (const auto& s : repo_.situations()) {
            if (lang_.tr(s.text_key) != in->situation) continue;
            if (s.practice_4) in->reference_solution = modes::llm::describeConstruction(s.practice_4->reference_solution);
            else if (s.task_3_2) in->reference_solution = modes::llm::describeConstruction(s.task_3_2->reference_solution);
            break;
        }
    const int mode = in ? in->mode : 0;
    const bool started = in && run({*in, [this, done, mode](const ai::CheckResult& r, const QString& error) {
        done(error.isEmpty() ? q(mentor_->toScoredCheckJson(r, mode)) : QString(), error);
    }});
    if (!started) {
        const QString text = errorText(!in ? "input" : !available_ ? "missing" : "busy");
        QMetaObject::invokeMethod(this, [done, text] { done({}, text); }, Qt::QueuedConnection);
    }
}

bool LocalAi::checkFree(const QString& situation, const QString& goal, QObject* model, const QString& plan) {
    auto* m = qobject_cast<ConstructorModel*>(model);
    if (!mentor_ || !m || !m->construction() || situation.trimmed().isEmpty() || goal.trimmed().isEmpty() || plan.trimmed().isEmpty()) return false;
    ai::CheckInput in;
    in.mode = 6;
    in.situation = situation.trimmed().toStdString();
    in.goal = goal.trimmed().toStdString();
    in.user_solution = modes::llm::describeConstruction(*m->construction());
    in.user_plan = plan.trimmed().toStdString();
    return run({in, [this, in](const ai::CheckResult& r, const QString& error) {
        if (!error.isEmpty()) {
            emit freeFeedback({{"ok", false}, {"error", error}});
            return;
        }
        saveFree(in, r);
        QVariantMap out{{"ok", true}, {"comment", q(mentor_->advice(r))}};
        if (r.choice) {
            out["choiceScore"] = mentor_->score(*r.choice);
            out["choiceText"] = q(mentor_->choiceText(r));
        }
        if (r.plan) {
            out["planScore"] = mentor_->score(*r.plan);
            out["planText"] = q(mentor_->planText(r));
        }
        emit freeFeedback(out);
    }});
}

// Ситуации игрока хранятся отдельно от общих баз и в них не попадают (спецификация, 4.3).
void LocalAi::saveFree(const ai::CheckInput& in, const ai::CheckResult& r) const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/profiles/local");
    const QString path = dir + QStringLiteral("/free_game.json");
    nlohmann::json all = nlohmann::json::array();
    if (QFile f(path); f.open(QIODevice::ReadOnly)) {
        auto old = nlohmann::json::parse(f.readAll().toStdString(), nullptr, false);
        if (old.is_array()) all = std::move(old);
    }
    nlohmann::json rec{{"submitted_at", QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString()},
                       {"situation", in.situation}, {"goal", in.goal}, {"solution", in.user_solution},
                       {"plan", in.user_plan}, {"advice", mentor_->advice(r)}};
    if (r.choice) rec["choice_score"] = mentor_->score(*r.choice);
    if (r.plan) rec["plan_score"] = mentor_->score(*r.plan);
    all.push_back(rec);
    QDir().mkpath(dir);
    QSaveFile f(path);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QByteArray::fromStdString(all.dump(1)));
        f.commit();
    }
}

bool LocalAi::benchmark() {
    // Образец — первая задача режима 4 из базы; ответом служит её же эталон. Ничего не сохраняется.
    for (const auto& sit : repo_.situations()) {
        if (!sit.practice_4 || !sit.goal_key) continue;
        ai::CheckInput in;
        in.mode = 4;
        in.situation = lang_.tr(sit.text_key);
        in.goal = lang_.tr(*sit.goal_key);
        in.reference_solution = in.user_solution = modes::llm::describeConstruction(sit.practice_4->reference_solution);
        in.reference_explanation = in.user_plan = lang_.tr(sit.practice_4->reference_explanation_key);
        return run({in, [this](const ai::CheckResult&, const QString& error) { if (!error.isEmpty()) lastStats_ = error; }});
    }
    return false;
}

int LocalAi::levelIndex(int score) const {
    if (!mentor_) return 0;
    const auto& c = mentor_->config();
    return score >= (c.score_yes + c.score_partly) / 2.0 ? 2 : score >= (c.score_partly + c.score_no) / 2.0 ? 1 : 0;
}

QString LocalAi::levelName(int score) const {
    if (!mentor_) return {};
    const int i = levelIndex(score);
    return q(mentor_->levelText(i == 2 ? ai::Level::Yes : i == 1 ? ai::Level::Partly : ai::Level::No));
}
