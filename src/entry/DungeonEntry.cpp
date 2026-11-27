// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "entry/DungeonEntry.h"

#include <algorithm>
#include <cmath>

#include "api/util/LootFunctionHelper.h"
#include "registry/DungeonRegistry.h"
#include "util/LootTableHelper.h"

namespace jeresources::entry {

using nlohmann::json;

DungeonEntry::DungeonEntry(std::string name, json const& lootTable) : mName(std::move(name)) {
    float minStacks = 0, maxStacks = 0;
    handleTable(lootTable, minStacks, maxStacks, 0);
    mMinStacks = static_cast<int>(std::floor(minStacks));
    mMaxStacks = static_cast<int>(std::floor(maxStacks));
    std::vector<api::drop::LootDrop> sorted;
    for (auto& d : mDrops) {
        bool dup = std::any_of(sorted.begin(), sorted.end(), [&](auto const& s) { return !(s < d) && !(d < s); });
        if (!dup) sorted.push_back(std::move(d));
    }
    std::stable_sort(sorted.begin(), sorted.end());
    mDrops = std::move(sorted);
}

void DungeonEntry::handleTable(json const& lootTable, float& minStacks, float& maxStacks, int depth) {
    if (depth > 8) return;
    for (auto const& pool : lootTable.value("pools", json::array())) {
        json const rolls = pool.contains("rolls") ? pool["rolls"] : json(1);
        minStacks += static_cast<float>(api::util::getMin(rolls));
        maxStacks += static_cast<float>(api::util::getMax(rolls)) + (pool.contains("bonus_rolls") ? api::util::getMaxFloat(pool["bonus_rolls"]) : 0.0f);

        auto const& entries = pool.value("entries", json::array());
        float totalWeight = 0;
        for (auto const& e : entries) totalWeight += static_cast<float>(e.value("weight", 1));
        if (totalWeight <= 0) continue;

        for (auto const& e : entries) {
            std::string const type = api::util::shortName(e.value("type", std::string()));
            if (type == "item") {
                auto item = util::resolveItem(e.value("name", std::string()));
                if (!item) continue;
                api::drop::LootDrop drop(*item, static_cast<float>(e.value("weight", 1)) / totalWeight);
                for (auto const& f : e.value("functions", json::array())) api::util::applyFunction(f, drop);
                mDrops.push_back(std::move(drop));
            } else if (type == "loot_table") {
                if (auto const* nested = util::LootTableHelper::get().getLootTable(e.value("name", std::string()))) {
                    handleTable(*nested, minStacks, maxStacks, depth + 1);
                }
            }
        }
    }
}

std::string DungeonEntry::getName() const {
    auto const& map = registry::DungeonRegistry::categoryToLocalKeyMap();
    auto        it  = map.find(mName);
    return it == map.end() ? mName : it->second;
}

}
