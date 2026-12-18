// Localizer — строки интерфейса и баз по ключам (D-02).
// Цепочка: выбранный язык → ru_ru → сам ключ (+ запись в лог).
//
// Соглашение о множественном числе (альфа, docs/alpha-tech.md):
//   ключ.one / ключ.few / ключ.many (+ ключ.other как запасной).
//   Подстановка числа — "{n}". Пример: "ui.count.stratagems.few": "{n} стратагемы".
#pragma once

#include <map>
#include <string>

#include "log.h"

namespace p36::core {

class Localizer {
public:
    // Загружает словарь языка (плоский JSON "ключ → строка").
    bool loadLanguage(const std::string& code, const std::string& jsonText, Log& log);
    void setLanguage(const std::string& code) { current_ = code; }
    const std::string& language() const { return current_; }
    void setFallbackLanguage(const std::string& code) { fallback_ = code; }

    bool has(const std::string& key) const;
    std::string tr(const std::string& key) const;
    // Множественное число по правилам текущего языка + подстановка {n}.
    std::string trn(const std::string& baseKey, long n) const;
    bool isTodo(const std::string& key) const;

    // Категория множественного числа для русского языка: "one" | "few" | "many".
    static const char* pluralCategoryRu(long n);

    const Log* missingLog() const { return &missing_; }

private:
    const std::string* find(const std::string& key) const;
    std::map<std::string, std::map<std::string, std::string>> dicts_;
    std::string current_ = "ru_ru";
    std::string fallback_ = "ru_ru";
    mutable Log missing_;
};

// Замена всех "{name}" на value.
std::string substitute(std::string text, const std::string& name, const std::string& value);

} // namespace p36::core
