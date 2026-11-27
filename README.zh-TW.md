# Just Enough Resources for Bedrock

[English](README.md) | [日本語](README.ja.md) | [简体中文](README.zh-CN.md)

![Just Enough Resources for Bedrock](docs/images/screenshot.png)

顯示資源的來源（生物掉落、地牢箱子戰利品、村民交易、植物掉落、附魔和礦石分布）的 Minecraft 基岩版 [LeviLamina](https://github.com/LiteLDev/LeviLamina) 用戶端模組。它是 way2muchnoise 的 Java 版模組 [Just Enough Resources](https://github.com/way2muchnoise/JustEnoughResources) 的移植，也是 [Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock) 的附加元件。

> 這是非官方移植，與 way2muchnoise、Just Enough Resources 專案、Mojang 和 Microsoft 無關。請不要向原專案回報本移植的問題。

## 執行環境

| | 版本 |
|---|---|
| Minecraft 基岩版 | 1.26.60（Windows） |
| LeviLamina | 26.60.x |
| [Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock) | 0.1.0 以上 |

用戶端模組。

## 安裝

**lip**

```
lip install github.com/ch1-k-mc/JustEnoughResources-Bedrock
```

在 LeviLamina 用戶端的遊戲目錄中執行。同時需要安裝 Just Enough Items for Bedrock。

**手動**：從 [Releases](../../releases) 下載 `JustEnoughResources-client-windows-x64.zip`，將 `JustEnoughResources` 資料夾解壓縮到 `mods/`。

## 使用方法

開啟物品欄，像平常一樣使用 Just Enough Items：在物品上按 `R` 查看來源，按 `U` 查看用途。

| 分類 | 範例 |
|---|---|
| 地牢箱子 | 在鞍上按 `R` |
| 生物掉落 | 在腐肉上按 `R` |
| 村民交易 | 在小麥或工作站點方塊上按 `U` |
| 植物掉落 | 在馬鈴薯上按 `R` |
| 附魔 | 在鑽石劍上按 `U` |
| 世界生成 | 在鑽石礦石上按 `R` |

將滑鼠停在掉落物上可查看數量和機率。在世界生成中，停在圖表上可查看各高度的機率。按住 `Shift` 時附魔清單不會翻頁。

## 功能

- 從遊戲的戰利品表讀取地牢箱子的戰利品（數量和機率）
- 生物掉落及條件、生物模型、光照等級、經驗和生怪蛋
- 所有職業和流浪商人的交易（按等級）
- 植物掉落、每個物品的附魔、礦石的高度分布
- `config/jeresources.json` 的 `hiddenTabs` 可以隱藏分類
- 英文、日文、中文（簡體／繁體）

## 已知限制

- 戰利品表和交易從電腦上的原版遊戲資料讀取。不會顯示伺服器和附加包的自訂內容。
- 植物掉落和礦石分布使用原模組的 Java 版數值，可能與基岩版不同。
- 不顯示生物的生成生態域（原模組對原版生物也顯示「任意」）。
- 植物以物品圖示顯示，而不是生長中的作物方塊。
- 終界龍等部分生物可能顯示不完整。
- 在村民交易的同一等級中，如果混有需要第二件物品和不需要的交易，循環顯示的物品可能對不上。
- 設定中只有 `hiddenTabs` 有效。

## 建置

需要 [xmake](https://xmake.io) 和安裝了 clang-cl 的 Visual Studio 2022 或更新版本。

```
xmake f -y -p windows -a x64 -m release
xmake
```

模組輸出到 `bin/JustEnoughResources`。

## 授權

原模組的 **「Don't Be a Jerk」非商業授權**。不得利用本模組或其程式碼獲利。請參閱 [LICENSE](LICENSE) 和 [NOTICE.md](NOTICE.md)。
