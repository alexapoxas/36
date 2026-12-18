#include "json_io.h"

namespace p36::core {

namespace {

std::optional<std::string> str(const json& j, const char* key) {
    auto it = j.find(key);
    if (it == j.end() || !it->is_string()) return std::nullopt;
    return it->get<std::string>();
}

std::string strOr(const json& j, const char* key) { return str(j, key).value_or(std::string{}); }

std::vector<int> intList(const json& j, const char* key) {
    std::vector<int> out;
    auto it = j.find(key);
    if (it == j.end() || !it->is_array()) return out;
    for (const auto& v : *it)
        if (v.is_number_integer()) out.push_back(v.get<int>());
    return out;
}

std::vector<std::string> strList(const json& j, const char* key) {
    std::vector<std::string> out;
    auto it = j.find(key);
    if (it == j.end() || !it->is_array()) return out;
    for (const auto& v : *it)
        if (v.is_string()) out.push_back(v.get<std::string>());
    return out;
}

bool boolOr(const json& j, const char* key, bool def) {
    auto it = j.find(key);
    return (it != j.end() && it->is_boolean()) ? it->get<bool>() : def;
}

std::optional<Construction> solution(const json& j) {
    if (!j.is_object()) return std::nullopt;
    auto it = j.find("reference_solution");
    if (it == j.end()) return std::nullopt;
    return constructionFromJson(*it);
}

} // namespace

json constructionToJson(const Construction& c) {
    json j;
    j["type"] = nodeTypeName(c.type);
    switch (c.type) {
    case NodeType::Stratagem: j["id"] = c.stratagem_id; break;
    case NodeType::Strategy: j["id"] = c.strategy_id; break;
    default: {
        json items = json::array();
        for (const auto& n : c.items) items.push_back(constructionToJson(n));
        j["items"] = items;
    }
    }
    return j;
}

std::optional<Construction> constructionFromJson(const json& j) {
    if (!j.is_object()) return std::nullopt;
    auto typeName = str(j, "type");
    if (!typeName) return std::nullopt;
    auto type = nodeTypeFromName(*typeName);
    if (!type) return std::nullopt;
    switch (*type) {
    case NodeType::Stratagem: {
        auto it = j.find("id");
        if (it == j.end() || !it->is_number_integer()) return std::nullopt;
        return Node::stratagem(it->get<int>());
    }
    case NodeType::Strategy: {
        auto id = str(j, "id");
        if (!id) return std::nullopt;
        return Node::strategy(*id);
    }
    default: {
        auto it = j.find("items");
        if (it == j.end() || !it->is_array() || it->size() < 2) return std::nullopt;
        std::vector<Node> items;
        for (const auto& child : *it) {
            auto n = constructionFromJson(child);
            if (!n) return std::nullopt;
            items.push_back(*n);
        }
        return Node::block(*type, std::move(items));
    }
    }
}

std::optional<Stratagem> stratagemFromJson(const json& j, Log& log) {
    if (!j.is_object() || !j.contains("id") || !j["id"].is_number_integer()) {
        log.warn("stratagem: запись без id пропущена");
        return std::nullopt;
    }
    Stratagem s;
    s.id = j["id"].get<int>();
    s.hanzi = strOr(j, "hanzi");
    s.pinyin = strOr(j, "pinyin");
    s.name_key = strOr(j, "name_key");
    s.essence_key = strOr(j, "essence_key");
    s.mechanism_key = strOr(j, "mechanism_key");
    if (auto it = j.find("differences"); it != j.end() && it->is_array())
        for (const auto& d : *it)
            if (d.is_object() && d.contains("stratagem_id") && d["stratagem_id"].is_number_integer())
                s.differences.push_back({d["stratagem_id"].get<int>(), strOr(d, "text_key")});
    s.example_situation_ids = strList(j, "example_situation_ids");
    s.image_id = strOr(j, "image_id");
    s.verified = boolOr(j, "verified", false);
    if (s.name_key.empty()) {
        log.warn("stratagem " + std::to_string(s.id) + ": нет name_key, запись пропущена");
        return std::nullopt;
    }
    return s;
}

std::optional<Situation> situationFromJson(const json& j, Log& log) {
    auto id = j.is_object() ? str(j, "id") : std::nullopt;
    if (!id) {
        log.warn("situation: запись без id пропущена");
        return std::nullopt;
    }
    Situation s;
    s.id = *id;
    s.title_key = strOr(j, "title_key");
    s.text_key = strOr(j, "text_key");
    for (const auto& m : strList(j, "modes")) {
        if (m == "2") s.modes.insert(SituationMode::Recognition);
        else if (m == "3.2") s.modes.insert(SituationMode::Task32);
        else if (m == "4") s.modes.insert(SituationMode::Practice);
        else if (m == "5") s.modes.insert(SituationMode::Analyst);
        else log.warn("situation " + s.id + ": неизвестный режим " + m);
    }
    if (auto it = j.find("briefing"); it != j.end() && it->is_object()) {
        Briefing b;
        b.role_key = str(*it, "role_key");
        b.participants_key = str(*it, "participants_key");
        b.objects_key = str(*it, "objects_key");
        b.resources_key = str(*it, "resources_key");
        b.circumstances_key = str(*it, "circumstances_key");
        b.constraints_key = str(*it, "constraints_key");
        s.briefing = b;
    }
    s.goal_key = str(j, "goal_key");
    s.prepared_analysis_key = str(j, "prepared_analysis_key");
    if (auto it = j.find("recognition"); it != j.end() && it->is_object()) {
        RecognitionData r;
        if ((*it).contains("primary") && (*it)["primary"].is_number_integer()) {
            r.primary = (*it)["primary"].get<int>();
            r.additional = intList(*it, "additional");
            r.explanation_key = strOr(*it, "explanation_key");
            if (auto c = it->find("confusable"); c != it->end() && c->is_array())
                for (const auto& x : *c)
                    if (x.is_object() && x.contains("stratagem_id") && x["stratagem_id"].is_number_integer())
                        r.confusable.push_back({x["stratagem_id"].get<int>(), strOr(x, "explanation_key")});
            s.recognition = r;
        } else {
            log.warn("situation " + s.id + ": recognition без primary");
        }
    }
    if (auto it = j.find("task_3_2"); it != j.end()) {
        auto c = solution(*it);
        if (c && !strOr(*it, "task_key").empty()) {
            s.task_3_2 = ReferenceTask{strOr(*it, "task_key"), *c, strOr(*it, "correct_explanation_key"),
                                       strOr(*it, "incorrect_breakdown_key")};
        } else {
            log.warn("situation " + s.id + ": task_3_2 не по схеме");
        }
    }
    if (auto it = j.find("practice_4"); it != j.end()) {
        if (auto c = solution(*it)) s.practice_4 = PracticeReference{*c, strOr(*it, "reference_explanation_key")};
        else log.warn("situation " + s.id + ": practice_4 не по схеме");
    }
    s.icon_id = strOr(j, "icon_id");
    s.illustrates_stratagem_ids = intList(j, "illustrates_stratagem_ids");
    s.illustrates_strategy_ids = strList(j, "illustrates_strategy_ids");
    s.verified = boolOr(j, "verified", false);

    // Режим без нужных данных — режим не используется (запись остаётся).
    if (s.modes.count(SituationMode::Recognition) && !s.recognition) {
        log.warn("situation " + s.id + ": режим 2 без recognition — режим отключён");
        s.modes.erase(SituationMode::Recognition);
    }
    if (s.modes.count(SituationMode::Task32) && !s.task_3_2) {
        log.warn("situation " + s.id + ": режим 3.2 без task_3_2 — режим отключён");
        s.modes.erase(SituationMode::Task32);
    }
    return s;
}

std::optional<Strategy> strategyFromJson(const json& j, Log& log) {
    auto id = j.is_object() ? str(j, "id") : std::nullopt;
    if (!id) {
        log.warn("strategy: запись без id пропущена");
        return std::nullopt;
    }
    Strategy s;
    s.id = *id;
    s.name_key = strOr(j, "name_key");
    auto c = j.contains("construction") ? constructionFromJson(j["construction"]) : std::nullopt;
    if (!c) {
        log.warn("strategy " + s.id + ": construction не по схеме, запись пропущена");
        return std::nullopt;
    }
    s.construction = *c;
    s.essence_key = strOr(j, "essence_key");
    s.opportunity_key = strOr(j, "opportunity_key");
    s.interaction_key = strOr(j, "interaction_key");
    s.difference_from_sum_key = strOr(j, "difference_from_sum_key");
    s.works_when_key = strOr(j, "works_when_key");
    s.fails_when_key = strOr(j, "fails_when_key");
    s.summary_key = strOr(j, "summary_key");
    if (auto it = j.find("examples"); it != j.end() && it->is_array())
        for (const auto& e : *it)
            if (e.is_object())
                s.examples.push_back({strOr(e, "text_key"), strOr(e, "breakdown_key"), str(e, "situation_id")});
    s.keyword_group_keys = strList(j, "keyword_group_keys");
    s.icon_id = strOr(j, "icon_id");
    s.verified = boolOr(j, "verified", false);
    return s;
}

std::optional<Icon> iconFromJson(const json& j, Log& log) {
    auto id = j.is_object() ? str(j, "id") : std::nullopt;
    auto file = j.is_object() ? str(j, "file") : std::nullopt;
    if (!id || !file) {
        log.warn("icons: запись без id или file пропущена");
        return std::nullopt;
    }
    Icon i;
    i.id = *id;
    i.file = *file;
    for (const auto& u : strList(j, "usage")) i.usage.insert(u);
    i.name_key = strOr(j, "name_key");
    i.placeholder = boolOr(j, "placeholder", true);
    return i;
}

std::optional<json> parseJson(const std::string& text, const std::string& source, Log& log) {
    try {
        return json::parse(text);
    } catch (const std::exception& e) {
        log.warn(source + ": ошибка JSON: " + e.what());
        return std::nullopt;
    }
}

} // namespace p36::core
