// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "util/EntityPreviewRendering.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

#include <glm/gtc/matrix_transform.hpp>

#include "mc/deps/ecs/gamerefs_entity/GameRefsEntity.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/client/gui/screens/ScreenContext.h"
#include "mc/client/multiplayer/ClientLevel.h"
#include "mc/client/player/LocalPlayer.h"
#include "mc/client/renderer/BaseActorRenderContext.h"
#include "mc/client/renderer/actor/ActorRenderDispatcher.h"
#include "mc/client/renderer/screen/MinecraftUIRenderContext.h"
#include "mc/deps/core/math/Vec2.h"
#include "mc/deps/core/math/Vec3.h"
#include "mc/deps/renderer/Camera.h"
#include "mc/deps/renderer/MatrixStack.h"
#include "mc/deps/vanilla_components/AABBShapeComponent.h"
#include "mc/entity/components/SynchedActorDataComponent.h"
#include "mc/world/actor/Actor.h"
#include "mc/world/actor/ActorDataIDs.h"
#include "mc/world/actor/DataItem.h"
#include "mc/world/actor/DataItem2.h"
#include "mc/world/actor/SynchedActorData.h"
#include "mc/world/actor/ActorDefinitionIdentifier.h"
#include "mc/world/actor/ActorFactory.h"
#include "mc/world/actor/BuiltInActorComponents.h"
#include "mc/world/level/Level.h"

namespace jeresources::util {

namespace {

void setVariant(Actor& actor, int variant) {
    auto&      items = actor.mEntityData->mData->mData->mItemsArray.get();
    auto const id    = static_cast<ushort>(ActorDataIDs::Variant);
    if (items.size() <= id) items.resize(id + 1);
    if (!items[id] || !items[id]->setData(int{variant})) items[id] = DataItem::create(id, int{variant});
}

std::map<std::string, std::optional<OwnerPtr<EntityContext>>> gPreviews;

Actor* previewActor(ClientInstance& client, std::string const& identifier) {
    auto it = gPreviews.find(identifier);
    if (it == gPreviews.end()) {
        auto* level  = client.getLevel();
        auto* player = client.getLocalPlayer();
        if (!level || !player) return nullptr;
        it = gPreviews.emplace(identifier, std::nullopt).first;
        auto owner = level->getActorFactory().clientCreateDisplayActor(ActorDefinitionIdentifier(identifier), player, player->getPosition(), Vec2{0, 0});
        Actor* actor = owner.tryUnwrap<Actor>().as_ptr();
        if (!actor) return nullptr;
        actor->setDimension(player->mDimension);
        actor->mLevel = player->mLevel;
        it->second.emplace(std::move(owner));
    }
    return it->second ? it->second->tryUnwrap<Actor>().as_ptr() : nullptr;
}

}

bool renderEntityPreview(
    MinecraftUIRenderContext& context,
    ClientInstance&           client,
    std::string const&        identifier,
    int                       originX,
    int                       originY,
    float ,
    float ,
    PreviewBox const&         box,
    int                       variant
) {
    Actor* actor = previewActor(client, identifier);
    if (!actor) return false;
    if (variant >= 0 && actor->getVariant() != variant) setVariant(*actor, variant);
    float const kPreviewWidth = box.width, kPreviewHeight = box.height;
    float const kCenterX = box.x + box.width * 0.5f, kCenterY = box.y + box.height * 0.5f;

    Vec2 const  dim = box.collisionWidth > 0 ? Vec2{box.collisionWidth, box.collisionHeight} : Vec2(actor->mBuiltInComponents->mAABBShapeComponent->mBBDim);
    float const w   = std::max(dim.x, 0.3f), h = std::max(dim.y, 0.3f);
    float const scale = std::min({kPreviewWidth * 0.8f / (w * 1.4f), kPreviewHeight * 0.75f / h, 40.0f});

    ScreenContext&         sc = context.mScreenContext;
    BaseActorRenderContext rc(sc, client, client.getMinecraftGame());
    mce::Camera&           camera = sc.camera;
    auto                   ref    = camera.worldMatrixStack->push(false);
    auto&                  m      = camera.worldMatrixStack->getTop()._m.get();
    float const footY = static_cast<float>(originY) + kCenterY + h * scale * 0.5f;
    m = glm::translate(m, glm::vec3(static_cast<float>(originX) + kCenterX, footY, 0.0f));
    m = glm::translate(m, glm::vec3(0.0f, 0.0f, -50.0f));
    m = glm::scale(m, glm::vec3(scale, -scale, scale * 0.05f));
    m = glm::rotate(m, glm::radians(15.0f), glm::vec3(1, 0, 0));
    m = glm::rotate(m, glm::radians(30.0f), glm::vec3(0, 1, 0));
    rc.mEntityRenderDispatcher->render(rc, *actor, Vec3{0, 0, 0}, Vec3{0, 0, 0}, Vec2{0, 0}, true);
    return true;
}

void clearEntityPreviews() { gPreviews.clear(); }

}
