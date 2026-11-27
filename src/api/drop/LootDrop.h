// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <set>
#include <string>
#include <vector>

#include "api/conditionals/Conditional.h"
#include "util/ItemHelper.h"

namespace jeresources::api::drop {

class LootDrop {
public:
    LootDrop(util::ResolvedItem item, float chance, int fortuneLevel = 0);

    util::ResolvedItem item;
    int                minDrop = 0, maxDrop = 0;
    float              chance  = 1.0f;
    int                fortuneLevel = 0;
    bool               enchanted    = false;

    void addConditional(conditionals::Conditional const& c) { mConditionals.insert(c); }
    [[nodiscard]] bool isAffectedBy(conditionals::Conditional const& c) const { return mConditionals.contains(c); }
    [[nodiscard]] std::vector<std::string> getTooltipText() const;

    [[nodiscard]] std::string toString() const;
    [[nodiscard]] std::string formatChance() const;
    [[nodiscard]] float getSortIndex() const;

    bool operator<(LootDrop const& o) const;

private:
    std::set<conditionals::Conditional> mConditionals;
    std::string                          mSortName;
};

}
