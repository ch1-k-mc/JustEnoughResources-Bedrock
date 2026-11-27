// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "jei/worldgen/WorldGenCategory.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

#include "nlohmann/json.hpp"

#include "jei/JeiApi.h"

#include "api/conditionals/Conditional.h"
#include "jei/JEIConfig.h"
#include "util/ItemHelper.h"
#include "util/TranslationHelper.h"

namespace jeresources::jei::worldgen {

namespace {

using nlohmann::json;
using Distribution = std::vector<float>;

constexpr int kSize = 256 + 64;

Distribution& addDistribution(Distribution& base, Distribution const& add, int offset = 0) {
    int addCount = 0;
    for (int i = offset; i < std::min(static_cast<int>(base.size()), static_cast<int>(add.size()) + offset); ++i) base[i] += add[addCount++];
    return base;
}

Distribution getTriangularDistribution(int minY, int rand1, int rand2, float maxChance) {
    Distribution triangle(rand1 + rand2 + 1, 0.0f);
    float const  modChance = maxChance / static_cast<float>(std::min(rand1, rand2));
    for (int i = 0; i < rand1; ++i)
        for (int j = 0; j < rand2; ++j) triangle[i + j] += modChance;
    Distribution result(kSize, 0.0f);
    for (int i = 0; i < static_cast<int>(triangle.size()); ++i) {
        int const mapToPos = i + minY + 64;
        if (mapToPos < 0) continue;
        if (mapToPos == kSize) break;
        result[mapToPos] = triangle[i];
    }
    return result;
}

Distribution getTriangularDistribution(int midY, int range, float maxChance) { return getTriangularDistribution(midY - range, range, range, maxChance); }

Distribution getSquareDistribution(int minY, int maxY, float chance) {
    Distribution result(kSize, 0.0f);
    for (int i = minY + 64; i <= maxY + 64; ++i) result[i] = chance;
    return result;
}

Distribution getRampDistribution(int minY, int maxY, float minChance, float maxChance) {
    if (minY == maxY) return {};
    if (minY > maxY) {
        auto r = getRampDistribution(maxY, minY, minChance, maxChance);
        std::reverse(r.begin(), r.end());
        return r;
    }
    int const    range = maxY - minY;
    float const  diff  = maxChance - minChance;
    Distribution result(range + 1, 0.0f);
    for (int i = 0; i < range; ++i) result[i] = minChance + (diff * static_cast<float>(i)) / static_cast<float>(range);
    return result;
}

Distribution getRampDistribution(int minY, int maxY, float maxChance) { return getRampDistribution(minY + 64, maxY + 64, 0.0f, maxChance); }

Distribution getRoundedSquareDistribution(int min0, int minY, int maxY, int max0, float chance) {
    Distribution result(kSize, 0.0f);
    addDistribution(result, getRampDistribution(min0, minY, chance), min0 + 64);
    addDistribution(result, getSquareDistribution(minY, maxY, chance));
    addDistribution(result, getRampDistribution(max0, maxY, chance), maxY + 64);
    return result;
}

float calculateChance(int veinCount, int veinSize, int minY, int maxY) {
    return static_cast<float>(veinCount * veinSize) / static_cast<float>((maxY - minY + 1) * (256 + 64));
}

Distribution square(int veinCount, int veinSize, int minY, int maxY) {
    return getRoundedSquareDistribution(
        std::max(minY - veinSize / 2, -64),
        std::max(minY, -64),
        std::min(maxY, 255),
        std::min(maxY + veinSize / 2, 255),
        calculateChance(veinCount, veinSize, minY, maxY)
    );
}

Distribution triangular(int veinCount, int veinSize, int midY, int range) {
    return getTriangularDistribution(midY, range, calculateChance(veinCount, veinSize, midY - range, midY + range));
}

struct Drop {
    std::string item;
    int         minDrop = 1, maxDrop = 1;
    bool        fortune = false;
};

struct WorldGenEntry {
    std::string       block, deepslate;
    std::string       dimension;
    std::string       biome;
    bool              silkTouch = false;
    std::vector<Drop> drops;
    Distribution      distribution = Distribution(kSize, 0.0f);

    [[nodiscard]] int minY() const {
        int lo = kSize;
        for (int i = 0; i < kSize; ++i) {
            if (distribution[i] > 0) {
                lo = i;
                break;
            }
        }
        if (lo == kSize) lo = 0;
        return (lo < 128 + 32 ? 0 : 128 + 32) - 64;
    }
    [[nodiscard]] int maxY() const {
        int hi = 0;
        for (int i = 0; i < kSize; ++i) {
            if (distribution[i] > 0) hi = i;
        }
        if (hi == 0) hi = 255 + 64;
        return hi <= 127 + 32 ? 127 + 32 : 255 + 32;
    }
    [[nodiscard]] std::vector<float> chances() const {
        int const lo = minY() + 64, hi = maxY() + 64;
        return {distribution.begin() + lo, distribution.begin() + std::min(hi + 1, kSize)};
    }
};

std::vector<WorldGenEntry> vanillaOres() {
    auto ore = [](char const* block, char const* deepslate, Distribution d, char const* dimension, char const* biome, bool silk, std::vector<Drop> drops) {
        WorldGenEntry e;
        e.block        = block;
        e.deepslate    = deepslate ? deepslate : "";
        e.distribution = std::move(d);
        e.dimension    = dimension;
        e.biome        = biome ? biome : "";
        e.silkTouch    = silk;
        e.drops        = std::move(drops);
        return e;
    };
    char const* ow = "minecraft:overworld";
    char const* ne = "minecraft:the_nether";
    return {
        ore("minecraft:coal_ore", "minecraft:deepslate_coal_ore", square(30, 16, 136, 256), ow, nullptr, true, {{"minecraft:coal", 1, 4, true}}),
        ore("minecraft:coal_ore", "minecraft:deepslate_coal_ore", triangular(20, 16, 96, 96), ow, nullptr, true, {{"minecraft:coal", 1, 4, true}}),
        ore("minecraft:copper_ore", "minecraft:deepslate_copper_ore", triangular(16, 8, 46, 66), ow, nullptr, true, {{"minecraft:raw_copper", 2, 20, true}}),
        ore("minecraft:copper_ore", "minecraft:deepslate_copper_ore", triangular(16, 16, 46, 66), ow, "minecraft:dripstone_caves", true, {{"minecraft:raw_copper", 2, 20, true}}),
        ore("minecraft:lapis_ore", "minecraft:deepslate_lapis_ore", square(4, 8, -64, 64), ow, nullptr, true, {{"minecraft:lapis_lazuli", 4, 36, true}}),
        ore("minecraft:lapis_ore", "minecraft:deepslate_lapis_ore", triangular(2, 8, 0, 32), ow, nullptr, true, {{"minecraft:lapis_lazuli", 4, 36, true}}),
        ore("minecraft:iron_ore", "minecraft:deepslate_iron_ore", triangular(90, 8, 232, 152), ow, nullptr, true, {{"minecraft:raw_iron", 1, 4, true}}),
        ore("minecraft:iron_ore", "minecraft:deepslate_iron_ore", triangular(10, 8, 16, 40), ow, nullptr, true, {{"minecraft:raw_iron", 1, 4, true}}),
        ore("minecraft:iron_ore", "minecraft:deepslate_iron_ore", square(10, 8, -64, 72), ow, nullptr, true, {{"minecraft:raw_iron", 1, 4, true}}),
        ore("minecraft:gold_ore", "minecraft:deepslate_gold_ore", square(1, 8, -64, -48), ow, nullptr, true, {{"minecraft:raw_gold", 1, 4, true}}),
        ore("minecraft:gold_ore", "minecraft:deepslate_gold_ore", triangular(4, 8, -16, 48), ow, nullptr, true, {{"minecraft:raw_gold", 1, 4, true}}),
        ore("minecraft:gold_ore", "minecraft:deepslate_gold_ore", triangular(50, 8, -16, 48), ow, "minecraft:badlands", true, {{"minecraft:raw_gold", 1, 4, true}}),
        ore("minecraft:redstone_ore", "minecraft:deepslate_redstone_ore", triangular(8, 8, -64, 32), ow, nullptr, true, {{"minecraft:redstone", 1, 32, true}}),
        ore("minecraft:redstone_ore", "minecraft:deepslate_redstone_ore", square(4, 8, -64, 15), ow, nullptr, true, {{"minecraft:redstone", 1, 32, true}}),
        ore("minecraft:diamond_ore", "minecraft:deepslate_diamond_ore", triangular(6, 6, -64, 64), ow, nullptr, true, {{"minecraft:diamond", 1, 4, true}}),
        ore("minecraft:emerald_ore", "minecraft:deepslate_emerald_ore", triangular(100, 4, 202, 218), ow, nullptr, true, {{"minecraft:emerald", 1, 4, true}}),
        ore("minecraft:quartz_ore", nullptr, square(16, 16, 10, 128), ne, nullptr, true, {{"minecraft:quartz", 1, 4, true}}),
        ore("minecraft:nether_gold_ore", nullptr, square(8, 16, 15, 117), ne, nullptr, true, {{"minecraft:gold_nugget", 2, 24, true}}),
        ore("minecraft:ancient_debris", nullptr, getTriangularDistribution(14, 9, 0.00016f), ne, nullptr, false, {}),
    };
}

constexpr int      kXOffset = 49 - 20, kYOffset = 52, kXAxisSize = 100 + 20 + 8, kYAxisSize = 40;
constexpr int      kXItem = 6, kYItem = 22, kXDropItem = 6, kYDropItem = 67, kDropItemCount = 8;
constexpr int      kPadding = 5, kBgW = 156, kBgH = 80;
constexpr unsigned kGray = 0xFF888888u, kBlack = 0xFF000000u, kTextColor = 0xFF000000u;

std::map<std::string, WorldGenEntry> gEntries;

void drawLine(jei_draw_api const* api, int x0, int y0, int x1, int y1, unsigned color) {
    int const steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
    if (steps == 0) {
        api->fill(api->handle, x0, y0, x0 + 1, y0 + 1, color);
        return;
    }
    for (int i = 0; i <= steps; ++i) {
        int const x = x0 + (x1 - x0) * i / steps, y = y0 + (y1 - y0) * i / steps;
        api->fill(api->handle, x, y, x + 1, y + 1, color);
    }
}

std::string dimensionName(std::string const& dim) {
    std::string key = "jer.dim." + dim;
    std::string t   = util::translate(key);
    return t == key ? dim : t;
}

void onDraw(void*, char const*, char const* data, jei_draw_api const* api, int, int) {
    if (!api) return;
    drawLine(api, kXOffset, kYOffset, kXOffset + kXAxisSize, kYOffset, kGray);
    drawLine(api, kXOffset, kYOffset, kXOffset, kYOffset - kYAxisSize, kGray);
    api->image(api->handle, texturePath("world_gen.png").c_str(), kPadding, kPadding, kBgW, kBgH, 0.0f, 0.0f, kBgW / 256.0f, kBgH / 256.0f);
    auto it = gEntries.find(data ? data : "");
    if (it == gEntries.end()) return;
    auto const& e      = it->second;
    auto const  array  = e.chances();
    double      max    = 0;
    for (float d : array) max = std::max(max, static_cast<double>(d));
    if (max <= 0 || array.size() < 2) return;
    double       xPrev = kXOffset, yPrev = kYOffset;
    double const space = kXAxisSize / ((array.size() - 1) * 1.0);
    for (size_t i = 0; i < array.size(); ++i) {
        double const y = kYOffset - ((array[i] / max) * kYAxisSize);
        if (i > 0) {
            double const x = xPrev + space;
            drawLine(api, static_cast<int>(xPrev), static_cast<int>(yPrev), static_cast<int>(x), static_cast<int>(y), kBlack);
            xPrev = x;
        }
        yPrev = y;
    }
    char buf[32];
    int const xPercents = kXOffset - 2, yPercents = kYOffset - 4;
    auto      textAt    = [&](std::string const& s, int x, int y) { api->text(api->handle, s.c_str(), x, y, kTextColor, false); };
    auto      width     = [&](std::string const& s) { return api->textWidth(api->handle, s.c_str()); };
    textAt("0%", xPercents - width("0%"), yPercents);
    std::snprintf(buf, sizeof(buf), "%.2f%%", max * 100);
    textAt(buf, xPercents - width(buf), yPercents - kYAxisSize);
    int const   yLabels = kYOffset + 2;
    std::string minL = std::to_string(e.minY()), maxL = std::to_string(e.maxY()), midL = std::to_string((e.minY() + e.maxY()) / 2);
    textAt(minL, kXOffset - width(minL) / 2, yLabels);
    textAt(maxL, kXOffset + kXAxisSize - width(maxL) / 2, yLabels);
    textAt(midL, kXOffset + kXAxisSize / 2 - width(midL) / 2, yLabels);
    textAt(util::translate("jer.worldgen.drops"), kXDropItem, kYDropItem - 8);
    textAt(dimensionName(e.dimension), 0, 0);
}

bool onTooltip(void*, char const*, char const* data, int mouseX, int mouseY, char* buf, int bufSize) {
    auto it = gEntries.find(data ? data : "");
    if (it == gEntries.end()) return false;
    if (!(mouseX >= kXOffset - 1 && mouseX < kXOffset + kXAxisSize && mouseY >= kYOffset - kYAxisSize - 1 && mouseY < kYOffset)) return false;
    auto const   chances = it->second.chances();
    double const space   = kXAxisSize / (chances.size() * 1.0);
    int const    index   = static_cast<int>((mouseX - kXOffset + 1) / space);
    if (index < 0 || index >= static_cast<int>(chances.size())) return false;
    float const chance = chances[index] * 100;
    char        line[64];
    if (chance > 0.01f || chance == 0) std::snprintf(line, sizeof(line), "Y: %d (%.2f%%)", index + it->second.minY(), chance);
    else std::snprintf(line, sizeof(line), "Y: %d <0.01%%", index + it->second.minY());
    if (static_cast<int>(std::strlen(line)) + 1 > bufSize) return false;
    std::memcpy(buf, line, std::strlen(line) + 1);
    return true;
}

std::string biomeName(std::string const& id) {
    std::string s = id.substr(id.find(':') + 1), out;
    bool        up = true;
    for (char c : s) {
        if (c == '_') {
            out += ' ';
            up = true;
        } else {
            out += up ? static_cast<char>(std::toupper(static_cast<unsigned char>(c))) : c;
            up = false;
        }
    }
    return out;
}

}

bool registerCategory(std::string& error) {
    auto& jei      = ::jei::Api::get();
    json  category = {
        {"uid",         kWorldGen                                                                                                   },
        {"title",       util::translate("jer.worldgen.title")                                                                       },
        {"width",       kBgW + kPadding * 2                                                                                         },
        {"height",      kBgH + kPadding * 2                                                                                         },
        {"icon",        "minecraft:iron_ore"                                                                                        },
        {"iconTexture", {{"path", texturePath("tabs.png")}, {"u0", 32 / 256.0}, {"v0", 16 / 256.0}, {"u1", 48 / 256.0}, {"v1", 32 / 256.0}}}
    };
    if (!jei.registerRecipeCategory(category.dump())) {
        error = "failed to register the world gen category: " + jei.lastError();
        return false;
    }
    jei_category_callbacks cb{};
    cb.draw    = &onDraw;
    cb.tooltip = &onTooltip;
    jei.setCategoryCallbacks(kWorldGen, &cb, nullptr);

    gEntries.clear();
    std::vector<std::string> order;
    for (auto& e : vanillaOres()) {
        std::string const key = e.block + "|" + e.dimension + "|" + e.biome;
        if (auto it = gEntries.find(key); it != gEntries.end()) {
            addDistribution(it->second.distribution, e.distribution);
        } else {
            order.push_back(key);
            gEntries.emplace(key, std::move(e));
        }
    }

    json recipes = json::array();
    for (auto const& key : order) {
        auto const& e     = gEntries[key];
        auto        block = util::resolveItem(e.block);
        if (!block) continue;
        json blocks = json::array({util::itemText(*block)});
        if (!e.deepslate.empty()) {
            if (auto d = util::resolveItem(e.deepslate)) blocks.push_back(util::itemText(*d));
        }
        json oreTip = json::array();
        if (e.silkTouch) oreTip.push_back(api::conditionals::Conditional::silkTouch.toString());
        if (!e.biome.empty()) {
            oreTip.push_back(util::translate("jer.worldgen.biomes") + ":");
            oreTip.push_back(biomeName(e.biome));
        }
        json layout = json::array({
            {{"role", "output"}, {"x", kXItem}, {"y", kYItem}, {"background", "none"}, {"items", blocks}, {"tooltip", oreTip}}
        });
        for (int i = 0; i < std::min(kDropItemCount, static_cast<int>(e.drops.size())); ++i) {
            auto const& d    = e.drops[i];
            auto        item = util::resolveItem(d.item);
            if (!item) continue;
            std::string line = " - " + util::translate("jer.worldgen.base") + ": " + std::to_string(d.minDrop)
                             + (d.minDrop == d.maxDrop ? "" : " - " + std::to_string(d.maxDrop));
            if (d.fortune) line += " " + util::translate("jer.worldgen.affectedByFortune");
            layout.push_back({
                {"role",       "output"                                                       },
                {"x",          kXDropItem + i * 18                                            },
                {"y",          kYDropItem                                                     },
                {"background", "none"                                                         },
                {"items",      json::array({util::itemText(*item, std::max(d.minDrop, 1))})},
                {"tooltip",    json::array({util::translate("jer.worldgen.average"), line})}
            });
        }
        recipes.push_back({
            {"id",     "jeresources:worldgen/" + key},
            {"data",   key                          },
            {"layout", layout                       }
        });
    }
    if (!jei.addRecipes(kWorldGen, recipes.dump())) {
        error = "failed to register the world gen recipes: " + jei.lastError();
        return false;
    }
    return true;
}

}
