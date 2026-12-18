// Режим 3 — сравнение названия и предположения игрока об открытой стратегии (альфа, упрощённая модель; 1.0.1).
//
// Ключевые слова задаются в базе (W-C4): поле стратегии keyword_group_keys — список ключей lang,
// строка по ключу — группа синонимов-основ через разделитель (config.strategy_guess_matching.synonym_separator).
// Группа найдена, если слово игрока начинается с одной из основ (без учёта регистра, ё = е).
// Доля найденных групп сравнивается с порогами конфига.
#pragma once

#include <string>
#include <vector>

namespace p36::modes::strategies {

enum class GuessResult { NotQuite, Close, Right };
const char* guessResultName(GuessResult r); // "not_quite" | "close" | "right"

struct KeywordGroup { std::vector<std::string> synonyms; };
KeywordGroup parseGroup(const std::string& spec, char separator);

// Нижний регистр (латиница и кириллица), «ё» → «е», всё, кроме букв и цифр, — пробел.
std::string normalizeText(const std::string& utf8);

double matchedShare(const std::string& text, const std::vector<KeywordGroup>& groups);
GuessResult compareGuess(const std::string& text, const std::vector<KeywordGroup>& groups, double closeMinShare,
                         double rightMinShare);

} // namespace p36::modes::strategies
