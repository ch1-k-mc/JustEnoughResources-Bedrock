# Notice

**Just Enough Resources for Bedrock** is an **unofficial port** of the Java Edition mod Just Enough Resources to Minecraft: Bedrock Edition on LeviLamina. It is not affiliated with or endorsed by way2muchnoise, the Just Enough Resources project, Mojang or Microsoft. "Minecraft" is a trademark of Mojang Synergies AB.

## License

The whole project is distributed under the original mod's **"Don't Be a Jerk" non-commercial license** ([LICENSE](LICENSE)). In short: you may use, modify and redistribute it, but you may not claim it as your own work or make money from it. When redistributing, keep `LICENSE` and this notice.

## Original work

### Just Enough Resources (JER)

- Author: way2muchnoise, and contributors
- Copyright (c) 2016 way2muchnoise
- Source: [way2muchnoise/JustEnoughResources](https://github.com/way2muchnoise/JustEnoughResources), branch `master` (Minecraft 26.3), commit `28890c0dc5dd9fff62eacc3de587147affdc61fb`
- License: "Don't Be a Jerk" non-commercial license
- Changes: rewritten from Java to C++. The JEI plugin was replaced with the C API of Just Enough Items for Bedrock. Loot tables, mobs and villager trades are read from the Bedrock game data instead of the Java registries; this includes a reader for the game's binary trade table format. Plant drops and the ore distribution keep the original's values. Plants are drawn as item icons, and mobs do not follow the mouse.

### Included assets

The GUI textures in `assets/textures/gui` and the language files in `assets/lang` (`en_us`, `ja_jp`, `zh_cn`, `zh_tw`) come from the original project.

### Just Enough Items for Bedrock C API

`include/jei/JeiApi.h` is the C API header of [Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock) and stays under the MIT License.

## Not included

This project contains no Minecraft game files. Loot tables, mob models, item names and trades are read from the game at run time. The mod icon (`docs/images/icon.png`) was made for this port.
