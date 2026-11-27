// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <string>

class ClientInstance;
class MinecraftUIRenderContext;

namespace jeresources::util {

struct PreviewBox {
    float x = 8, y = 44, width = 57, height = 73;
    float collisionWidth = 0, collisionHeight = 0;
};

bool renderEntityPreview(
    MinecraftUIRenderContext& context,
    ClientInstance&           client,
    std::string const&        identifier,
    int                       originX,
    int                       originY,
    float                     mouseX,
    float                     mouseY,
    PreviewBox const&         box     = {},
    int                       variant = -1
);

void clearEntityPreviews();

}
