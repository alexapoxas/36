// Простой журнал ошибок данных: ошибки не роняют приложение (contracts.md, 3.1).
#pragma once

#include <string>
#include <vector>

namespace p36::core {

class Log {
public:
    void warn(std::string message) { entries_.push_back(std::move(message)); }
    const std::vector<std::string>& entries() const { return entries_; }
    void clear() { entries_.clear(); }

private:
    std::vector<std::string> entries_;
};

} // namespace p36::core
