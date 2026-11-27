// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "api/drop/LootDrop.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace jeresources::api::drop {

LootDrop::LootDrop(util::ResolvedItem item_, float chance_, int fortuneLevel_)
: item(std::move(item_)),
  minDrop(static_cast<int>(std::floor(chance_))),
  maxDrop(static_cast<int>(std::ceil(chance_))),
  chance(chance_),
  fortuneLevel(fortuneLevel_),
  mSortName(util::displayName(item)) {}

float LootDrop::getSortIndex() const { return std::min(chance, 1.0f) * static_cast<float>(minDrop + maxDrop); }

std::string LootDrop::formatChance() const {
    float const percent = chance * 100;
    char        buf[32];
    if (percent < 10) std::snprintf(buf, sizeof(buf), "%.1f", percent);
    else std::snprintf(buf, sizeof(buf), "%2d", static_cast<int>(percent));
    return buf;
}

std::string LootDrop::toString() const {
    std::string const dropChance = chance < 1.0f ? " (" + formatChance() + "%)" : "";
    if (minDrop == maxDrop) return std::to_string(minDrop) + dropChance;
    return std::to_string(minDrop) + "-" + std::to_string(maxDrop) + dropChance;
}

std::vector<std::string> LootDrop::getTooltipText() const {
    std::vector<std::string> out;
    for (auto const& c : mConditionals) out.push_back(c.toString());
    return out;
}

bool LootDrop::operator<(LootDrop const& o) const {
    if (item.name == o.item.name) return o.fortuneLevel < fortuneLevel;
    float const a = getSortIndex(), b = o.getSortIndex();
    if (a != b) return a > b;
    return mSortName < o.mSortName;
}

}
