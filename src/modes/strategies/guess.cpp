#include "guess.h"

namespace p36::modes::strategies {

namespace {

// Минимальный разбор UTF-8: достаточно для кириллицы и латиницы.
std::vector<char32_t> decode(const std::string& s) {
    std::vector<char32_t> out;
    for (size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        char32_t cp = 0;
        size_t len = 1;
        if (c < 0x80) cp = c;
        else if ((c >> 5) == 0x6) { cp = c & 0x1F; len = 2; }
        else if ((c >> 4) == 0xE) { cp = c & 0x0F; len = 3; }
        else if ((c >> 3) == 0x1E) { cp = c & 0x07; len = 4; }
        else { ++i; continue; }
        if (i + len > s.size()) break;
        for (size_t k = 1; k < len; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        out.push_back(cp);
        i += len;
    }
    return out;
}

void encode(char32_t cp, std::string& out) {
    if (cp < 0x80) out += static_cast<char>(cp);
    else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

char32_t lower(char32_t c) {
    if (c >= U'A' && c <= U'Z') return c + 32;
    if (c >= 0x410 && c <= 0x42F) return c + 0x20; // А-Я
    if (c == 0x401 || c == 0x451) return 0x435;     // Ё, ё → е
    return c;
}

bool isWordChar(char32_t c) {
    return (c >= U'a' && c <= U'z') || (c >= U'0' && c <= U'9') || (c >= 0x430 && c <= 0x44F);
}

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(' ');
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(' ') - b + 1);
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        if (ch == sep) {
            out.push_back(cur);
            cur.clear();
        } else cur += ch;
    }
    out.push_back(cur);
    return out;
}

} // namespace

const char* guessResultName(GuessResult r) {
    switch (r) {
    case GuessResult::NotQuite: return "not_quite";
    case GuessResult::Close: return "close";
    case GuessResult::Right: return "right";
    }
    return "";
}

std::string normalizeText(const std::string& utf8) {
    std::string out;
    bool space = true;
    for (char32_t c : decode(utf8)) {
        c = lower(c);
        if (isWordChar(c)) {
            encode(c, out);
            space = false;
        } else if (!space) {
            out += ' ';
            space = true;
        }
    }
    return trim(out);
}

KeywordGroup parseGroup(const std::string& spec, char separator) {
    KeywordGroup kg;
    for (const auto& syn : split(spec, separator)) {
        auto n = normalizeText(syn);
        if (!n.empty()) kg.synonyms.push_back(n);
    }
    return kg;
}

double matchedShare(const std::string& text, const std::vector<KeywordGroup>& groups) {
    if (groups.empty()) return 0.0;
    const std::string hay = " " + normalizeText(text);
    int matched = 0;
    for (const auto& g : groups)
        for (const auto& syn : g.synonyms)
            if (hay.find(" " + syn) != std::string::npos) {
                ++matched;
                break;
            }
    return static_cast<double>(matched) / static_cast<double>(groups.size());
}

GuessResult compareGuess(const std::string& text, const std::vector<KeywordGroup>& groups, double closeMinShare,
                         double rightMinShare) {
    const double share = matchedShare(text, groups);
    if (share >= rightMinShare) return GuessResult::Right;
    if (share >= closeMinShare) return GuessResult::Close;
    return GuessResult::NotQuite;
}

} // namespace p36::modes::strategies
