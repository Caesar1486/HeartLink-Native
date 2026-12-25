#include "domain/LinkService.h"

#include "mc/world/actor/player/Player.h"
#include "mc/world/level/Level.h"

#include <chrono>
#include <vector>

#include "ll/api/service/Bedrock.h"

namespace heartlink::domain {

namespace {

::Player* findPlayerByXuid(::Level& level, std::string const& xuid) {
    for (auto* actor : level.getRuntimeActorList()) {
        if (actor == nullptr || !actor->isPlayer()) continue;
        auto* p = static_cast<::Player*>(actor);
        if (p->getXuid() == xuid) return p;
    }
    return nullptr;
}

long long nowSeconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}

} // namespace

LinkService::LinkService(std::filesystem::path root, infra::Log* log)
: mRoot(std::move(root)),
  mLog(log),
  mConfigFile(mRoot / "config.json", log),
  mStore(mRoot / "data" / "links.json", log) {}

void LinkService::reload() {
    auto normalized   = mConfigFile.load();
    mConfig           = normalized.config;
    mNextAccumulate   = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    mStore.load();
    if (mLog) {
        mLog->info("关系系统：上限 " + std::to_string(mConfig.maxPartners) + " 条/人，附近 " +
                   std::to_string(mConfig.proximityRadius) + " 格内每分钟 +" +
                   std::to_string(mConfig.intimacyPerMinute) + " 亲密度");
    }
}

Outcome LinkService::bind(::Player& player, std::string const& targetName, std::string const& type) {
    if (!mConfig.enabled) return {false, "关系系统已关闭"};
    if (!core::typeAllowed(mConfig.allowedTypes, type)) {
        return {false, "不支持的关系类型：" + type};
    }

    auto level = ll::service::getLevel();
    if (!level) return {false, "服务器世界未加载"};

    auto* target = level->getPlayer(targetName);
    if (!target) return {false, "找不到在线玩家：" + targetName};
    if (target->getXuid() == player.getXuid()) return {false, "不能和自己绑定"};

    if (mStore.find(player.getXuid(), target->getXuid())) return {false, "你们已经有一条关系了"};
    if (mStore.countFor(player.getXuid()) >= static_cast<std::size_t>(mConfig.maxPartners)) {
        return {false, "你的关系数已满（" + std::to_string(mConfig.maxPartners) + " 条），先解除一条"};
    }
    if (mStore.countFor(target->getXuid()) >= static_cast<std::size_t>(mConfig.maxPartners)) {
        return {false, target->getRealName() + " 的关系数已满"};
    }

    core::Link link;
    link.a    = player.getXuid() < target->getXuid() ? player.getXuid() : target->getXuid();
    link.b    = player.getXuid() < target->getXuid() ? target->getXuid() : player.getXuid();
    link.type = type;
    link.since = nowSeconds();
    mStore.upsert(link);
    mStore.save();

    refreshBest(player);
    refreshBest(*target);

    player.sendMessage("[关系] 与 " + target->getRealName() + " 绑定了「" + type + "」");
    target->sendMessage("[关系] " + player.getRealName() + " 与你绑定了「" + type + "」");
    return {true, "已绑定「" + type + "」：对方 " + target->getRealName()};
}

Outcome LinkService::unbind(::Player& player, std::string const& targetName) {
    auto level = ll::service::getLevel();
    if (!level) return {false, "服务器世界未加载"};
    auto* target = level->getPlayer(targetName);
    if (!target) return {false, "找不到在线玩家：" + targetName};

    if (!mStore.erase(player.getXuid(), target->getXuid())) return {false, "你们之间没有关系"};
    mStore.save();

    refreshBest(player);
    refreshBest(*target);
    return {true, "已解除与 " + target->getRealName() + " 的关系"};
}

Outcome LinkService::claimDaily(::Player& player) {
    if (!mConfig.enabled) return {false, "关系系统已关闭"};

    auto links = mStore.forPlayer(player.getXuid());
    if (links.empty()) return {false, "还没有关系，先 /gx bind 一位"};

    long long const now = nowSeconds();

    std::vector<core::Link> claimable;
    long long               waitSeconds = -1;
    for (auto const& link : links) {
        long long const elapsed = now - link.lastDaily;
        if (elapsed >= mConfig.dailyCooldownSeconds) {
            claimable.push_back(link);
        } else if (waitSeconds < 0 || mConfig.dailyCooldownSeconds - elapsed < waitSeconds) {
            waitSeconds = mConfig.dailyCooldownSeconds - elapsed;
        }
    }
    if (claimable.empty()) {
        return {false, "今日奖励已领过，还需等待 " + std::to_string(waitSeconds / 60 + 1) + " 分钟"};
    }

    // 一次性把 N 份奖励打包成 N 组物品再发：先校验容量与物品 id，失败时一份都不发，不会出现“给了半份还没记账”。
    std::vector<core::ItemSpec> parcels;
    parcels.reserve(claimable.size());
    for (std::size_t i = 0; i < claimable.size(); ++i) {
        parcels.push_back({mConfig.dailyItem, mConfig.dailyCount});
    }
    auto outcome = mGiver.give(player, parcels);
    if (!outcome.ok) return {false, outcome.message};

    for (auto& link : claimable) {
        link.lastDaily = now;
        mStore.upsert(link);
    }
    mStore.save();
    return {true, "领取了 " + std::to_string(claimable.size()) + " 份关系奖励（" + mConfig.dailyItem + " × " +
                      std::to_string(mConfig.dailyCount * static_cast<int>(claimable.size())) + "）"};
}

std::string LinkService::describe(::Player& player) {
    auto links = mStore.forPlayer(player.getXuid());
    if (links.empty()) return "当前没有任何关系。用 /gx bind <玩家> <类型> 建立第一条。";

    auto level = ll::service::getLevel();
    std::string out = "关系列表（" + std::to_string(links.size()) + "/" + std::to_string(mConfig.maxPartners) +
                      "）：\n";
    for (auto const& link : links) {
        std::string const otherXuid = link.a == player.getXuid() ? link.b : link.a;
        std::string otherName       = otherXuid;
        if (level) {
            if (auto* other = findPlayerByXuid(*level, otherXuid)) otherName = other->getRealName();
        }
        out += "- 「" + link.type + "」" + otherName + " · 亲密度 " + std::to_string(link.intimacy) + " · Lv" +
               std::to_string(core::levelFor(link.intimacy)) + " · " +
               core::titleFor(mConfig.titles, link.intimacy) + "\n";
    }
    if (!out.empty() && out.back() == '\n') out.pop_back();
    return out;
}

void LinkService::refreshTag(::Player& player, core::Link const* link) {
    std::string base = player.getRealName();
    if (link == nullptr) {
        player.setNameTag(base);
        return;
    }
    auto title = core::titleFor(mConfig.titles, link->intimacy);
    if (title.empty()) {
        player.setNameTag(base);
        return;
    }
    player.setNameTag("[" + title + " Lv" + std::to_string(core::levelFor(link->intimacy)) + "] " + base);
}

void LinkService::onJoin(::Player& player) {
    auto links = mStore.forPlayer(player.getXuid());
    if (links.empty()) return;
    core::Link* best = nullptr;
    for (auto& link : links) {
        if (best == nullptr || link.intimacy > best->intimacy) best = &link;
    }
    refreshTag(player, best);
}

void LinkService::onLeave(::Player& player) {
    (void)player;
    mFlushTicks = 0;
    mStore.save(); // 离服是最稳妥的落盘点：避免玩家刚攒的亲密度因重启丢失
}

void LinkService::refreshBest(::Player& player) {
    auto        links = mStore.forPlayer(player.getXuid());
    core::Link* best  = nullptr;
    for (auto& link : links) {
        if (best == nullptr || link.intimacy > best->intimacy) best = &link;
    }
    refreshTag(player, best);
}

void LinkService::tick() {
    // 按墙钟结算：ServerLevelTickEvent 每个维度各来一次，数 tick 会让一分钟缩成二十秒。
    auto const now = std::chrono::steady_clock::now();
    if (now < mNextAccumulate) return;
    mNextAccumulate = now + std::chrono::seconds(60);
    if (!mConfig.enabled) return;
    auto level = ll::service::getLevel();
    if (!level) return;
    accumulate(*level);
}

void LinkService::accumulate(::Level& level) {
    std::unordered_map<std::string, ::Player*> byXuid;
    for (auto* actor : level.getRuntimeActorList()) {
        if (actor == nullptr || !actor->isPlayer()) continue;
        auto* p = static_cast<::Player*>(actor);
        byXuid[p->getXuid()] = p;
    }

    long long const radiusSq = static_cast<long long>(mConfig.proximityRadius) * mConfig.proximityRadius;
    bool            changed  = false;
    std::vector<std::string> touched; // 只刷新真的涨了亲密度的玩家，别把全服名牌重算一遍

    // 一条关系只算一次：遍历全部关系（O(L)），两个端点都在线才比较距离，避免双向重复计数。
    for (auto const& entry : mStore.all()) {
        core::Link link = entry.second;
        auto      aIt   = byXuid.find(link.a);
        auto      bIt   = byXuid.find(link.b);
        if (aIt == byXuid.end() || bIt == byXuid.end()) continue;

        auto const& pa = aIt->second->getPosition();
        auto const& pb = bIt->second->getPosition();
        if (core::distSq2D(pa.x, pa.z, pb.x, pb.z) > radiusSq) continue;

        link.intimacy += mConfig.intimacyPerMinute;
        mStore.upsert(link);
        touched.push_back(link.a);
        touched.push_back(link.b);
        changed = true;
    }

    // 写盘节流：内存为准，每 5 分钟落一次盘；绑定/解绑/领奖/离服仍即时落盘，最坏只丢 5 分钟亲密度。
    if (changed && ++mFlushTicks >= 5) {
        mFlushTicks = 0;
        mStore.save();
    }

    for (auto const& xuid : touched) {
        auto it = byXuid.find(xuid);
        if (it == byXuid.end()) continue;

        auto        links = mStore.forPlayer(xuid);
        core::Link* best  = nullptr;
        for (auto& link : links) {
            if (best == nullptr || link.intimacy > best->intimacy) best = &link;
        }
        refreshTag(*it->second, best);
    }
}

} // namespace heartlink::domain
