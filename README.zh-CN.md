# Just Enough Resources for Bedrock

[English](README.md) | [日本語](README.ja.md) | [繁體中文](README.zh-TW.md)

![Just Enough Resources for Bedrock](docs/images/screenshot.png)

显示资源的来源（生物掉落、地牢箱子战利品、村民交易、植物掉落、附魔和矿石分布）的 Minecraft 基岩版 [LeviLamina](https://github.com/LiteLDev/LeviLamina) 客户端模组。它是 way2muchnoise 的 Java 版模组 [Just Enough Resources](https://github.com/way2muchnoise/JustEnoughResources) 的移植，也是 [Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock) 的附加组件。

> 这是非官方移植，与 way2muchnoise、Just Enough Resources 项目、Mojang 和 Microsoft 无关。请不要向原项目报告本移植的问题。

## 运行环境

| | 版本 |
|---|---|
| Minecraft 基岩版 | 1.26.60（Windows） |
| LeviLamina | 26.60.x |
| [Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock) | 0.1.0 及以上 |

客户端模组。

## 安装

**lip**

```
lip install github.com/ch1-k-mc/JustEnoughResources-Bedrock
```

在 LeviLamina 客户端的游戏目录中运行。同时需要安装 Just Enough Items for Bedrock。

**手动**：从 [Releases](../../releases) 下载 `JustEnoughResources-client-windows-x64.zip`，将 `JustEnoughResources` 文件夹解压到 `mods/`。

## 使用方法

打开物品栏，像平常一样使用 Just Enough Items：在物品上按 `R` 查看来源，按 `U` 查看用途。

| 分类 | 示例 |
|---|---|
| 地牢箱子 | 在鞍上按 `R` |
| 生物掉落 | 在腐肉上按 `R` |
| 村民交易 | 在小麦或工作站点方块上按 `U` |
| 植物掉落 | 在马铃薯上按 `R` |
| 附魔 | 在钻石剑上按 `U` |
| 世界生成 | 在钻石矿石上按 `R` |

将鼠标悬停在掉落物上可查看数量和概率。在世界生成中，悬停在图表上可查看各高度的概率。按住 `Shift` 时附魔列表不会翻页。

## 功能

- 从游戏的战利品表读取地牢箱子的战利品（数量和概率）
- 生物掉落及条件、生物模型、光照等级、经验和刷怪蛋
- 所有职业和流浪商人的交易（按等级）
- 植物掉落、每个物品的附魔、矿石的高度分布
- `config/jeresources.json` 的 `hiddenTabs` 可以隐藏分类
- 英语、日语、中文（简体／繁体）

## 已知限制

- 战利品表和交易从电脑上的原版游戏数据读取。不会显示服务器和附加包的自定义内容。
- 植物掉落和矿石分布使用原模组的 Java 版数值，可能与基岩版不同。
- 不显示生物的生成群系（原模组对原版生物也显示"任意"）。
- 植物以物品图标显示，而不是生长中的作物方块。
- 末影龙等部分生物可能显示不完整。
- 在村民交易的同一等级中，如果混有需要第二件物品和不需要的交易，循环显示的物品可能对不上。
- 设置中只有 `hiddenTabs` 有效。

## 构建

需要 [xmake](https://xmake.io) 和安装了 clang-cl 的 Visual Studio 2022 或更高版本。

```
xmake f -y -p windows -a x64 -m release
xmake
```

模组输出到 `bin/JustEnoughResources`。

## 许可证

原模组的 **"Don't Be a Jerk" 非商业许可证**。不得利用本模组或其代码获利。请参阅 [LICENSE](LICENSE) 和 [NOTICE.md](NOTICE.md)。
