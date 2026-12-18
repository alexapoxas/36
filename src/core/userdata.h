// Локальные данные пользователя 4.1 и 4.3 (contracts.md, 9). Хранятся отдельно от data/:
// пользовательские конструкции никогда не попадают в общую базу стратегий.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "model.h"

namespace p36::core {

struct UserConstruction { // 4.3
    UserConstructionId id;
    std::string name, description; // текст пользователя, не ключи
    std::string icon_id;           // из списка иконок для личных конструкций
    Construction construction;
    std::optional<StrategyId> derived_from;
    std::string created_at, updated_at; // ISO 8601, UTC
};

struct AnalyticsRecord { // 4.1: каждая отправка режимов 4 и 5 (A-18)
    std::string id;
    int mode = 0; // 4 или 5
    SituationId situation;
    std::string submitted_at;
    std::optional<Construction> construction;
    std::string analysis, plan; // режим 5 (текст пользователя)
    std::string verdict;        // режим 4 по эталону: "correct" | "incorrect"; пусто — проверки нет
};

struct UserData {
    static constexpr int kSchemaVersion = 1;
    std::vector<UserConstruction> constructions;
    std::vector<AnalyticsRecord> analytics;
};

std::string constructionsToJson(const std::vector<UserConstruction>& list);
std::vector<UserConstruction> constructionsFromJson(const std::string& text);
std::string analyticsToJson(const std::vector<AnalyticsRecord>& list);
std::vector<AnalyticsRecord> analyticsFromJson(const std::string& text);

} // namespace p36::core
