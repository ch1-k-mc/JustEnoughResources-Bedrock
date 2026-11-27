// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <map>
#include <string>
#include <vector>

#include "entry/DungeonEntry.h"

namespace jeresources::registry {

class DungeonRegistry {
public:
    static DungeonRegistry& getInstance();

    static std::map<std::string, std::string> const& categoryToLocalKeyMap();

    void registerDungeonEntry(entry::DungeonEntry entry);
    [[nodiscard]] std::vector<entry::DungeonEntry> const& getDungeons() const { return mEntries; }
    [[nodiscard]] static std::string getNumStacks(entry::DungeonEntry const& entry);
    void clear() { mEntries.clear(); }

private:
    std::vector<entry::DungeonEntry> mEntries;
};

}
