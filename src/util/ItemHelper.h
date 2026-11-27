// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <optional>
#include <string>

namespace jeresources::util {

struct ResolvedItem {
    std::string name;
    int         aux = 0;
};

std::optional<ResolvedItem> resolveItem(std::string const& name, int aux = 0);

std::string itemText(ResolvedItem const& item, int count = 1);

std::string displayName(ResolvedItem const& item);

}
