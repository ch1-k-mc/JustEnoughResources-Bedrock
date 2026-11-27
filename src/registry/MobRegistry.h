// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <vector>

#include "entry/MobEntry.h"

namespace jeresources::registry {

class MobRegistry {
public:
    static MobRegistry& getInstance();

    void registerVanillaMobs();
    [[nodiscard]] std::vector<entry::MobEntry> const& getMobs() const { return mEntries; }
    void clear() { mEntries.clear(); }

private:
    std::vector<entry::MobEntry> mEntries;
};

}
