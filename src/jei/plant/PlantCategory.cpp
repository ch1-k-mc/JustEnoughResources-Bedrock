// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "jei/plant/PlantCategory.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <vector>

#include "nlohmann/json.hpp"

#include "jei/JeiApi.h"

#include "jei/JEIConfig.h"
#include "util/ItemHelper.h"
#include "util/TranslationHelper.h"

namespace jeresources::jei::plant {

namespace {

using nlohmann::json;

constexpr int kGrassX = 80, kGrassY = 11;
constexpr int kOutputX = 7, kOutputY = 61, kOutputScale = 20;
constexpr int kPadding = 5, kBgW = 165, kBgH = 120;

struct PlantDrop {
    std::string item;
    int         minDrop = 0, maxDrop = 0;
    float       chance  = std::nanf("");
};

struct PlantEntry {
    std::string            plant;
    std::string            soil = "minecraft:farmland";
    std::vector<PlantDrop> drops;
};

std::vector<PlantEntry> vanillaPlants() {
    return {
        {"minecraft:potato",       "minecraft:farmland",    {{"minecraft:potato", 1, 4}, {"minecraft:poisonous_potato", 0, 0, 0.02f}}},
        {"minecraft:carrot",       "minecraft:farmland",    {{"minecraft:carrot", 1, 4}}                                              },
        {"minecraft:wheat_seeds",  "minecraft:farmland",    {{"minecraft:wheat", 1, 1}, {"minecraft:wheat_seeds", 0, 3}}              },
        {"minecraft:melon_seeds",  "minecraft:farmland",    {{"minecraft:melon_slice", 3, 7}}                                         },
        {"minecraft:pumpkin_seeds", "minecraft:farmland",   {{"minecraft:pumpkin", 1, 1}}                                             },
        {"minecraft:beetroot_seeds", "minecraft:farmland",  {{"minecraft:beetroot", 1, 1}, {"minecraft:beetroot_seeds", 0, 3}}        },
        {"minecraft:nether_wart",  "minecraft:soul_sand",   {{"minecraft:nether_wart", 2, 4}}                                         },
        {"minecraft:sweet_berries", "minecraft:grass_block", {{"minecraft:sweet_berries", 1, 3}}                                      },
    };
}

std::string chanceString(PlantDrop const& d) {
    if (std::isnan(d.chance)) return std::to_string(d.minDrop) + (d.minDrop == d.maxDrop ? "" : " - " + std::to_string(d.maxDrop));
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%2.2f%%", d.chance * 100);
    return buf;
}

std::map<std::string, std::string> gSoils;

void onDraw(void*, char const*, char const* data, jei_draw_api const* api, int, int) {
    if (!api) return;
    api->image(api->handle, texturePath("plant.png").c_str(), kPadding, kPadding, kBgW, kBgH, 0.0f, 0.0f, kBgW / 256.0f, kBgH / 256.0f);
    auto it = gSoils.find(data ? data : "");
    if (it == gSoils.end()) return;
    api->item(api->handle, it->second.c_str(), 20, 20, 1.25f);
    api->item(api->handle, data, 20, 2, 1.25f);
}

}

bool registerCategory(std::string& error) {
    auto& jei      = ::jei::Api::get();
    json  category = {
        {"uid",         kPlant                                                                                                       },
        {"title",       util::translate("jer.plant.title")                                                                           },
        {"width",       kBgW + kPadding * 2                                                                                          },
        {"height",      kBgH + kPadding * 2                                                                                          },
        {"icon",        "minecraft:wheat"                                                                                            },
        {"iconTexture", {{"path", texturePath("tabs.png")}, {"u0", 0.0}, {"v0", 16 / 256.0}, {"u1", 16 / 256.0}, {"v1", 32 / 256.0}}}
    };
    if (!jei.registerRecipeCategory(category.dump())) {
        error = "failed to register the plant category: " + jei.lastError();
        return false;
    }
    jei_category_callbacks cb{};
    cb.draw = &onDraw;
    jei.setCategoryCallbacks(kPlant, &cb, nullptr);

    gSoils.clear();
    json recipes = json::array();
    for (auto const& entry : vanillaPlants()) {
        auto plant = util::resolveItem(entry.plant);
        if (!plant) continue;
        std::string const plantText = util::itemText(*plant);
        if (auto soil = util::resolveItem(entry.soil)) gSoils[plantText] = util::itemText(*soil);
        json layout = json::array({
            {{"role", "input"}, {"x", kGrassX}, {"y", kGrassY}, {"background", "none"}, {"items", json::array({plantText})}}
        });
        int x = 0, y = 0;
        for (auto const& d : entry.drops) {
            auto item = util::resolveItem(d.item);
            if (!item) continue;
            layout.push_back({
                {"role",       "output"                                                       },
                {"x",          kOutputX + x                                                   },
                {"y",          kOutputY + y                                                   },
                {"background", "none"                                                         },
                {"items",      json::array({util::itemText(*item, std::max(d.minDrop, 1))})},
                {"tooltip",    json::array({chanceString(d)})                                 }
            });
            x += kOutputScale;
            if (x > 147) {
                x = 0;
                y += kOutputScale;
            }
        }
        recipes.push_back({
            {"id",     "jeresources:plant/" + plant->name},
            {"data",   plantText                         },
            {"layout", layout                            }
        });
    }
    if (!jei.addRecipes(kPlant, recipes.dump())) {
        error = "failed to register the plant recipes: " + jei.lastError();
        return false;
    }
    return true;
}

}
