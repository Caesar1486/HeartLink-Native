#include "core/RelationRules.h"

#include <algorithm>
#include <cmath>

namespace heartlink::core {

NormalizedConfig normalize(RelationConfig const& raw) {
    NormalizedConfig out;
    RelationConfig&  c = out.config;

    c.enabled          = raw.enabled;
    c.maxPartners      = std::clamp(raw.maxPartners, 1, 5);
    c.proximityRadius  = std::clamp(raw.proximityRadius, 4, 32);
    c.intimacyPerMinute = std::clamp(raw.intimacyPerMinute, 1, 60);
    c.dailyCooldownSeconds = std::clamp<long long>(raw.dailyCooldownSeconds, 3600, 604800);
    c.dailyItem        = raw.dailyItem;
    c.dailyCount       = std::clamp(raw.dailyCount, 1, 64);

    if (c.maxPartners != raw.maxPartners) out.warnings.push_back("maxPartners 钳制到 1..5");
    if (c.proximityRadius != raw.proximityRadius) out.warnings.push_back("proximityRadius 钳制到 4..32");
    if (c.intimacyPerMinute != raw.intimacyPerMinute) out.warnings.push_back("intimacyPerMinute 钳制到 1..60");

    c.allowedTypes.clear();
    for (auto const& type : raw.allowedTypes) {
        if (type.empty()) continue;
        if (std::find(c.allowedTypes.begin(), c.allowedTypes.end(), type) == c.allowedTypes.end()) {
            c.allowedTypes.push_back(type);
        }
    }
    if (c.allowedTypes.empty()) {
        c.allowedTypes = {"恋人", "挚友", "师徒", "兄弟", "闺蜜"};
        out.warnings.push_back("allowedTypes 为空，回退内置关系类型");
    }

    c.titles.clear();
    for (auto const& rule : raw.titles) {
        if (rule.label.empty() || rule.threshold < 0) continue;
        c.titles.push_back(rule);
    }
    std::stable_sort(c.titles.begin(), c.titles.end(), [](TitleRule const& l, TitleRule const& r) {
        return l.threshold < r.threshold;
    });
    if (c.titles.empty()) {
        c.titles = {{0, "初识"}, {100, "熟人"}, {300, "好友"}, {600, "知己"}, {1000, "共生"}};
        out.warnings.push_back("titles 为空，回退内置称号表");
    }
    if (c.dailyItem.find(':') == std::string::npos) {
        c.dailyItem = "minecraft:apple";
        out.warnings.push_back("dailyItem 缺少命名空间，回退 minecraft:apple");
    }

    return out;
}

int levelFor(int intimacy) {
    if (intimacy <= 0) return 0;
    return intimacy / 100;
}

std::string titleFor(std::vector<TitleRule> const& titles, int intimacy) {
    std::string current;
    for (auto const& rule : titles) {
        if (intimacy >= rule.threshold) current = rule.label;
        else break;
    }
    return current;
}

long long distSq2D(double ax, double az, double bx, double bz) {
    double dx = ax - bx;
    double dz = az - bz;
    return static_cast<long long>(dx * dx + dz * dz);
}

bool typeAllowed(std::vector<std::string> const& allowed, std::string const& type) {
    return std::find(allowed.begin(), allowed.end(), type) != allowed.end();
}

std::string linkKey(std::string const& x, std::string const& y) {
    return x < y ? x + "|" + y : y + "|" + x;
}

} // namespace heartlink::core
