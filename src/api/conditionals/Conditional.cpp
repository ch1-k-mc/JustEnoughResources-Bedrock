// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "api/conditionals/Conditional.h"

#include "util/TranslationHelper.h"

namespace jeresources::api::conditionals {

namespace {
constexpr char const* darkCyan  = "§3";
constexpr char const* darkRed   = "§4";
constexpr char const* purple    = "§5";
constexpr char const* lightGreen = "§a";
constexpr char const* lightCyan = "§b";
constexpr char const* lightRed  = "§c";
}

Conditional const Conditional::magmaCream{"jer.magmaCream.text", darkRed};
Conditional const Conditional::slimeBall{"jer.slimeBall.text", lightGreen};
Conditional const Conditional::rareDrop{"jer.rareDrop.text", purple};
Conditional const Conditional::silkTouch{"jer.worldgen.silkTouch", darkCyan};
Conditional const Conditional::equipmentDrop{"jer.equipmentDrop.text", lightCyan};
Conditional const Conditional::affectedByLooting{"jer.affectedByLooting.text", lightCyan};
Conditional const Conditional::affectedByFortune{"jer.affectedByFortune.text", lightCyan};
Conditional const Conditional::powered{"jer.powered.text", lightCyan};
Conditional const Conditional::burning{"jer.burning.text", lightRed};
Conditional const Conditional::notBurning{"jer.notBurning.text", lightRed};
Conditional const Conditional::playerKill{"jer.playerKill.text", ""};
Conditional const Conditional::notPlayerKill{"jer.notPlayerKill.text", ""};
Conditional const Conditional::killedBy{"jer.killedBy.text", darkRed};
Conditional const Conditional::notKilledBy{"jer.notKilledBy.text", darkRed};

std::string Conditional::toString() const { return colour + util::translate(text); }

}
