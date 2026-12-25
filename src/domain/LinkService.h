#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/RelationRules.h"
#include "infra/ConfigFile.h"
#include "infra/ItemGiver.h"
#include "infra/LinkStore.h"
#include "infra/Log.h"

class Player;
class Level;

namespace heartlink::domain {

struct Outcome {
    bool        ok{false};
    std::string message;
};

// 关系系统：绑定/解除、附近累计亲密度、称号、每日奖励、头顶称号。
class LinkService {
public:
    LinkService(std::filesystem::path root, infra::Log* log);

    void reload();

    Outcome bind(::Player& player, std::string const& targetName, std::string const& type);
    Outcome unbind(::Player& player, std::string const& targetName);
    Outcome claimDaily(::Player& player);
    [[nodiscard]] std::string describe(::Player& player);

    void onJoin(::Player& player);
    void onLeave(::Player& player);
    void tick();

    [[nodiscard]] core::RelationConfig const& config() const { return mConfig; }

private:
    void refreshTag(::Player& player, core::Link const* link);
    void refreshBest(::Player& player);
    void accumulate(::Level& level);

    std::filesystem::path mRoot;
    infra::Log*           mLog;
    infra::ConfigFile     mConfigFile;
    infra::LinkStore      mStore;
    infra::ItemGiver      mGiver;
    core::RelationConfig  mConfig;
    std::chrono::steady_clock::time_point mNextAccumulate{};
    int                   mFlushTicks{0};
};

} // namespace heartlink::domain
