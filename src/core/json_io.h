// Единый JSON-сериализатор конструкции (допущение A-06) и разбор записей баз.
#pragma once

#include <optional>
#include <string>

#include "log.h"
#include "model.h"
#include <nlohmann/json.hpp>

namespace p36::core {

using json = nlohmann::json;

json constructionToJson(const Construction& c);
// nullopt, если узел не соответствует схеме (в т. ч. блок < 2 элементов).
std::optional<Construction> constructionFromJson(const json& j);

std::optional<Stratagem> stratagemFromJson(const json& j, Log& log);
std::optional<Situation> situationFromJson(const json& j, Log& log);
std::optional<Strategy> strategyFromJson(const json& j, Log& log);
std::optional<Icon> iconFromJson(const json& j, Log& log);

// Безопасный разбор текста: nullopt и запись в лог при ошибке синтаксиса.
std::optional<json> parseJson(const std::string& text, const std::string& source, Log& log);

} // namespace p36::core
