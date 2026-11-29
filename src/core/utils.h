#pragma once

#include <vector>

#include "core/Types.h"

namespace heartlink::core {

[[nodiscard]] inline int requiredStacks(std::vector<ItemSpec> const& items) {
    int stacks = 0;
    for (auto const& item : items) {
        int count = item.count < 1 ? 1 : item.count;
        stacks += (count + 63) / 64;
    }
    return stacks;
}

} // namespace heartlink::core
