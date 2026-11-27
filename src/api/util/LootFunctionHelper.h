// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include "nlohmann/json.hpp"

#include "api/drop/LootDrop.h"

namespace jeresources::api::util {

void applyFunction(nlohmann::json const& function, drop::LootDrop& lootDrop);

int   getMin(nlohmann::json const& range);
int   getMax(nlohmann::json const& range);
float getMaxFloat(nlohmann::json const& range);

std::string shortName(std::string name);

}
