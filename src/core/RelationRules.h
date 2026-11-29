#pragma once

#include <string>
#include <vector>

namespace heartlink::core {

// 一条关系：两个 XUID 双向绑定，type 是关系类型（恋人/挚友/师徒…）。
struct Link {
    std::string a;          // 较小的 XUID，作为键的一半
    std::string b;
    std::string type;
    int         intimacy{0};
    long long   since{};    // Unix 秒
    long long   lastDaily{}; // 上次领每日奖励的 Unix 秒
};

struct TitleRule {
    int         threshold{0};
    std::string label;
};

struct RelationConfig {
    bool                    enabled{true};
    int                     maxPartners{3};      // 每人最多几条关系（1..5）
    int                     proximityRadius{12}; // 附近累计亲密度的半径（4..32）
    int                     intimacyPerMinute{5};// 每分钟累计多少（1..60）
    long long               dailyCooldownSeconds{86400};
    std::string             dailyItem{"minecraft:apple"};
    int                     dailyCount{2};
    std::vector<std::string> allowedTypes;       // 允许的关系类型
    std::vector<TitleRule>   titles;             // 亲密度 → 称号，按阈值升序
};

struct NormalizedConfig {
    RelationConfig           config;
    std::vector<std::string> warnings;
};

[[nodiscard]] NormalizedConfig normalize(RelationConfig const& raw);

// 亲密度 → 等级，100 点一级。
[[nodiscard]] int levelFor(int intimacy);

// 亲密度 → 当前称号；低于最低阈值时返回空串。
[[nodiscard]] std::string titleFor(std::vector<TitleRule> const& titles, int intimacy);

// 距离平方（2D，平面距离足够判断“附近”）。
[[nodiscard]] long long distSq2D(double ax, double az, double bx, double bz);

[[nodiscard]] bool typeAllowed(std::vector<std::string> const& allowed, std::string const& type);

// 键：两个 XUID 排序后拼接，保证 a→b 与 b→a 落到同一条记录。
[[nodiscard]] std::string linkKey(std::string const& x, std::string const& y);

} // namespace heartlink::core
