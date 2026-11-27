// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "jei/mob/MobCategory.h"

#include <map>

#include "nlohmann/json.hpp"

#include "jei/JeiApi.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/client/renderer/screen/MinecraftUIRenderContext.h"

#include "jei/JEIConfig.h"
#include "registry/MobRegistry.h"
#include "util/EntityPreviewRendering.h"
#include "util/TranslationHelper.h"

namespace jeresources::jei::mob {

namespace {

using nlohmann::json;

constexpr int      kItemsPerRow = 4, kItemsPerColumn = 4;
constexpr int      kXFirstItem = 97, kYFirstItem = 43;
constexpr int      kPadding = 5, kBgW = 163, kBgH = 120;
constexpr unsigned kTextColor = 0xFF000000u;

struct Info {
    std::string identifier;
    float       width = 0, height = 0;
    std::string name, biome, light, exp;
};
std::map<std::string, Info> gInfos;

void onDraw(void*, char const*, char const* data, jei_draw_api const* api, int mouseX, int mouseY) {
    if (!api) return;
    api->image(api->handle, texturePath("mob.png").c_str(), kPadding, kPadding, kBgW, kBgH, 0.0f, 0.0f, kBgW / 256.0f, kBgH / 256.0f);
    auto it = gInfos.find(data ? data : "");
    if (it == gInfos.end()) return;
    util::renderEntityPreview(
        *static_cast<MinecraftUIRenderContext*>(api->uiRenderContext),
        *static_cast<ClientInstance*>(api->clientInstance),
        it->second.identifier,
        api->originX,
        api->originY,
        static_cast<float>(mouseX),
        static_cast<float>(mouseY),
        util::PreviewBox{8, 44, 57, 73, it->second.width, it->second.height}
    );
    api->text(api->handle, it->second.name.c_str(), 7, 2, kTextColor, false);
    api->text(api->handle, it->second.biome.c_str(), 7, 12, kTextColor, false);
    api->text(api->handle, it->second.light.c_str(), 7, 22, kTextColor, false);
    api->text(api->handle, it->second.exp.c_str(), 7, 32, kTextColor, false);
}

}

bool registerCategory(std::string& error) {
    auto& jei      = ::jei::Api::get();
    json  category = {
        {"uid",         kMob                                                                                                           },
        {"title",       util::translate("jer.mob.title")                                                                               },
        {"width",       kBgW + kPadding * 2                                                                                            },
        {"height",      kBgH + kPadding * 2                                                                                            },
        {"icon",        "minecraft:zombie_head"                                                                                        },
        {"iconTexture", {{"path", texturePath("tabs.png")}, {"u0", 16 / 256.0}, {"v0", 16 / 256.0}, {"u1", 32 / 256.0}, {"v1", 32 / 256.0}}}
    };
    if (!jei.registerRecipeCategory(category.dump())) {
        error = "failed to register the mob category: " + jei.lastError();
        return false;
    }
    jei_category_callbacks cb{};
    cb.draw = &onDraw;
    jei.setCategoryCallbacks(kMob, &cb, nullptr);

    std::string const anyBiome = util::translate("jer.mob.spawn") + " " + util::translate("jer.any");
    gInfos.clear();
    json recipes = json::array();
    for (auto const& mob : registry::MobRegistry::getInstance().getMobs()) {
        gInfos[mob.getIdentifier()] = Info{
            mob.getIdentifier(),
            mob.collisionWidth,
            mob.collisionHeight,
            mob.getMobName(),
            anyBiome,
            mob.getLightLevel().toString(),
            util::translate("jer.mob.exp") + ": " + mob.getExp()
        };
        auto const& drops     = mob.getDrops();
        int const   dropCount = std::min(static_cast<int>(drops.size()), kItemsPerRow * kItemsPerColumn);
        json        layout    = json::array();
        for (int slotNumber = 0; slotNumber < kItemsPerRow * kItemsPerColumn; ++slotNumber) {
            int const i = slotNumber % kItemsPerRow, ii = slotNumber / kItemsPerRow;
            json      slot = {
                {"role", "output"},
                {"x", kXFirstItem + i * (72 / kItemsPerRow)},
                {"y", kYFirstItem + ii * (80 / kItemsPerColumn)},
                {"background", "none"}
            };
            if (slotNumber < dropCount) {
                auto const& d = drops[slotNumber];
                slot["items"] = json::array({util::itemText(d.item, std::max(d.minDrop, 1))});
                json tooltip = json::array({d.toString()});
                for (auto const& line : d.getTooltipText()) tooltip.push_back(line);
                slot["tooltip"] = tooltip;
            }
            layout.push_back(std::move(slot));
        }
        if (auto const& egg = mob.getSpawnEgg()) {
            layout.push_back({{"role", "catalyst"}, {"x", 151}, {"y", 22}, {"background", "none"}, {"items", json::array({util::itemText(*egg)})}});
        }
        recipes.push_back({
            {"id",     "jeresources:mob/" + mob.getIdentifier()},
            {"data",   mob.getIdentifier()                     },
            {"layout", layout                                   }
        });
    }
    if (!jei.addRecipes(kMob, recipes.dump())) {
        error = "failed to register the mob recipes: " + jei.lastError();
        return false;
    }
    return true;
}

}
