#include "infra/ItemGiver.h"

#include "core/utils.h"

#include "mc/world/actor/player/Player.h"
#include "mc/world/actor/player/Inventory.h"
#include "mc/world/item/ItemStack.h"

namespace heartlink::infra {

GiveResult ItemGiver::give(::Player& player, std::vector<core::ItemSpec> const& items) {
    Inventory& inventory = player.getInventory();

    int freeSlots = 0;
    int const size = inventory.getContainerSize();
    for (int slot = 0; slot < size; ++slot) {
        if (inventory.getItem(slot).isNull()) ++freeSlots;
    }

    int const needed = core::requiredStacks(items);
    if (freeSlots < needed) {
        return {false,
                "背包空间不足：需要 " + std::to_string(needed) + " 格，当前空位 " + std::to_string(freeSlots) +
                    " 格。请清理背包后重试（领取资格会保留）",
                0};
    }

    GiveResult result;
    for (auto const& spec : items) {
        ItemStack stack;
        stack.reinit(spec.type, spec.count, 0);
        if (stack.isNull()) {
            result.message = "配置里有服务端不认识的物品：" + spec.type;
            return result;
        }
        if (!inventory.add(stack)) {
            result.message = "发放 " + spec.type + " 时背包写入失败，请重试";
            return result;
        }
        ++result.given;
    }
    result.ok = true;
    return result;
}

} // namespace heartlink::infra
