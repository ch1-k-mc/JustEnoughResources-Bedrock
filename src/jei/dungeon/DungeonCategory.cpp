// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "jei/dungeon/DungeonCategory.h"

#include <map>

#include "nlohmann/json.hpp"

#include "jei/JeiApi.h"

#include "jei/JEIConfig.h"
#include "registry/DungeonRegistry.h"
#include "util/TranslationHelper.h"

namespace jeresources::jei::dungeon {

namespace {

using nlohmann::json;

constexpr int kItemsPerRow    = 4;
constexpr int kItemsPerColumn = 4;
constexpr int kItemsPerPage   = kItemsPerColumn * kItemsPerRow * 2;
constexpr int kSpacingX       = 166 / (kItemsPerRow * 2);
constexpr int kSpacingY       = 80 / kItemsPerColumn;
constexpr int kXFirstItem     = 6;
constexpr int kYFirstItem     = 44;
constexpr int      kPadding = 5;
constexpr int      kBgW = 163, kBgH = 120;
constexpr unsigned kTextColor = 0xFF000000u;

struct Info {
    std::string name;
    std::string stacks;
};
std::map<std::string, Info> gInfos;

void onDraw(void*, char const*, char const* data, jei_draw_api const* api, int, int) {
    if (!api) return;
    api->image(api->handle, texturePath("dungeon.png").c_str(), kPadding, kPadding, kBgW, kBgH, 0.0f, 0.0f, kBgW / 256.0f, kBgH / 256.0f);
    auto it = gInfos.find(data ? data : "");
    if (it == gInfos.end()) return;
    api->text(api->handle, it->second.name.c_str(), 50, 7, kTextColor, false);
    api->text(api->handle, it->second.stacks.c_str(), 50, 20, kTextColor, false);
}

}

bool registerCategory(std::string& error) {
    auto& jei = ::jei::Api::get();
    json  category = {
        {"uid",         kDungeon                                                                                                      },
        {"title",       util::translate("jer.dungeon.title")                                                                          },
        {"width",       kBgW + kPadding * 2                                                                                           },
        {"height",      kBgH + kPadding * 2                                                                                           },
        {"icon",        "minecraft:chest"                                                                                             },
        {"iconTexture", {{"path", texturePath("tabs.png")}, {"u0", 16 / 256.0}, {"v0", 0.0}, {"u1", 32 / 256.0}, {"v1", 16 / 256.0}}}
    };
    if (!jei.registerRecipeCategory(category.dump())) {
        error = "failed to register the dungeon category: " + jei.lastError();
        return false;
    }
    jei_category_callbacks cb{};
    cb.draw = &onDraw;
    jei.setCategoryCallbacks(kDungeon, &cb, nullptr);

    gInfos.clear();
    json recipes = json::array();
    for (auto const& entry : registry::DungeonRegistry::getInstance().getDungeons()) {
        auto const& drops = entry.getDrops();
        if (drops.empty()) continue;
        gInfos[entry.getTableName()] = Info{util::translate(entry.getName()), registry::DungeonRegistry::getNumStacks(entry)};

        int const slots  = std::min(static_cast<int>(drops.size()), kItemsPerPage);
        json      layout = json::array();
        int       x = kXFirstItem, y = kYFirstItem;
        for (int i = 0; i < slots; ++i) {
            json items   = json::array();
            json tooltip = json::array();
            for (size_t n = static_cast<size_t>(i); n < drops.size(); n += slots) {
                auto const& d = drops[n];
                items.push_back(util::itemText(d.item, std::max(d.minDrop, 1)));
                if (tooltip.empty()) tooltip.push_back(d.toString());
            }
            layout.push_back({{"role", "output"}, {"x", x}, {"y", y}, {"background", "none"}, {"items", items}, {"tooltip", tooltip}});
            x += kSpacingX;
            if (x >= kXFirstItem + kSpacingX * kItemsPerRow * 2) {
                x = kXFirstItem;
                y += kSpacingY;
            }
        }
        recipes.push_back({
            {"id",     std::string("jeresources:dungeon/") + entry.getTableName()},
            {"data",   entry.getTableName()                                       },
            {"layout", layout                                                     }
        });
    }
    if (!jei.addRecipes(kDungeon, recipes.dump())) {
        error = "failed to register the dungeon recipes: " + jei.lastError();
        return false;
    }
    return true;
}

}
