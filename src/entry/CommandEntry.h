#pragma once

#include "domain/LinkService.h"
#include "infra/Log.h"

namespace heartlink::entry {

class CommandEntry {
public:
    CommandEntry(domain::LinkService& service, infra::Log& log) : mService(service), mLog(log) {}

    bool registerAll();

private:
    domain::LinkService& mService;
    infra::Log&          mLog;
    bool                 mRegistered{false};
};

} // namespace heartlink::entry
