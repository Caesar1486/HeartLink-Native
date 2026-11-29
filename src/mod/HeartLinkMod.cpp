#include "mod/HeartLinkMod.h"

#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/service/Bedrock.h"

namespace heartlink {

HeartLinkMod& HeartLinkMod::getInstance() {
    static HeartLinkMod instance;
    return instance;
}

HeartLinkMod::HeartLinkMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool HeartLinkMod::load() {
    mLog = std::make_unique<infra::Log>(getSelf().getLogger());

    mService  = std::make_unique<domain::LinkService>(getSelf().getConfigDir().parent_path(), mLog.get());
    mCommands = std::make_unique<entry::CommandEntry>(*mService, *mLog);
    mEvents   = std::make_unique<entry::EventEntry>(*mService, *mLog);

    mService->reload();
    return true;
}

bool HeartLinkMod::enable() {
    if (!ll::service::getLevel()) {
        mLog->error("未检测到服务器世界，拒绝启用 HeartLink");
        return false;
    }
    if (!mCommands->registerAll()) {
        mLog->error("命令注册失败，模组停止启用");
        return false;
    }
    if (!mEvents->subscribe()) {
        mLog->error("事件订阅失败，模组停止启用");
        return false;
    }
    mLog->info("HeartLink 已启用");
    return true;
}

bool HeartLinkMod::disable() {
    if (mEvents) mEvents->unsubscribe();
    mLog->info("HeartLink 已停用");
    return true;
}

} // namespace heartlink

LL_REGISTER_MOD(heartlink::HeartLinkMod, heartlink::HeartLinkMod::getInstance());
