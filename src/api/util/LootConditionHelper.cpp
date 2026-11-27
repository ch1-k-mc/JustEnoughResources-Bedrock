// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "api/util/LootConditionHelper.h"

#include "api/util/LootFunctionHelper.h"

namespace jeresources::api::util {

void applyCondition(nlohmann::json const& condition, drop::LootDrop& lootDrop) {
    std::string const name = shortName(condition.value("condition", std::string()));
    if (name == "killed_by_player" || name == "killed_by_player_or_pets") {
        lootDrop.addConditional(conditionals::Conditional::playerKill);
    } else if (name == "random_chance") {
        lootDrop.chance = condition.value("chance", 1.0f);
    } else if (name == "random_chance_with_looting") {
        lootDrop.chance = condition.value("chance", 1.0f) + condition.value("looting_multiplier", 0.0f);
        lootDrop.addConditional(conditionals::Conditional::affectedByLooting);
    }
}

}
