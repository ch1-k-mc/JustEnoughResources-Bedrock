// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "registry/MobRegistry.h"

#include "ll/api/mod/NativeMod.h"

#include "util/LootTableHelper.h"

namespace jeresources::registry {

using nlohmann::json;

namespace {

std::string defaultLootTable(json const& definition) {
    auto tableOf = [](json const& comps) { return comps.value("minecraft:loot", json::object()).value("table", std::string()); };
    std::string table = tableOf(definition.value("components", json::object()));
    if (!table.empty()) return table;
    json const groups = definition.value("component_groups", json::object());
    for (auto const& [k, g] : groups.items()) {
        table = tableOf(g);
        if (!table.empty()) return table;
    }
    return {};
}

bool hasFamily(json const& definition) {
    auto check = [](json const& comps) { return comps.contains("minecraft:type_family"); };
    if (check(definition.value("components", json::object()))) return true;
    json const groups = definition.value("component_groups", json::object());
    for (auto const& [k, g] : groups.items()) {
        if (check(g)) return true;
    }
    return false;
}

}

MobRegistry& MobRegistry::getInstance() {
    static MobRegistry instance;
    return instance;
}

void MobRegistry::registerVanillaMobs() {
    auto& loot = util::LootTableHelper::get();
    for (auto const& [identifier, definition] : loot.entities()) {
        if (definition["description"].value("spawn_category", std::string()) == "misc" || !hasFamily(definition)) continue;
        try {
            std::vector<api::drop::LootDrop> drops;
            if (auto const* table = loot.getLootTable(defaultLootTable(definition))) drops = entry::toDrops(*table);
            mEntries.emplace_back(identifier, definition, std::move(drops));
        } catch (std::exception const& e) {
            ll::mod::NativeMod::current()->getLogger().warn("Cannot read the mob: {}: {}", identifier, e.what());
        }
    }
}

}
