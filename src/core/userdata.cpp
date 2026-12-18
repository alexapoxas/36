#include "userdata.h"

#include "json_io.h"

namespace p36::core {

namespace {

json wrap(const char* key, json items) {
    json j;
    j["schema_version"] = UserData::kSchemaVersion;
    j[key] = std::move(items);
    return j;
}

const json* unwrap(const json& j, const char* key) {
    if (!j.is_object()) return nullptr;
    const int v = j.value("schema_version", 0);
    if (v < 1 || v > UserData::kSchemaVersion) return nullptr;
    auto it = j.find(key);
    return (it != j.end() && it->is_array()) ? &*it : nullptr;
}

std::string s(const json& j, const char* key) {
    auto it = j.find(key);
    return (it != j.end() && it->is_string()) ? it->get<std::string>() : std::string{};
}

} // namespace

std::string constructionsToJson(const std::vector<UserConstruction>& list) {
    json items = json::array();
    for (const auto& c : list) {
        json j;
        j["id"] = c.id;
        j["name"] = c.name;
        j["description"] = c.description;
        j["icon_id"] = c.icon_id;
        j["construction"] = constructionToJson(c.construction);
        if (c.derived_from) j["derived_from"] = *c.derived_from;
        j["created_at"] = c.created_at;
        j["updated_at"] = c.updated_at;
        items.push_back(j);
    }
    return wrap("constructions", items).dump(2);
}

std::vector<UserConstruction> constructionsFromJson(const std::string& text) {
    std::vector<UserConstruction> out;
    Log log;
    auto j = parseJson(text, "user_constructions.json", log);
    if (!j) return out;
    const json* items = unwrap(*j, "constructions");
    if (!items) return out;
    for (const auto& e : *items) {
        if (!e.is_object() || !e.contains("construction")) continue;
        auto c = constructionFromJson(e["construction"]);
        if (!c) continue;
        UserConstruction u;
        u.id = s(e, "id");
        u.name = s(e, "name");
        u.description = s(e, "description");
        u.icon_id = s(e, "icon_id");
        u.construction = *c;
        if (auto d = s(e, "derived_from"); !d.empty()) u.derived_from = d;
        u.created_at = s(e, "created_at");
        u.updated_at = s(e, "updated_at");
        if (!u.id.empty()) out.push_back(std::move(u));
    }
    return out;
}

std::string analyticsToJson(const std::vector<AnalyticsRecord>& list) {
    json items = json::array();
    for (const auto& r : list) {
        json j;
        j["id"] = r.id;
        j["mode"] = r.mode;
        j["situation"] = r.situation;
        j["submitted_at"] = r.submitted_at;
        if (r.construction) j["construction"] = constructionToJson(*r.construction);
        if (!r.analysis.empty()) j["analysis"] = r.analysis;
        if (!r.plan.empty()) j["plan"] = r.plan;
        if (!r.verdict.empty()) j["verdict"] = r.verdict;
        items.push_back(j);
    }
    return wrap("records", items).dump(2);
}

std::vector<AnalyticsRecord> analyticsFromJson(const std::string& text) {
    std::vector<AnalyticsRecord> out;
    Log log;
    auto j = parseJson(text, "analytics.json", log);
    if (!j) return out;
    const json* items = unwrap(*j, "records");
    if (!items) return out;
    for (const auto& e : *items) {
        if (!e.is_object()) continue;
        AnalyticsRecord r;
        r.id = s(e, "id");
        r.mode = e.value("mode", 0);
        r.situation = s(e, "situation");
        r.submitted_at = s(e, "submitted_at");
        if (e.contains("construction")) r.construction = constructionFromJson(e["construction"]);
        r.analysis = s(e, "analysis");
        r.plan = s(e, "plan");
        r.verdict = s(e, "verdict");
        out.push_back(std::move(r));
    }
    return out;
}

} // namespace p36::core
