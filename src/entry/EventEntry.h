#pragma once

#include <memory>

#include "ll/api/event/ListenerBase.h"

#include "domain/LinkService.h"
#include "infra/Log.h"

namespace heartlink::entry {

class EventEntry {
public:
    EventEntry(domain::LinkService& service, infra::Log& log) : mService(service), mLog(log) {}

    bool subscribe();
    void unsubscribe();

private:
    domain::LinkService& mService;
    infra::Log&          mLog;
    std::shared_ptr<ll::event::ListenerBase> mJoin;
    std::shared_ptr<ll::event::ListenerBase> mLeave;
    std::shared_ptr<ll::event::ListenerBase> mTick;
};

} // namespace heartlink::entry
