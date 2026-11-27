# Just Enough Resources for Bedrock

[English](README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md)

![Just Enough Resources for Bedrock](docs/images/screenshot.png)

資源の入手先（Mob のドロップ・ダンジョンのチェストの中身・村人の取引・作物のドロップ・エンチャント・鉱石の分布）を見せる、Minecraft 統合版の [LeviLamina](https://github.com/LiteLDev/LeviLamina) クライアント Mod です。Java 版の Mod [Just Enough Resources](https://github.com/way2muchnoise/JustEnoughResources)（way2muchnoise 作）の移植で、[Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock) のアドオンです。

> 非公式の移植です。way2muchnoise、Just Enough Resources の開発元、Mojang、Microsoft とは関係ありません。この移植の不具合を本家に報告しないでください。

## 動作環境

| | 版 |
|---|---|
| Minecraft 統合版 | 1.26.60（Windows） |
| LeviLamina | 26.60.x |
| [Just Enough Items for Bedrock](https://github.com/ch1-k-mc/JustEnoughItems-Bedrock) | 0.1.0 以降 |

クライアント Mod です。

## 導入

**lip**

```
lip install github.com/ch1-k-mc/JustEnoughResources-Bedrock
```

LeviLamina クライアントのゲームフォルダで実行します。Just Enough Items for Bedrock も入れてください。

**手動**: [Releases](../../releases) から `JustEnoughResources-client-windows-x64.zip` を落とし、`JustEnoughResources` フォルダを `mods/` に展開します。

## 使い方

インベントリを開き、いつもどおり Just Enough Items を使います。品の上で `R` は入手先、`U` は使い道です。

| カテゴリ | 例 |
|---|---|
| ダンジョンチェスト | 鞍で `R` |
| モブのドロップ | 腐った肉で `R` |
| 村人の取引 | 小麦、または仕事場のブロックで `U` |
| 植物のドロップ | ジャガイモで `R` |
| エンチャント | ダイヤの剣で `U` |
| ワールド生成 | ダイヤモンド鉱石で `R` |

落とす品にマウスを当てると個数と確率が出ます。ワールド生成ではグラフにマウスを当てると高さごとの確率が出ます。エンチャントの一覧は `Shift` を押している間ページが変わりません。

## 機能

- ゲームのルートテーブルからダンジョンのチェストの中身（個数と確率）
- Mob のドロップと条件、Mob の姿・明るさ・経験値・スポーンエッグ
- すべての職業と行商人の取引（段ごと）
- 作物のドロップ、品ごとのエンチャント、鉱石の高さごとの分布
- `config/jeresources.json` の `hiddenTabs` でカテゴリを隠せる
- 英語・日本語・中国語（簡体字・繁体字）

## 既知の制限

- ルートテーブルと取引は、PC にあるバニラのゲームのデータから読みます。サーバーやアドオンの独自のものは出ません。
- 作物のドロップと鉱石の分布は、本家の Java 版の値です。統合版と違うことがあります。
- Mob の湧くバイオームは出ません（本家もバニラの Mob は「任意」）。
- 作物は育つブロックではなく、品の絵で描きます。
- エンダードラゴンなど、一部の Mob は欠けて見えることがあります。
- 村人の取引で、2 つ目の欲しい品がある取引と無い取引が同じ段に混ざると、巡回する品がずれることがあります。
- 設定で効くのは `hiddenTabs` だけです。

## ビルド

[xmake](https://xmake.io) と、clang-cl を入れた Visual Studio 2022 以降が要ります。

```
xmake f -y -p windows -a x64 -m release
xmake
```

`bin/JustEnoughResources` にできます。

## ライセンス

本家の **「Don't Be a Jerk」非営利ライセンス**です。この Mod やコードで収益を得ることはできません。[LICENSE](LICENSE) と [NOTICE.md](NOTICE.md) を見てください。
