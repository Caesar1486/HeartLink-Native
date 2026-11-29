#include "core/RelationRules.h"

#include <cstdio>

namespace {
int failed = 0;
void check(bool ok, const char* name) {
    std::printf("%s %s\n", ok ? "[ok]  " : "[fail]", name);
    if (!ok) ++failed;
}
} // namespace

int main() {
    using namespace heartlink::core;

    RelationConfig raw;
    raw.maxPartners     = 9;
    raw.proximityRadius = 100;
    raw.intimacyPerMinute = 0;
    raw.dailyCount      = 0;
    raw.titles          = {{300, "好友"}, {100, "熟人"}, {999999, ""}};
    auto cfg = normalize(raw);
    check(cfg.config.maxPartners == 5, "maxPartners clamp");
    check(cfg.config.proximityRadius == 32, "radius clamp");
    check(cfg.config.intimacyPerMinute == 1, "perMinute clamp low");
    check(cfg.config.dailyCount == 1, "dailyCount clamp low");
    check(cfg.config.titles.size() == 2, "empty title dropped");
    check(cfg.config.titles[0].label == "熟人", "titles sorted asc");

    check(levelFor(0) == 0, "level 0");
    check(levelFor(99) == 0, "level <100");
    check(levelFor(100) == 1, "level 100");
    check(levelFor(1050) == 10, "level 1050");

    auto titles = cfg.config.titles;
    check(titleFor(titles, 50).empty(), "title below min");
    check(titleFor(titles, 100) == "熟人", "title at 100");
    check(titleFor(titles, 400) == "好友", "title at 400");

    check(distSq2D(0, 0, 3, 4) == 25, "distSq2D 3-4-5");
    check(typeAllowed({"恋人", "挚友"}, "恋人"), "type allowed");
    check(!typeAllowed({"恋人"}, "陌生人"), "type denied");

    check(linkKey("b", "a") == "a|b", "linkKey sorts");
    check(linkKey("a", "b") == "a|b", "linkKey stable");

    std::printf("%d failure(s)\n", failed);
    return failed == 0 ? 0 : 1;
}
