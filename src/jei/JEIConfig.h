// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <filesystem>
#include <string>

namespace jeresources::jei {

inline constexpr char const* kDungeon = "jeresources:dungeon";
inline constexpr char const* kMob     = "jeresources:mob";
inline constexpr char const* kPlant       = "jeresources:plant";
inline constexpr char const* kEnchantment = "jeresources:enchantment";
inline constexpr char const* kVillager    = "jeresources:villager";
inline constexpr char const* kWorldGen    = "jeresources:worldgen";

void setTextureDir(std::filesystem::path dir);
std::string texturePath(char const* file);

bool registerAll(std::string& error);
void unregisterAll();

bool hasClip();

}
