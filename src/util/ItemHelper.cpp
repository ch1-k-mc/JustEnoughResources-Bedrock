// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "util/ItemHelper.h"

#include <map>

#include "ll/api/service/TargetedBedrock.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/world/item/Item.h"
#include "mc/world/item/ItemStack.h"
#include "mc/world/item/registry/ItemRegistryManager.h"
#include "mc/world/item/registry/ItemRegistryRef.h"

namespace jeresources::util {

namespace {
std::map<std::pair<std::string, int>, std::optional<ResolvedItem>> gCache;
}

std::optional<ResolvedItem> resolveItem(std::string const& name, int aux) {
    auto key = std::make_pair(name, aux);
    if (auto it = gCache.find(key); it != gCache.end()) return it->second;
    auto ci = ll::service::getClientInstance();
    if (!ci) return std::nullopt;
    ItemRegistryRef reg = ci->getItemRegistry();
    int  nameAux = 0;
    auto weak    = reg.lookupByName(nameAux, std::string_view(name));
    Item const* item = weak.get();
    std::optional<ResolvedItem> out;
    if (item) out = ResolvedItem{item->mFullName->getString(), aux != 0 ? aux : nameAux};
    gCache.emplace(key, out);
    return out;
}

std::string itemText(ResolvedItem const& item, int count) {
    if (item.aux == 0) return count > 1 ? item.name + " " + std::to_string(count) : item.name;
    return "{\"Name\":\"" + item.name + "\",\"Count\":" + std::to_string(std::max(count, 1)) + "b,\"Damage\":" + std::to_string(item.aux)
         + "s}";
}

std::string displayName(ResolvedItem const& item) {
    auto ci = ll::service::getClientInstance();
    if (!ci) return item.name;
    ItemRegistryRef                         reg = ci->getItemRegistry();
    ItemRegistryManager::ScopedItemRegistry scoped(reg.mWeakRegistry);
    auto weak = reg.lookupByNameNoAlias(std::string_view(item.name));
    if (!weak) return item.name;
    ItemStack stack;
    stack.reinit(*weak.get(), 1, static_cast<short>(item.aux));
    return stack.getHoverName();
}

}
