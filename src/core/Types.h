#pragma once

#include <string>

namespace heartlink::core {

struct ItemSpec {
    std::string type;
    int         count{1};
};

} // namespace heartlink::core
