// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "jei/enchantment/EnchantmentCategory.h"

#include <chrono>
#include <map>
#include <set>
#include <vector>

#include <Windows.h>

#include "nlohmann/json.hpp"

#include "jei/JeiApi.h"

#include "ll/api/service/TargetedBedrock.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/world/item/Item.h"
#include "mc/world/item/ItemInstance.h"
#include "mc/world/item/ItemStack.h"
#include "mc/world/item/enchanting/Enchant.h"
#include "mc/world/item/enchanting/EnchantUtils.h"
#include "mc/world/item/enchanting/EnchantmentInstance.h"
#include "mc/world/item/registry/CreativeItemEntry.h"
#include "mc/world/item/registry/CreativeItemRegistry.h"
#include "mc/world/item/registry/ItemRegistryManager.h"
#include "mc/world/item/registry/ItemRegistryRef.h"

#include "jei/JEIConfig.h"
#include "util/ItemHelper.h"
#include "util/TranslationHelper.h"

namespace jeresources::jei::enchantment {

namespace {

using nlohmann::json;

constexpr int      kItemX = 13, kItemY = 12;
constexpr int      kEntriesPerPage = 11;
constexpr int      kEnchantX = 35, kFirstEnchantY = 7, kSpacingY = 10;
constexpr int      kPageX = 55, kPageY = 120;
constexpr int      kCycleSeconds = 2;
constexpr int      kPadding = 5, kBgW = 163, kBgH = 120;
constexpr unsigned kTextColor = 0xFF000000u;

std::map<std::string, std::vector<std::string>> gLines;

bool guardedApply(ItemStackBase& stack, EnchantmentInstance const& instance) {
    __try {
        return EnchantUtils::applyEnchant(stack, instance, false);
    } __except (1 ) {
        return false;
    }
}

std::string translatedWithLevels(Enchant const& e) {
    std::string s = util::gameTranslate(e.mDescription) + " " + util::gameTranslate("enchantment.level.1");
    if (e.getMinLevel() != e.getMaxLevel()) s += "-" + util::gameTranslate("enchantment.level." + std::to_string(e.getMaxLevel()));
    return s;
}

int currentPage(int lastSet) {
    static int  page = 0;
    static auto next = std::chrono::steady_clock::now() + std::chrono::seconds(kCycleSeconds);
    auto        now  = std::chrono::steady_clock::now();
    if (now > next) {
        if ((::GetAsyncKeyState(VK_SHIFT) & 0x8000) == 0) page = page >= lastSet ? 0 : page + 1;
        next = now + std::chrono::seconds(kCycleSeconds);
    }
    return std::min(page, lastSet);
}

void onDraw(void*, char const*, char const* data, jei_draw_api const* api, int, int) {
    if (!api) return;
    api->image(api->handle, texturePath("enchantment.png").c_str(), kPadding, kPadding, kBgW, kBgH, 0.0f, 0.0f, kBgW / 256.0f, kBgH / 256.0f);
    auto it = gLines.find(data ? data : "");
    if (it == gLines.end()) return;
    auto const& lines   = it->second;
    int const   lastSet = static_cast<int>(lines.size()) / (kEntriesPerPage + 1);
    int const   set     = currentPage(lastSet);
    int         y       = kFirstEnchantY;
    for (int i = set * kEntriesPerPage; i < static_cast<int>(lines.size()) && i < (set + 1) * kEntriesPerPage; ++i) {
        api->text(api->handle, lines[i].c_str(), kEnchantX, y, kTextColor, false);
        y += kSpacingY;
    }
    if (lastSet > 0) {
        std::string page = util::translate("jer.page") + " " + std::to_string(set + 1) + " " + util::translate("jer.of") + " " + std::to_string(lastSet + 1);
        api->text(api->handle, page.c_str(), kPageX, kPageY, kTextColor, false);
    }
}

}

bool registerCategory(std::string& error) {
    auto& jei      = ::jei::Api::get();
    json  category = {
        {"uid",         kEnchantment                                                                                                },
        {"title",       util::translate("jer.enchantments.title")                                                                   },
        {"width",       kBgW + kPadding * 2                                                                                         },
        {"height",      kBgH + kPadding * 2                                                                                         },
        {"icon",        "minecraft:enchanted_book"                                                                                  },
        {"iconTexture", {{"path", texturePath("tabs.png")}, {"u0", 32 / 256.0}, {"v0", 0.0}, {"u1", 48 / 256.0}, {"v1", 16 / 256.0}}}
    };
    if (!jei.registerRecipeCategory(category.dump())) {
        error = "failed to register the enchantment category: " + jei.lastError();
        return false;
    }
    jei_category_callbacks cb{};
    cb.draw = &onDraw;
    jei.setCategoryCallbacks(kEnchantment, &cb, nullptr);

    auto ci = ll::service::getClientInstance();
    if (!ci) {
        error = "no ClientInstance";
        return false;
    }
    ItemRegistryRef                         reg = ci->getItemRegistry();
    ItemRegistryManager::ScopedItemRegistry scoped(reg.mWeakRegistry);

    std::vector<Enchant const*> enchants;
    for (auto const& e : Enchant::mEnchants()) {
        if (e && !e->mIsDisabled) enchants.push_back(e.get());
    }

    gLines.clear();
    json                  recipes = json::array();
    std::set<std::string> seen;
    auto                  creative = reg.getCreativeItemRegistry();
    if (creative) {
        for (auto const& entry : *creative->mCreativeItems) {
            ItemInstance const& instance = entry.mItemInstance;
            Item const*         item     = instance.mItem.get();
            if (!item || !seen.insert(item->mFullName->getString()).second) continue;
            if (item->mFullName->getString() == "minecraft:book" || item->mFullName->getString() == "minecraft:enchanted_book") continue;
            std::vector<std::string> lines;
            for (auto const* e : enchants) {
                ItemStack stack;
                stack.reinit(*item, 1, 0);
                EnchantmentInstance ench;
                ench.mEnchantType = e->mEnchantType;
                ench.mLevel       = 1;
                if (guardedApply(stack, ench)) lines.push_back(translatedWithLevels(*e));
            }
            if (lines.empty()) continue;
            std::string const text = util::itemText({item->mFullName->getString(), 0});
            gLines[text]           = std::move(lines);
            recipes.push_back({
                {"id",     "jeresources:enchantment/" + item->mFullName->getString()},
                {"data",   text                                                      },
                {"layout", json::array({{{"role", "input"}, {"x", kItemX}, {"y", kItemY}, {"background", "none"}, {"items", json::array({text})}}})}
            });
        }
    }
    if (!jei.addRecipes(kEnchantment, recipes.dump())) {
        error = "failed to register the enchantment recipes: " + jei.lastError();
        return false;
    }
    return true;
}

}
