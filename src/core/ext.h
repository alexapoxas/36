// Точки расширения (contracts.md, 10). В альфе только интерфейсы и «пустые» реализации:
// LLM, вход через Google, синхронизация и токены появятся в бете и позже.
#pragma once

#include <map>
#include <optional>
#include <string>
#include <variant>

namespace p36::core {

struct LlmRequest { std::string prompt_id; std::string payload_json; };
struct LlmResponse { std::string content; };
enum class LlmError { Unavailable, Timeout, BadFormat, InsufficientTokens };

class LlmProvider {
public:
    virtual ~LlmProvider() = default;
    virtual bool available() const = 0;
    virtual std::variant<LlmResponse, LlmError> complete(const LlmRequest&) = 0; // не из UI-потока
};

class NullLlmProvider final : public LlmProvider {
public:
    bool available() const override { return false; }
    std::variant<LlmResponse, LlmError> complete(const LlmRequest&) override { return LlmError::Unavailable; }
};

struct UserIdentity { std::string user_id; std::string provider; };

class AuthProvider {
public:
    virtual ~AuthProvider() = default;
    virtual std::optional<UserIdentity> current() const = 0;
};

class NullAuthProvider final : public AuthProvider {
public:
    std::optional<UserIdentity> current() const override { return std::nullopt; }
};

class SyncProvider {
public:
    virtual ~SyncProvider() = default;
    virtual void push(const std::string& profile_id) = 0;
    virtual void pull(const std::string& profile_id) = 0;
};

class NullSyncProvider final : public SyncProvider {
public:
    void push(const std::string&) override {}
    void pull(const std::string&) override {}
};

class TokenWallet {
public:
    virtual ~TokenWallet() = default;
    virtual long balance() const = 0;
    virtual int cost(const std::string& feature) const = 0;
    virtual bool canStart(const std::string& feature) const = 0;
    virtual void charge(const std::string& feature, bool allowNegative) = 0;
};

// Альфа: баланс 0, стоимости из config.token_costs (все 0), начисления нет.
class ConfigTokenWallet final : public TokenWallet {
public:
    explicit ConfigTokenWallet(std::map<std::string, int> costs) : costs_(std::move(costs)) {}
    long balance() const override { return balance_; }
    int cost(const std::string& feature) const override {
        auto it = costs_.find(feature);
        return it != costs_.end() ? it->second : costs_.at("default");
    }
    bool canStart(const std::string& feature) const override { return balance_ >= cost(feature); }
    void charge(const std::string& feature, bool allowNegative) override {
        const int c = cost(feature);
        if (allowNegative || balance_ >= c) balance_ -= c;
    }

private:
    std::map<std::string, int> costs_;
    long balance_ = 0;
};

} // namespace p36::core
