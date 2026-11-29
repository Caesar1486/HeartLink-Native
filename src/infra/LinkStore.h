#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/RelationRules.h"
#include "infra/Log.h"

namespace heartlink::infra {

// data/links.json：全部关系记录。写入走 tmp + bak 两步替换，进程被杀不会留半截文件。
class LinkStore {
public:
    explicit LinkStore(std::filesystem::path file, Log* log) : mFile(std::move(file)), mLog(log) {}

    void load();
    void save();

    [[nodiscard]] core::Link*       find(std::string const& xuid, std::string const& other);
    [[nodiscard]] std::vector<core::Link> forPlayer(std::string const& xuid) const;
    [[nodiscard]] std::size_t       countFor(std::string const& xuid) const;

    bool upsert(core::Link const& link);
    bool erase(std::string const& xuid, std::string const& other);

private:
    std::filesystem::path                  mFile;
    Log*                                   mLog;
    std::unordered_map<std::string, core::Link> mLinks;
};

} // namespace heartlink::infra
