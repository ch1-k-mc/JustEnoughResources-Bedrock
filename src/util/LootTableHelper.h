// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

namespace jeresources::util {

std::filesystem::path gameDataDir();

std::vector<std::pair<std::string, std::string>> readBrarchive(std::filesystem::path const& file);

class LootTableHelper {
public:
    static LootTableHelper& get();

    void reload();
    [[nodiscard]] std::map<std::string, nlohmann::json> const& tables() const { return mTables; }
    [[nodiscard]] nlohmann::json const* getLootTable(std::string name) const;
    [[nodiscard]] std::vector<std::string> getAllChestLootTables() const;
    [[nodiscard]] std::map<std::string, nlohmann::json> const& entities() const { return mEntities; }

private:
    std::map<std::string, nlohmann::json> mTables;
    std::map<std::string, nlohmann::json> mEntities;
};

}
