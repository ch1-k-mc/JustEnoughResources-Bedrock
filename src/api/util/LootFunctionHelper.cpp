// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "api/util/LootFunctionHelper.h"

#include <cmath>

namespace jeresources::api::util {

using nlohmann::json;

std::string shortName(std::string name) {
    if (name.starts_with("minecraft:")) name = name.substr(10);
    return name;
}

int getMin(json const& range) {
    if (range.is_number()) return static_cast<int>(std::floor(range.get<double>()));
    if (range.is_object()) return static_cast<int>(std::floor(range.value("min", 0.0)));
    return 0;
}

int getMax(json const& range) {
    if (range.is_number()) return static_cast<int>(std::floor(range.get<double>()));
    if (range.is_object()) return static_cast<int>(std::floor(range.value("max", range.value("min", 0.0))));
    return 0;
}

float getMaxFloat(json const& range) {
    if (range.is_number()) return range.get<float>();
    if (range.is_object()) return static_cast<float>(std::floor(range.value("max", 0.0)));
    return 0.0f;
}

void applyFunction(json const& function, drop::LootDrop& lootDrop) {
    std::string const name = shortName(function.value("function", std::string()));
    if (name == "set_count") {
        auto const& count = function.contains("count") ? function["count"] : json(1);
        lootDrop.minDrop  = std::max(getMin(count), 0);
        lootDrop.maxDrop  = getMax(count);
    } else if (name == "enchant_randomly" || name == "enchant_with_levels" || name == "enchant_random_gear" || name == "enchant_book_for_trading") {
        lootDrop.enchanted = true;
    } else if (name == "looting_enchant") {
        lootDrop.addConditional(conditionals::Conditional::affectedByLooting);
    } else if (name == "set_data") {
        if (function.contains("data") && function["data"].is_number()) lootDrop.item.aux = function["data"].get<int>();
    }
}

}
