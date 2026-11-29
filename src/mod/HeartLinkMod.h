#pragma once

#include <memory>

#include "ll/api/mod/NativeMod.h"

#include "domain/LinkService.h"
#include "entry/CommandEntry.h"
#include "entry/EventEntry.h"
#include "infra/Log.h"

namespace heartlink {

class HeartLinkMod {
public:
    static HeartLinkMod& getInstance();

    HeartLinkMod();

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    bool load();
    bool enable();
    bool disable();

private:
    ll::mod::NativeMod&                  mSelf;
    std::unique_ptr<infra::Log>          mLog;
    std::unique_ptr<domain::LinkService> mService;
    std::unique_ptr<entry::CommandEntry> mCommands;
    std::unique_ptr<entry::EventEntry>   mEvents;
};

} // namespace heartlink
