// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "mod/JustEnoughResources.h"

#include "ll/api/event/EventBus.h"
#include "ll/api/event/client/ClientExitLevelEvent.h"
#include "ll/api/event/client/ClientJoinLevelEvent.h"
#include "ll/api/mod/RegisterHelper.h"

#include "config/Settings.h"
#include "jei/JEIConfig.h"
#include "registry/DungeonRegistry.h"
#include "registry/MobRegistry.h"
#include "util/EntityPreviewRendering.h"
#include "util/TranslationHelper.h"

namespace just_enough_resources {

namespace {
ll::event::ListenerPtr gJoin;
ll::event::ListenerPtr gExit;
}

JustEnoughResources& JustEnoughResources::getInstance() {
    static JustEnoughResources instance;
    return instance;
}

bool JustEnoughResources::load() { return true; }

bool JustEnoughResources::enable() {
    auto const assets = getSelf().getModDir() / "assets";
    jeresources::util::setLangDir(assets / "lang");
    jeresources::jei::setTextureDir(assets / "textures" / "gui");
    jeresources::config::Settings::get().load(getSelf().getModDir() / "config" / "jeresources.json");

    gJoin = ll::event::EventBus::getInstance().emplaceListener<ll::event::ClientJoinLevelEvent>([](ll::event::ClientJoinLevelEvent&) {
        auto&       log = JustEnoughResources::getInstance().getSelf().getLogger();
        std::string error;
        bool const ok = jeresources::jei::registerAll(error);
        jeresources::config::Settings::get().applyHiddenCategories();
        if (ok) {
            log.info(
                "Registered the JEI categories ({} dungeons, {} mobs)",
                jeresources::registry::DungeonRegistry::getInstance().getDungeons().size(),
                jeresources::registry::MobRegistry::getInstance().getMobs().size()
            );
        } else {
            log.warn("Cannot register with JEI: {}", error);
        }
    });
    gExit = ll::event::EventBus::getInstance().emplaceListener<ll::event::ClientExitLevelEvent>([](ll::event::ClientExitLevelEvent&) {
        jeresources::util::clearEntityPreviews();
    });
    return true;
}

bool JustEnoughResources::disable() {
    if (gJoin) ll::event::EventBus::getInstance().removeListener(gJoin);
    if (gExit) ll::event::EventBus::getInstance().removeListener(gExit);
    gJoin.reset();
    gExit.reset();
    jeresources::util::clearEntityPreviews();
    jeresources::jei::unregisterAll();
    return true;
}

}

LL_REGISTER_MOD(just_enough_resources::JustEnoughResources, just_enough_resources::JustEnoughResources::getInstance());
