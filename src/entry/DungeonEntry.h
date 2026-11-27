// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <set>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

#include "api/drop/LootDrop.h"

namespace jeresources::entry {

class DungeonEntry {
public:
    DungeonEntry(std::string name, nlohmann::json const& lootTable);

    [[nodiscard]] std::string getName() const;
    [[nodiscard]] std::string const& getTableName() const { return mName; }
    [[nodiscard]] int getMaxStacks() const { return mMaxStacks; }
    [[nodiscard]] int getMinStacks() const { return mMinStacks; }
    [[nodiscard]] std::vector<api::drop::LootDrop> const& getDrops() const { return mDrops; }

private:
    void handleTable(nlohmann::json const& lootTable, float& minStacks, float& maxStacks, int depth);

    std::string                       mName;
    std::vector<api::drop::LootDrop>  mDrops;
    int                               mMinStacks = 0, mMaxStacks = 0;
};

}
