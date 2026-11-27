# Just Enough Resources for Bedrock

[日本語](README.ja.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md)

![Just Enough Resources for Bedrock](docs/images/screenshot.png)

Shows where resources come from: mob drops, dungeon chest loot, villager trades, plant drops, enchantments and ore distribution. A [LeviLamina](https://github.com/LiteLDev/LeviLamina) client mod for Minecraft: Bedrock Edition, ported from the Java Edition mod [Just Enough Resources](https://github.com/way2muchnoise/JustEnoughResources) by way2muchnoise, as an add-on for [Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock).

> This is an unofficial port, not affiliated with way2muchnoise, the Just Enough Resources project, Mojang or Microsoft. Please do not report problems with this port to the original project.

## Requirements

| | Version |
|---|---|
| Minecraft: Bedrock Edition | 1.26.60 (Windows) |
| LeviLamina | 26.60.x |
| [Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock) | 0.1.0 or later |

Client mod.

## Installation

**lip**

```
lip install github.com/ch1-k-mc/JustEnoughResources-Bedrock
```

Run it in the game directory of your LeviLamina client. Install Just Enough Items for Bedrock too.

**Manual**: download `JustEnoughResources-client-windows-x64.zip` from [Releases](../../releases) and extract the `JustEnoughResources` folder into `mods/`.

## Usage

Open your inventory and use Just Enough Items as usual: `R` on an item shows where it comes from, `U` shows what uses it.

| Category | Example |
|---|---|
| Dungeon Chests | `R` on a saddle |
| Mob Drops | `R` on rotten flesh |
| Villager Trades | `U` on wheat, or on a job site block |
| Plant Drops | `R` on a potato |
| Enchantments | `U` on a diamond sword |
| World Gen | `R` on diamond ore |

Hover a dropped item to see its count and chance. In World Gen, hover the graph to see the chance at each height. Hold `Shift` to stop the enchantment list from turning pages.

## Features

- Dungeon chest loot from the game's loot tables, with counts and chances
- Mob drops with conditions, the mob model, light level, experience and spawn egg
- Villager trades for every profession and the wandering trader, by level
- Plant drops, enchantments for each item and the ore height distribution
- `config/jeresources.json`: `hiddenTabs` hides categories
- English, Japanese and Chinese (Simplified / Traditional)

## Known limitations

- Loot tables and trades are read from the vanilla game data on your PC. Custom loot on servers and add-ons is not shown.
- Plant drops and the ore distribution use the original mod's values for Java Edition. They may differ from Bedrock Edition.
- Mob spawn biomes are not shown (the original shows "Any" for vanilla mobs too).
- Plants are drawn as item icons instead of growing crop blocks.
- Some mobs, such as the ender dragon, may look cut off.
- In a villager trade level with some trades that need a second item, the cycling items may not line up.
- Only `hiddenTabs` in the settings has an effect.

## Building

Requires [xmake](https://xmake.io) and Visual Studio 2022 or later with clang-cl.

```
xmake f -y -p windows -a x64 -m release
xmake
```

The mod is written to `bin/JustEnoughResources`.

## License

The original mod's **"Don't Be a Jerk" non-commercial license**. You may not make money from this mod or its code. See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
