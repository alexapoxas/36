#include "lang.h"

#include "json_io.h"

namespace p36::core {

bool Localizer::loadLanguage(const std::string& code, const std::string& jsonText, Log& log) {
    auto j = parseJson(jsonText, "lang/" + code + ".json", log);
    if (!j || !j->is_object()) return false;
    auto& dict = dicts_[code];
    dict.clear();
    for (auto it = j->begin(); it != j->end(); ++it)
        if (it.value().is_string()) dict[it.key()] = it.value().get<std::string>();
    return true;
}

const std::string* Localizer::find(const std::string& key) const {
    for (const auto* code : {&current_, &fallback_}) {
        auto d = dicts_.find(*code);
        if (d == dicts_.end()) continue;
        auto it = d->second.find(key);
        if (it != d->second.end()) return &it->second;
    }
    return nullptr;
}

bool Localizer::has(const std::string& key) const { return find(key) != nullptr; }

std::string Localizer::tr(const std::string& key) const {
    if (const auto* s = find(key)) return *s;
    missing_.warn("lang: нет ключа " + key);
    return key;
}

const char* Localizer::pluralCategoryRu(long n) {
    if (n < 0) n = -n;
    const long m10 = n % 10, m100 = n % 100;
    if (m10 == 1 && m100 != 11) return "one";
    if (m10 >= 2 && m10 <= 4 && (m100 < 12 || m100 > 14)) return "few";
    return "many";
}

std::string Localizer::trn(const std::string& baseKey, long n) const {
    // Правила множественного числа других языков добавляются здесь при появлении языка.
    const std::string cat = pluralCategoryRu(n);
    std::string text;
    if (const auto* s = find(baseKey + "." + cat)) text = *s;
    else if (const auto* o = find(baseKey + ".other")) text = *o;
    else text = tr(baseKey);
    return substitute(text, "n", std::to_string(n));
}

bool Localizer::isTodo(const std::string& key) const {
    const auto* s = find(key);
    return !s || *s == "TODO";
}

std::string substitute(std::string text, const std::string& name, const std::string& value) {
    const std::string token = "{" + name + "}";
    for (size_t pos = text.find(token); pos != std::string::npos; pos = text.find(token, pos + value.size()))
        text.replace(pos, token.size(), value);
    return text;
}

} // namespace p36::core
