// Замена сетевого src/app/llmclient.cpp основного приложения: тот же класс, но запрос уходит не в интернет,
// а локальной модели на телефоне. Основное приложение при этом не меняется.
#include "llmclient.h"

#include <nlohmann/json.hpp>

#include "localai.h"

class QNetworkAccessManager {}; // в заголовке основного приложения есть указатель; сети здесь нет

LlmClient::LlmClient(QObject* parent) : QObject(parent), net_(nullptr) {}

void LlmClient::post(const QString&, const QString&, const QString&, const QString&, const QByteArray& body, int,
                     Done done) {
    using nlohmann::json;
    std::string message;
    const json request = json::parse(body.toStdString(), nullptr, false);
    if (request.is_object())
        for (const auto& m : request.value("messages", json::array()))
            if (m.value("role", std::string()) == "user") message = m.value("content", std::string());
    auto* local = LocalAi::instance();
    if (!local) return done(false, 0, {});
    local->checkMessage(message, [done](const QString& scored, const QString& error) {
        json reply;
        if (error.isEmpty())
            reply["choices"] = json::array({json{{"finish_reason", "stop"},
                                                 {"message", {{"role", "assistant"}, {"content", scored.toStdString()}}}}});
        else
            reply["error"] = json{{"message", error.toStdString()}};
        done(true, 200, QByteArray::fromStdString(reply.dump()));
    });
}
