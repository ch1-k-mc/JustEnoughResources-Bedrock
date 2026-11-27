// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

#include "api/drop/LootDrop.h"

namespace jeresources::entry {

struct LightLevel {
    int  level = -1;
    bool above = true;
    [[nodiscard]] std::string toString() const;

    static LightLevel const any, bat, hostile, blaze;
};

struct ExperienceRange {
    int min = 0, max = 0;
    [[nodiscard]] std::string getExpString() const;
};

class MobEntry {
public:
    MobEntry(std::string identifier, nlohmann::json const& definition, std::vector<api::drop::LootDrop> drops);

    [[nodiscard]] std::string const& getIdentifier() const { return mIdentifier; }
    [[nodiscard]] std::string getMobName() const;
    [[nodiscard]] std::vector<api::drop::LootDrop> const& getDrops() const { return mDrops; }
    [[nodiscard]] LightLevel const&      getLightLevel() const { return mLightLevel; }
    [[nodiscard]] std::string            getExp() const { return mExperience.getExpString(); }
    [[nodiscard]] std::optional<util::ResolvedItem> const& getSpawnEgg() const { return mSpawnEgg; }
    float collisionWidth = 0, collisionHeight = 0;

private:
    std::string                         mIdentifier;
    std::vector<api::drop::LootDrop>    mDrops;
    LightLevel                          mLightLevel;
    ExperienceRange                     mExperience;
    std::optional<util::ResolvedItem>   mSpawnEgg;
};

std::vector<api::drop::LootDrop> toDrops(nlohmann::json const& lootTable, int depth = 0);

}
