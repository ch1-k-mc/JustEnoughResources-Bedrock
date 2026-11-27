// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "registry/DungeonRegistry.h"

#include <algorithm>

#include "util/TranslationHelper.h"

namespace jeresources::registry {

DungeonRegistry& DungeonRegistry::getInstance() {
    static DungeonRegistry instance;
    return instance;
}

std::map<std::string, std::string> const& DungeonRegistry::categoryToLocalKeyMap() {
    static std::map<std::string, std::string> const map = {
        {"chests/abandoned_mineshaft",           "jer.dungeon.abandonedMineshaftChest"},
        {"chests/desert_pyramid",                "jer.dungeon.desertPyramidChest"     },
        {"chests/jungle_temple",                 "jer.dungeon.pyramidJungleChest"     },
        {"chests/igloo_chest",                   "jer.dungeon.iglooChest"             },
        {"chests/stronghold_corridor",           "jer.dungeon.strongholdCorridorChest"},
        {"chests/stronghold_library",            "jer.dungeon.strongholdLibraryChest" },
        {"chests/stronghold_crossing",           "jer.dungeon.strongholdCrossingChest"},
        {"chests/village_blacksmith",            "jer.dungeon.villageBlacksmithChest" },
        {"chests/spawn_bonus_chest",             "jer.dungeon.spawnBonusChest"        },
        {"chests/simple_dungeon",                "jer.dungeon.simpleDungeonChest"     },
        {"chests/nether_bridge",                 "jer.dungeon.netherBridgeChest"      },
        {"chests/end_city_treasure",             "jer.dungeon.endCityTreasureChest"   },
        {"chests/woodland_mansion",              "jer.dungeon.woodlandMansion"        },
        {"chests/village/village_weaponsmith",   "jer.dungeon.village_weaponsmith"    },
        {"chests/village/village_toolsmith",     "jer.dungeon.village_toolsmith"      },
        {"chests/village/village_armorer",       "jer.dungeon.village_armorer"        },
        {"chests/village/village_cartographer",  "jer.dungeon.village_cartographer"   },
        {"chests/village/village_mason",         "jer.dungeon.village_mason"          },
        {"chests/village/village_shepherd",      "jer.dungeon.village_shepherd"       },
        {"chests/village/village_butcher",       "jer.dungeon.village_butcher"        },
        {"chests/village/village_fletcher",      "jer.dungeon.village_fletcher"       },
        {"chests/village/village_fisher",        "jer.dungeon.village_fisher"         },
        {"chests/village/village_tannery",       "jer.dungeon.village_tannery"        },
        {"chests/village/village_temple",        "jer.dungeon.village_temple"         },
        {"chests/village/village_desert_house",  "jer.dungeon.village_desert_house"   },
        {"chests/village/village_plains_house",  "jer.dungeon.village_plains_house"   },
        {"chests/village/village_taiga_house",   "jer.dungeon.village_taiga_house"    },
        {"chests/village/village_snowy_house",   "jer.dungeon.village_snowy_house"    },
        {"chests/village/village_savanna_house", "jer.dungeon.village_savanna_house"  },
        {"chests/underwater_ruin_small",         "jer.dungeon.underwater_ruin_small"  },
        {"chests/underwater_ruin_big",           "jer.dungeon.underwater_ruin_big"    },
        {"chests/pillager_outpost",              "jer.dungeon.pillager_outpost"       },
        {"chests/bastion_treasure",              "jer.dungeon.bastion_treasure"       },
        {"chests/bastion_other",                 "jer.dungeon.bastion_other"          },
        {"chests/bastion_bridge",                "jer.dungeon.bastion_bridge"         },
        {"chests/bastion_hoglin_stable",         "jer.dungeon.bastion_hoglin_stable"  },
        {"chests/ruined_portal",                 "jer.dungeon.ruined_portal"          },
        {"chests/ancient_city",                  "jer.dungeon.ancient_city"           },
        {"chests/ancient_city_ice_box",          "jer.dungeon.ancient_city_ice_box"   },
        {"chests/buriedtreasure",                "jer.dungeon.buried_treasure"        },
        {"chests/shipwrecksupply",               "jer.dungeon.shipwreck_supply"       },
        {"chests/shipwrecktreasure",             "jer.dungeon.shipwreck_treasure"     },
    };
    return map;
}

void DungeonRegistry::registerDungeonEntry(entry::DungeonEntry entry) {
    std::string const name = entry.getName();
    if (std::any_of(mEntries.begin(), mEntries.end(), [&](auto const& e) { return e.getName() == name; })) return;
    mEntries.push_back(std::move(entry));
}

std::string DungeonRegistry::getNumStacks(entry::DungeonEntry const& entry) {
    int const max = entry.getMaxStacks();
    int const min = entry.getMinStacks();
    if (min == max) return util::translateAndFormat("jer.stacks", {std::to_string(max)});
    return util::translateAndFormat("jer.stacks", {std::to_string(min) + " - " + std::to_string(max)});
}

}
