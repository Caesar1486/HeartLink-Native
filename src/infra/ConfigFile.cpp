#include "infra/ConfigFile.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace heartlink::infra {

namespace {
using nlohmann::json;
constexpr std::size_t kMaxFileBytes = 1U * 1024U * 1024U;

bool readBool(json const& node, char const* key, bool fallback) {
    auto it = node.find(key);
    return it != node.end() && it->is_boolean() ? it->get<bool>() : fallback;
}
int readInt(json const& node, char const* key, int fallback) {
    auto it = node.find(key);
    return it != node.end() && it->is_number_integer() ? it->get<int>() : fallback;
}
} // namespace

core::NormalizedConfig ConfigFile::load() {
    core::RelationConfig raw;
    raw.dailyCooldownSeconds = 86400;

    std::ifstream file(mPath, std::ios::binary);
    if (!file) {
        auto fresh = core::normalize(raw);
        save(fresh);
        if (mLog) mLog->info("未找到 " + mPath.string() + "，已写出默认配置");
        return fresh;
    }

    std::error_code ec;
    auto const      size = std::filesystem::file_size(mPath, ec);
    if (!ec && size > kMaxFileBytes) {
        if (mLog) mLog->error("配置文件过大，回退默认：" + mPath.string());
        return core::normalize(raw);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    json doc = json::parse(buffer.str(), nullptr, false);
    if (doc.is_discarded() || !doc.is_object()) {
        if (mLog) mLog->error("配置文件不是合法 JSON，回退默认：" + mPath.string());
        return core::normalize(raw);
    }

    raw.enabled            = readBool(doc, "enabled", raw.enabled);
    raw.maxPartners        = readInt(doc, "maxPartners", raw.maxPartners);
    raw.proximityRadius    = readInt(doc, "proximityRadius", raw.proximityRadius);
    raw.intimacyPerMinute  = readInt(doc, "intimacyPerMinute", raw.intimacyPerMinute);
    raw.dailyCooldownSeconds = readInt(doc, "dailyCooldownSeconds", static_cast<int>(raw.dailyCooldownSeconds));
    raw.dailyCount         = readInt(doc, "dailyCount", raw.dailyCount);

    auto itemIt = doc.find("dailyItem");
    if (itemIt != doc.end() && itemIt->is_string()) raw.dailyItem = itemIt->get<std::string>();

    auto typesIt = doc.find("allowedTypes");
    if (typesIt != doc.end() && typesIt->is_array()) {
        raw.allowedTypes.clear();
        for (auto const& entry : *typesIt) {
            if (entry.is_string()) raw.allowedTypes.push_back(entry.get<std::string>());
        }
    }

    auto titlesIt = doc.find("titles");
    if (titlesIt != doc.end() && titlesIt->is_array()) {
        raw.titles.clear();
        for (auto const& entry : *titlesIt) {
            if (!entry.is_object()) continue;
            core::TitleRule rule;
            auto tIt = entry.find("threshold");
            auto lIt = entry.find("label");
            if (tIt != entry.end() && tIt->is_number_integer()) rule.threshold = tIt->get<int>();
            if (lIt != entry.end() && lIt->is_string()) rule.label = lIt->get<std::string>();
            raw.titles.push_back(rule);
        }
    }

    auto normalized = core::normalize(raw);
    if (mLog) {
        for (auto const& warning : normalized.warnings) mLog->warn(warning);
    }
    return normalized;
}

void ConfigFile::save(core::NormalizedConfig const& config) {
    json doc;
    auto const& c           = config.config;
    doc["enabled"]           = c.enabled;
    doc["maxPartners"]       = c.maxPartners;
    doc["proximityRadius"]   = c.proximityRadius;
    doc["intimacyPerMinute"] = c.intimacyPerMinute;
    doc["dailyCooldownSeconds"] = c.dailyCooldownSeconds;
    doc["dailyItem"]         = c.dailyItem;
    doc["dailyCount"]        = c.dailyCount;
    doc["allowedTypes"]      = c.allowedTypes;
    doc["titles"]            = json::array();
    for (auto const& rule : c.titles) {
        doc["titles"].push_back({{"threshold", rule.threshold}, {"label", rule.label}});
    }

    std::ofstream out(mPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        if (mLog) mLog->error("写配置失败：" + mPath.string());
        return;
    }
    out << doc.dump(4) << '\n';
}

} // namespace heartlink::infra
