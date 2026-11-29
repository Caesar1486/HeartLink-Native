#include "entry/EventEntry.h"

#include "ll/api/event/EventBus.h"
#include "ll/api/event/player/PlayerDisconnectEvent.h"
#include "ll/api/event/player/PlayerJoinEvent.h"
#include "ll/api/event/world/ServerLevelTickEvent.h"

namespace heartlink::entry {

bool EventEntry::subscribe() {
    if (mJoin) return true;

    mJoin = ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerJoinEvent>(
        [this](ll::event::PlayerJoinEvent& event) noexcept {
            auto& player = event.self();
            if (player.isSimulatedPlayer()) return;
            mService.onJoin(player);
        }
    );
    if (!mJoin) {
        mLog.error("PlayerJoinEvent 订阅失败");
        return false;
    }

    mLeave = ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerDisconnectEvent>(
        [this](ll::event::PlayerDisconnectEvent& event) noexcept { mService.onLeave(event.self()); }
    );
    if (!mLeave) mLog.warn("PlayerDisconnectEvent 订阅失败");

    mTick = ll::event::EventBus::getInstance().emplaceListener<ll::event::ServerLevelTickEvent>(
        [this](ll::event::ServerLevelTickEvent&) noexcept { mService.tick(); }
    );
    if (!mTick) {
        mLog.error("ServerLevelTickEvent 订阅失败");
        return false;
    }

    mLog.info("进服/离服/世界 tick 事件已订阅");
    return true;
}

void EventEntry::unsubscribe() {
    auto& bus = ll::event::EventBus::getInstance();
    if (mJoin) {
        (void)bus.removeListener(mJoin);
        mJoin.reset();
    }
    if (mLeave) {
        (void)bus.removeListener(mLeave);
        mLeave.reset();
    }
    if (mTick) {
        (void)bus.removeListener(mTick);
        mTick.reset();
    }
}

} // namespace heartlink::entry
