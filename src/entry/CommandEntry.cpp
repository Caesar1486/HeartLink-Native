#include "entry/CommandEntry.h"

#include "ll/api/command/CommandHandle.h"
#include "ll/api/command/CommandRegistrar.h"

#include "mc/server/commands/CommandOrigin.h"
#include "mc/server/commands/CommandOutput.h"
#include "mc/server/commands/CommandPermissionLevel.h"
#include "mc/world/actor/player/Player.h"

namespace heartlink::entry {

struct EmptyParams {};

struct BindParams {
    std::string name;
    std::string type;
};

struct TargetParams {
    std::string name;
};

namespace {

::Player* originPlayer(CommandOrigin const& origin) {
    ::Actor* entity = origin.getEntity();
    if (entity == nullptr || !entity->isPlayer()) return nullptr;
    return static_cast<::Player*>(entity);
}

} // namespace

bool CommandEntry::registerAll() {
    if (mRegistered) return true;

    auto& command = ll::command::CommandRegistrar::getInstance(false).getOrCreateCommand(
        "gx",
        "关系系统：绑定、列表、每日奖励",
        CommandPermissionLevel::Any
    );

    command.overload<EmptyParams>().execute(
        [this](CommandOrigin const& origin, CommandOutput& output, EmptyParams const&) {
            auto* player = originPlayer(origin);
            if (player == nullptr) {
                output.error("该命令只能由玩家执行");
                return;
            }
            output.success("{}", mService.describe(*player));
        }
    );

    command.overload<EmptyParams>().text("menu").execute(
        [this](CommandOrigin const& origin, CommandOutput& output, EmptyParams const&) {
            auto* player = originPlayer(origin);
            if (player == nullptr) {
                output.error("该命令只能由玩家执行");
                return;
            }
            output.success(
                "关系系统\n- /gx bind <玩家> <类型>：建立关系\n- /gx unbind <玩家>：解除关系\n- /gx list：查看全部关系\n- "
                "/gx daily：领取今日奖励"
            );
            output.success("{}", mService.describe(*player));
        }
    );

    command.overload<BindParams>().text("bind").required("name").required("type").execute(
        [this](CommandOrigin const& origin, CommandOutput& output, BindParams const& params) {
            auto* player = originPlayer(origin);
            if (player == nullptr) {
                output.error("该命令只能由玩家执行");
                return;
            }
            auto outcome = mService.bind(*player, params.name, params.type);
            if (outcome.ok) output.success("{}", outcome.message);
            else output.error("{}", outcome.message);
        }
    );

    command.overload<TargetParams>().text("unbind").required("name").execute(
        [this](CommandOrigin const& origin, CommandOutput& output, TargetParams const& params) {
            auto* player = originPlayer(origin);
            if (player == nullptr) {
                output.error("该命令只能由玩家执行");
                return;
            }
            auto outcome = mService.unbind(*player, params.name);
            if (outcome.ok) output.success("{}", outcome.message);
            else output.error("{}", outcome.message);
        }
    );

    command.overload<EmptyParams>().text("list").execute(
        [this](CommandOrigin const& origin, CommandOutput& output, EmptyParams const&) {
            auto* player = originPlayer(origin);
            if (player == nullptr) {
                output.error("该命令只能由玩家执行");
                return;
            }
            output.success("{}", mService.describe(*player));
        }
    );

    command.overload<EmptyParams>().text("daily").execute(
        [this](CommandOrigin const& origin, CommandOutput& output, EmptyParams const&) {
            auto* player = originPlayer(origin);
            if (player == nullptr) {
                output.error("该命令只能由玩家执行");
                return;
            }
            auto outcome = mService.claimDaily(*player);
            if (outcome.ok) output.success("{}", outcome.message);
            else output.error("{}", outcome.message);
        }
    );

    mRegistered = true;
    mLog.info("命令 /gx 已注册");
    return true;
}

} // namespace heartlink::entry
