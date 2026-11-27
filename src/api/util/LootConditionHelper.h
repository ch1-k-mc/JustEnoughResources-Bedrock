// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include "nlohmann/json.hpp"

#include "api/drop/LootDrop.h"

namespace jeresources::api::util {

void applyCondition(nlohmann::json const& condition, drop::LootDrop& lootDrop);

}
