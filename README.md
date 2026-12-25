# HeartLink

BDS + LeviLamina 原生 C++ 关系系统。玩家之间绑定关系，在附近一起待着就慢慢攒亲密度，按阈值给称号，每天能领一份小奖励，称号挂在头顶。

## 装

1. 服务端先装好 LeviLamina 26.60.x（BDS 1.26.60）
2. 解压 `HeartLink-server-windows-x64.zip`，把 `HeartLink/` 整个放进 `mods/`
3. 起服。第一次会在 `mods/HeartLink/config.json` 写一份默认配置

```
mods/
└── HeartLink/
    ├── HeartLink.dll
    ├── manifest.json
    ├── config.json          ← 第一次启动才有
    └── data/
        └── links.json       ← 关系台账
```

日志里出现 `HeartLink 已启用` 和一行 `关系系统：上限 3 条/人，附近 12 格内每分钟 +5 亲密度` 就是加载上了。

## 命令

`/gx` 开头的命令都是玩家执行。

| 命令 | 干什么 |
| --- | --- |
| `/gx` | 自己的关系列表：对象、类型、亲密度、等级、称号 |
| `/gx menu` | 帮助加关系列表 |
| `/gx bind <玩家> <类型>` | 和在线玩家建立关系 |
| `/gx unbind <玩家>` | 解除和某人的关系 |
| `/gx list` | 同 `/gx` |
| `/gx daily` | 领今天的关系奖励 |

- 关系类型默认 `恋人` / `挚友` / `师徒` / `兄弟` / `闺蜜`，写在 `allowedTypes` 里
- 不能和自己绑定，同一对人只能有一条关系，双方都要在线（绑定时按名字找在线玩家）
- 每人最多 `maxPartners` 条，默认 3，两边都占名额
- 绑上以后双方各收到一条 `[关系]` 提示

## 配置

`mods/HeartLink/config.json`，改完重启生效。

| 键 | 默认 | 说明 |
| --- | --- | --- |
| `enabled` | `true` | 总开关。关掉后绑定、领奖都不行 |
| `maxPartners` | `3` | 每人最多几条关系，钳到 1..5 |
| `proximityRadius` | `12` | 多少格内算「附近」，钳到 4..32。只算水平距离（x/z），不管高度 |
| `intimacyPerMinute` | `5` | 在附近每分钟涨多少，钳到 1..60 |
| `dailyCooldownSeconds` | `86400` | 每日奖励冷却，钳到 3600..604800 |
| `dailyItem` | `minecraft:apple` | 每日奖励发什么，必须带命名空间 |
| `dailyCount` | `2` | 每份发几个，钳到 1..64 |
| `allowedTypes` | 五种内置关系 | 允许的关系类型，空的回退内置列表 |
| `titles` | 见下表 | 亲密度到称号的阈值表，数组，每项 `{ "threshold": 100, "label": "熟人" }` |

默认称号表：

| 亲密度 | 称号 |
| --- | --- |
| 0 | 初识 |
| 100 | 熟人 |
| 300 | 好友 |
| 600 | 知己 |
| 1000 | 共生 |

数值越界的钳到边界，类型不对的回退默认；`titles` 按阈值重新排序，标签为空的条目直接丢掉。`config.json` 不是合法 JSON 就整份回退默认。

## 亲密度怎么涨

- 每分钟结算一遍（1200 tick），只算双方都在线、且水平距离在 `proximityRadius` 以内的关系
- 一次 +`intimacyPerMinute`
- 一条关系每轮只算一次，不会因为两个方向各遍历一遍就翻倍
- 等级是 `亲密度 / 100` 向下取整，Lv0 起
- 亲密度在内存里攒，每 5 分钟落一次盘；绑定、解绑、领奖、玩家离服时立即落盘
- 头顶名牌显示亲密度最高的那条关系的称号：`[好友 Lv3] 玩家名`；没有关系或称号为空时恢复原名

## 每日奖励

- `/gx daily` 一次领走所有到冷却的关系奖励，每条关系单独记冷却
- 份数按到期的关系条数算：`dailyCount × 条数`
- 先检查背包空间和物品 id，有一份给不出去就一份都不发
- 一条都没到期会告诉你还要等多少分钟

## 数据

`mods/HeartLink/data/links.json`。记录以两个 XUID 排序后拼成键，A 绑 B 和 B 绑 A 落到同一条，亲密度、称号、冷却共用。写入先写 `.tmp` 再替换，留一份 `.bak`。文件损坏或过大时按空表启动，日志里会写。

## 自己编

要 Windows、xmake、clang-cl，LeviLamina 26.60.x 当依赖自动拉：

```
xmake f -y -p windows -a x64 -m release --toolchain=clang-cl
xmake -y
```

产物在 `bin/`，modpacker 打成 `HeartLink/` 目录。

core 层不依赖 LeviLamina，Linux 上就能跑：

```
g++ -std=c++20 -Wall -Wextra -I src tests/core_tests.cpp src/core/*.cpp -o t && ./t
```

18 个断言，覆盖配置钳制、距离判断、称号阈值、关系类型校验和台账键。

## 许可

MIT