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
    auto normalized = mConfigFile.load();
    mConfig         = normalized.config;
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

    refreshTag(player, &link);
    refreshTag(*target, &link);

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

    refreshTag(player, nullptr);
    refreshTag(*target, nullptr);
    return {true, "已解除与 " + target->getRealName() + " 的关系"};
}

Outcome LinkService::claimDaily(::Player& player) {
    if (!mConfig.enabled) return {false, "关系系统已关闭"};

    auto links = mStore.forPlayer(player.getXuid());
    if (links.empty()) return {false, "还没有关系，先 /gx bind 一位"};

    long long const now = nowSeconds();
    int             claimed = 0;
    for (auto& link : links) {
        if (now - link.lastDaily < mConfig.dailyCooldownSeconds) continue;
        auto outcome = mGiver.give(player, {{mConfig.dailyItem, mConfig.dailyCount}});
        if (!outcome.ok) return {false, outcome.message};
        link.lastDaily = now;
        mStore.upsert(link);
        ++claimed;
    }
    if (claimed == 0) {
        long long wait = mConfig.dailyCooldownSeconds - (now - links.front().lastDaily);
        return {false, "今日奖励已领过，还需等待 " + std::to_string(wait / 60 + 1) + " 分钟"};
    }
    mStore.save();
    return {true, "领取了 " + std::to_string(claimed) + " 份关系奖励（" + mConfig.dailyItem + " ×" +
                      std::to_string(mConfig.dailyCount) + "）"};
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

void LinkService::tick() {
    if (!mConfig.enabled) return;
    if (++mTicks < 1200) return; // 一分钟一次
    mTicks = 0;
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
        changed = true;
    }

    // 写盘节流：内存为准，每 5 分钟落一次盘；绑定/解绑/领奖/离服仍即时落盘，最坏只丢 5 分钟亲密度。
    if (changed && ++mFlushTicks >= 5) {
        mFlushTicks = 0;
        mStore.save();
    }

    for (auto* p : online) {
        auto links = mStore.forPlayer(p->getXuid());
        core::Link* best = nullptr;
        for (auto& link : links) {
            if (best == nullptr || link.intimacy > best->intimacy) best = &link;
        }
        refreshTag(*p, best);
    }
}

} // namespace heartlink::domain
