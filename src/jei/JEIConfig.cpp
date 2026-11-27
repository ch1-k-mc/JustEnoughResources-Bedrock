// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "jei/JEIConfig.h"

#include <Windows.h>

#include "jei/JeiApi.h"

#include "ll/api/mod/NativeMod.h"

#include "entry/DungeonEntry.h"
#include "jei/dungeon/DungeonCategory.h"
#include "jei/enchantment/EnchantmentCategory.h"
#include "jei/mob/MobCategory.h"
#include "jei/plant/PlantCategory.h"
#include "jei/villager/VillagerCategory.h"
#include "jei/worldgen/WorldGenCategory.h"
#include "registry/DungeonRegistry.h"
#include "registry/MobRegistry.h"
#include "util/LootTableHelper.h"

namespace jeresources::jei {

namespace {
std::filesystem::path gTextureDir;
}

void setTextureDir(std::filesystem::path dir) { gTextureDir = std::move(dir); }

std::string texturePath(char const* file) {
    auto u8 = (gTextureDir / file).generic_u8string();
    return std::string(u8.begin(), u8.end());
}

bool hasClip() {
    HMODULE dll = ::GetModuleHandleW(L"JustEnoughItems.dll");
    return dll && ::GetProcAddress(dll, "jei_set_category_hidden") != nullptr;
}

bool registerAll(std::string& error) {
    if (!::jei::Api::get().recipesAvailable()) {
        error = "JustEnoughItems not found";
        return false;
    }
    auto& loot = util::LootTableHelper::get();
    loot.reload();
    auto& dungeons = registry::DungeonRegistry::getInstance();
    dungeons.clear();
    for (auto const& name : loot.getAllChestLootTables()) {
        try {
            if (auto const* table = loot.getLootTable(name)) dungeons.registerDungeonEntry(entry::DungeonEntry(name, *table));
        } catch (std::exception const& e) {
            ll::mod::NativeMod::current()->getLogger().warn("Cannot read the loot table: {}: {}", name, e.what());
        }
    }
    auto& mobs = registry::MobRegistry::getInstance();
    mobs.clear();
    mobs.registerVanillaMobs();
    bool ok = true;
    for (auto* reg : {&dungeon::registerCategory, &enchantment::registerCategory, &mob::registerCategory, &plant::registerCategory,
                      &villager::registerCategory, &worldgen::registerCategory}) {
        std::string err;
        try {
            if (!reg(err)) {
                ok    = false;
                error += err + "; ";
            }
        } catch (std::exception const& e) {
            ok    = false;
            error += std::string(e.what()) + "; ";
        }
    }
    return ok;
}

void unregisterAll() {
    for (auto const* uid : {kDungeon, kEnchantment, kMob, kPlant, kVillager, kWorldGen}) ::jei::Api::get().removeRecipeCategory(uid);
}

}
