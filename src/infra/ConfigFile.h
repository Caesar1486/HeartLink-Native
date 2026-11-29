#pragma once

#include <filesystem>

#include "core/RelationRules.h"
#include "infra/Log.h"

namespace heartlink::infra {

class ConfigFile {
public:
    ConfigFile(std::filesystem::path path, Log* log) : mPath(std::move(path)), mLog(log) {}

    [[nodiscard]] core::NormalizedConfig load();
    void                            save(core::NormalizedConfig const& config);

private:
    std::filesystem::path mPath;
    Log*                  mLog;
};

} // namespace heartlink::infra
