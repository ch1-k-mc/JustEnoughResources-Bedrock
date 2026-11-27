// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <string>

namespace jeresources::api::conditionals {

struct Conditional {
    std::string text;
    std::string colour;

    [[nodiscard]] std::string toString() const;
    bool operator<(Conditional const& o) const { return text < o.text; }
    bool operator==(Conditional const& o) const { return text == o.text; }

    static Conditional const magmaCream, slimeBall, rareDrop, silkTouch, equipmentDrop, affectedByLooting, affectedByFortune, powered,
        burning, notBurning, playerKill, notPlayerKill, killedBy, notKilledBy;
};

}
