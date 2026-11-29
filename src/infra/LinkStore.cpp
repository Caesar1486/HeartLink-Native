#include "infra/LinkStore.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace heartlink::infra {

namespace {
using nlohmann::json;
constexpr std::size_t kMaxFileBytes = 8U * 1024U * 1024U;
} // namespace

void LinkStore::load() {
    mLinks.clear();
    std::ifstream file(mFile, std::ios::binary);
    if (!file) return;

    std::error_code ec;
    auto const      size = std::filesystem::file_size(mFile, ec);
    if (!ec && size > kMaxFileBytes) {
        if (mLog) mLog->error("关系台账过大，按空表启动：" + mFile.string());
        return;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    json doc = json::parse(buffer.str(), nullptr, false);
    if (doc.is_discarded() || !doc.is_array()) {
        if (mLog) mLog->error("关系台账损坏，按空表启动：" + mFile.string());
        return;
    }

    for (auto const& entry : doc) {
        if (!entry.is_object()) continue;
        core::Link link;
        auto getStr = [&](char const* key) {
            auto it = entry.find(key);
            return it != entry.end() && it->is_string() ? it->get<std::string>() : std::string{};
        };
        auto getInt = [&](char const* key) -> long long {
            auto it = entry.find(key);
            return it != entry.end() && it->is_number_integer() ? it->get<long long>() : 0;
        };
        link.a        = getStr("a");
        link.b        = getStr("b");
        link.type     = getStr("type");
        link.intimacy = static_cast<int>(getInt("intimacy"));
        link.since    = getInt("since");
        link.lastDaily = getInt("lastDaily");
        if (link.a.empty() || link.b.empty()) continue;
        mLinks[core::linkKey(link.a, link.b)] = link;
    }

    if (mLog) mLog->info("关系台账已加载：" + std::to_string(mLinks.size()) + " 条");
}

void LinkStore::save() {
    json doc = json::array();
    for (auto const& [key, link] : mLinks) {
        (void)key;
        doc.push_back({
            {"a", link.a},
            {"b", link.b},
            {"type", link.type},
            {"intimacy", link.intimacy},
            {"since", link.since},
            {"lastDaily", link.lastDaily}
        });
    }

    std::error_code dirEc;
    std::filesystem::create_directories(mFile.parent_path(), dirEc);
    auto tmp = mFile.parent_path() / (mFile.filename().string() + ".tmp");
    auto bak = mFile.parent_path() / (mFile.filename().string() + ".bak");
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) {
            if (mLog) mLog->error("写台账失败：" + tmp.string());
            return;
        }
        out << doc.dump(2) << '\n';
    }
    std::error_code ec;
    if (std::filesystem::exists(mFile, ec)) {
        std::filesystem::copy_file(mFile, bak, std::filesystem::copy_options::overwrite_existing, ec);
    }
    std::filesystem::rename(tmp, mFile, ec);
    if (ec && mLog) mLog->error("台账替换失败：" + ec.message());
}

core::Link* LinkStore::find(std::string const& xuid, std::string const& other) {
    auto it = mLinks.find(core::linkKey(xuid, other));
    return it == mLinks.end() ? nullptr : &it->second;
}

std::vector<core::Link> LinkStore::forPlayer(std::string const& xuid) const {
    std::vector<core::Link> out;
    for (auto const& [key, link] : mLinks) {
        (void)key;
        if (link.a == xuid || link.b == xuid) out.push_back(link);
    }
    return out;
}

std::size_t LinkStore::countFor(std::string const& xuid) const { return forPlayer(xuid).size(); }

bool LinkStore::upsert(core::Link const& link) {
    mLinks[core::linkKey(link.a, link.b)] = link;
    return true;
}

bool LinkStore::erase(std::string const& xuid, std::string const& other) {
    return mLinks.erase(core::linkKey(xuid, other)) > 0;
}

} // namespace heartlink::infra
