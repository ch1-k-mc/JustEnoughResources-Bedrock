// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "config/Settings.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "nlohmann/json.hpp"

#include "jei/JeiApi.h"

namespace jeresources::config {

using nlohmann::json;

Settings& Settings::get() {
    static Settings instance;
    return instance;
}

void Settings::load(std::filesystem::path const& file) {
    std::ifstream in(file, std::ios::binary);
    if (in) {
        std::stringstream ss;
        ss << in.rdbuf();
        auto j = json::parse(ss.str(), nullptr, false, true);
        if (j.is_object()) {
            itemsPerRow                 = j.value("itemsPerRow", itemsPerRow);
            itemsPerColumn              = j.value("itemsPerColumn", itemsPerColumn);
            useDIYdata                  = j.value("diyData", useDIYdata);
            excludedEnchants            = j.value("enchantsBlacklist", excludedEnchants);
            hiddenCategories            = j.value("hiddenTabs", hiddenCategories);
            showDevData                 = j.value("showDevData", showDevData);
            disableLootManagerReloading = j.value("disableLootManagerReloading", disableLootManagerReloading);
            excludedDimensions          = j.value("dimensionsBlacklist", excludedDimensions);
            return;
        }
    }
    json out = {
        {"itemsPerRow",                 itemsPerRow                },
        {"itemsPerColumn",              itemsPerColumn             },
        {"diyData",                     useDIYdata                 },
        {"enchantsBlacklist",           excludedEnchants           },
        {"hiddenTabs",                  hiddenCategories           },
        {"showDevData",                 showDevData                },
        {"disableLootManagerReloading", disableLootManagerReloading},
        {"dimensionsBlacklist",         excludedDimensions         }
    };
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    std::ofstream(file, std::ios::binary) << out.dump(4);
}

void Settings::applyHiddenCategories() const {
    auto& jei = ::jei::Api::get();
    for (auto const* name : {"dungeon", "enchantment", "mob", "villager", "worldgen", "plant"}) {
        bool const hidden = std::find(hiddenCategories.begin(), hiddenCategories.end(), name) != hiddenCategories.end();
        jei.setCategoryHidden(std::string("jeresources:") + name, hidden);
    }
}

}
