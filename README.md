# HeartLink

BDS + LeviLamina 原生 C++ 关系系统。绑定关系、附近累计亲密度、按阈值给称号、每日奖励、头顶称号显示，全部服务端完成。

## 构建

```bash
xmake f -y -p windows -a x64 -m release --toolchain=clang-cl
xmake -y
```

## 命令

- `/gx`：关系总览
- `/gx bind <玩家> <类型>`：建立关系（类型默认支持 恋人/挚友/师徒/兄弟/闺蜜）
- `/gx unbind <玩家>`：解除关系
- `/gx list`：查看全部关系与亲密度/称号
- `/gx daily`：领取今日奖励

## 配置

`mods/HeartLink/config.json`：`maxPartners`、`proximityRadius`、`intimacyPerMinute`、`dailyCooldownSeconds`、`dailyItem`、`dailyCount`、`allowedTypes`、`titles`。

## 数据

`mods/HeartLink/data/links.json`，按两个 XUID 排序拼键，双向共享同一条记录；写入走 tmp + bak 两步替换。

## 许可

MIT
