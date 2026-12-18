#include "progress.h"

#include <nlohmann/json.hpp>

namespace p36::core {

using json = nlohmann::json;

const char* verdictName(Verdict v) {
    switch (v) {
    case Verdict::Correct: return "correct";
    case Verdict::PartiallyCorrect: return "partial";
    case Verdict::Incorrect: return "incorrect";
    }
    return "";
}

const char* foundInName(FoundIn f) {
    switch (f) {
    case FoundIn::Mode31: return "3.1";
    case FoundIn::Mode32: return "3.2";
    case FoundIn::Mode4: return "4";
    case FoundIn::Mode5: return "5";
    }
    return "";
}

std::string progressToJson(const Progress& p) {
    json j;
    j["schema_version"] = p.schema_version;
    j["profile_id"] = p.profile_id;
    j["studied"] = p.studied;
    j["opened_strategies"] = p.opened_strategies;
    json m2 = json::object();
    for (const auto& [k, v] : p.mode2_last) m2[k] = verdictName(v);
    j["mode2_last"] = m2;
    j["practices_completed"] = p.practices_completed;
    return j.dump(2);
}

Progress progressFromJson(const std::string& text) {
    Progress p;
    json j;
    try {
        j = json::parse(text);
    } catch (...) {
        return p;
    }
    if (!j.is_object()) return p;
    const int version = j.value("schema_version", 0);
    if (version < 1 || version > Progress::kSchemaVersion) return p; // миграции появятся с версией 2
    p.schema_version = Progress::kSchemaVersion;
    if (j.contains("profile_id") && j["profile_id"].is_string()) p.profile_id = j["profile_id"];
    if (j.contains("studied") && j["studied"].is_array())
        for (const auto& v : j["studied"])
            if (v.is_number_integer()) p.studied.insert(v.get<int>());
    if (j.contains("opened_strategies") && j["opened_strategies"].is_object())
        for (auto it = j["opened_strategies"].begin(); it != j["opened_strategies"].end(); ++it)
            p.opened_strategies[it.key()] = it.value().is_string() ? it.value().get<std::string>() : "";
    if (j.contains("mode2_last") && j["mode2_last"].is_object())
        for (auto it = j["mode2_last"].begin(); it != j["mode2_last"].end(); ++it) {
            const std::string v = it.value().is_string() ? it.value().get<std::string>() : "";
            if (v == "correct") p.mode2_last[it.key()] = Verdict::Correct;
            else if (v == "partial") p.mode2_last[it.key()] = Verdict::PartiallyCorrect;
            else if (v == "incorrect") p.mode2_last[it.key()] = Verdict::Incorrect;
        }
    if (j.contains("practices_completed") && j["practices_completed"].is_array())
        for (const auto& v : j["practices_completed"])
            if (v.is_string()) p.practices_completed.insert(v.get<std::string>());
    return p;
}

bool ProgressService::setStudied(StratagemId id, bool studied) {
    if (studied) return progress_.studied.insert(id).second;
    return progress_.studied.erase(id) > 0;
}

bool ProgressService::onStrategyFound(const StrategyId& id, FoundIn where) {
    return progress_.opened_strategies.emplace(id, foundInName(where)).second;
}

bool ProgressService::setMode2Result(const SituationId& id, Verdict v) {
    auto it = progress_.mode2_last.find(id);
    if (it != progress_.mode2_last.end() && it->second == v) return false;
    progress_.mode2_last[id] = v;
    return true;
}

bool ProgressService::onPracticeCompleted(const SituationId& id) {
    return progress_.practices_completed.insert(id).second;
}

Availability ProgressService::availability() const {
    Availability a;
    a.stratagems = progress_.studied;
    for (const auto& [id, where] : progress_.opened_strategies) a.strategies.insert(id);
    return a;
}

bool ProgressService::isUnlocked(Section s) const {
    const auto studied = static_cast<int>(progress_.studied.size());
    switch (s) {
    case Section::Study: return true;
    case Section::Recognition: return studied >= config_.unlock.recognition_min_studied;
    case Section::Strategies: return studied >= config_.unlock.strategies_min_studied;
    case Section::Practice:
        return static_cast<int>(progress_.opened_strategies.size()) >= config_.unlock.practice_min_opened_strategies;
    case Section::Game:
        return static_cast<int>(progress_.practices_completed.size()) >= config_.unlock.game_min_completed_practices;
    }
    return false;
}

ProgressService::Mode2Stats ProgressService::mode2Stats() const {
    Mode2Stats s;
    for (const auto& [id, v] : progress_.mode2_last) {
        if (v == Verdict::Correct) ++s.correct;
        else if (v == Verdict::PartiallyCorrect) ++s.partial;
        else ++s.incorrect;
    }
    return s;
}

} // namespace p36::core
