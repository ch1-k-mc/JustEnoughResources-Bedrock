// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace jeresources::config {

struct Settings {
    int                      itemsPerRow    = 4;
    int                      itemsPerColumn = 4;
    bool                     useDIYdata     = true;
    std::vector<std::string> excludedEnchants{"flimflam", "soulBound"};
    std::vector<std::string> hiddenCategories;
    bool                     showDevData                 = false;
    bool                     disableLootManagerReloading = false;
    std::vector<int>         excludedDimensions{-11};

    static Settings& get();
    void load(std::filesystem::path const& file);
    void applyHiddenCategories() const;
};

}
