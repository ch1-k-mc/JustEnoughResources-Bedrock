// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "entry/MobEntry.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <set>

#include "api/util/LootConditionHelper.h"
#include "api/util/LootFunctionHelper.h"
#include "util/LootTableHelper.h"
#include "util/TranslationHelper.h"

namespace jeresources::entry {

using nlohmann::json;

LightLevel const LightLevel::any{-1, true};
LightLevel const LightLevel::bat{4, false};
LightLevel const LightLevel::hostile{8, false};
LightLevel const LightLevel::blaze{12, false};

std::string LightLevel::toString() const {
    std::string const base = util::translate("jer.lightLevel");
    if (level < 0) return base + ": " + util::translate("jer.any");
    return base + ": " + util::translateAndFormat(above ? "jer.lightLevel.above" : "jer.lightLevel.below", {std::to_string(level)});
}

std::string ExperienceRange::getExpString() const {
    if (max == min) return std::to_string(min);
    return std::to_string(min) + " - " + std::to_string(max);
}

namespace {

std::string idName(std::string const& identifier) {
    auto colon = identifier.find(':');
    return colon == std::string::npos ? identifier : identifier.substr(colon + 1);
}

std::set<std::string> families(json const& definition) {
    std::set<std::string> out;
    auto collect = [&](json const& comps) {
        auto const& f = comps.value("minecraft:type_family", json::object()).value("family", json::array());
        for (auto const& x : f) {
            if (x.is_string()) out.insert(x.get<std::string>());
        }
    };
    collect(definition.value("components", json::object()));
    json const groups = definition.value("component_groups", json::object());
    for (auto const& [k, g] : groups.items()) collect(g);
    return out;
}

LightLevel lightLevelOf(std::string const& id, std::set<std::string> const& family) {
    static std::set<std::string> const notNatural{"vex", "guardian", "elder_guardian", "pillager", "vindicator", "evocation_illager", "ravager"};
    std::string const name = idName(id);
    if (notNatural.contains(name)) return LightLevel::any;
    if (name == "blaze") return LightLevel::blaze;
    if (name == "ghast" || name == "shulker" || name == "ender_dragon") return LightLevel::any;
    if (family.contains("monster") || name == "slime" || name == "magma_cube" || name == "phantom") return LightLevel::hostile;
    if (name == "bat") return LightLevel::bat;
    return LightLevel::any;
}

ExperienceRange experienceOf(std::string const& id, json const& definition) {
    std::string const name = idName(id);
    if (name == "ender_dragon") return {500, 12000};
    if (name == "slime" || name == "magma_cube") return {1, 4};
    json reward;
    auto find = [&](json const& comps) {
        if (comps.contains("minecraft:experience_reward")) reward = comps["minecraft:experience_reward"].value("on_death", json());
    };
    find(definition.value("components", json::object()));
    if (reward.is_null()) {
        json const groups = definition.value("component_groups", json::object());
        for (auto const& [k, g] : groups.items()) {
            if (reward.is_null()) find(g);
        }
    }
    if (reward.is_number()) return {reward.get<int>(), reward.get<int>()};
    if (!reward.is_string()) return {0, 0};
    std::string expr = reward.get<std::string>();
    if (auto q = expr.find('?'); q != std::string::npos) {
        auto colon = expr.rfind(':');
        expr       = expr.substr(q + 1, colon != std::string::npos && colon > q ? colon - q - 1 : std::string::npos);
    }
    static std::regex const random(R"(^\s*Math\.Random\((\d+)\s*,\s*(\d+)\)\s*$)", std::regex::icase);
    static std::regex const baby(R"(query\.is_baby\s*\?\s*\d+\s*:\s*(\d+))");
    static std::regex const leading(R"(^\s*(\d+))");
    std::smatch m;
    if (std::regex_match(expr, m, random)) return {std::stoi(m[1]), std::stoi(m[2])};
    if (std::regex_search(expr, m, baby)) return {std::stoi(m[1]), std::stoi(m[1])};
    if (std::regex_search(expr, m, leading)) return {std::stoi(m[1]), std::stoi(m[1])};
    return {0, 0};
}

}

std::vector<api::drop::LootDrop> toDrops(json const& lootTable, int depth) {
    std::vector<api::drop::LootDrop> drops;
    if (depth > 8) return drops;
    for (auto const& pool : lootTable.value("pools", json::array())) {
        auto const& entries     = pool.value("entries", json::array());
        float       totalWeight = 0;
        for (auto const& e : entries) totalWeight += static_cast<float>(e.value("weight", 1));
        if (totalWeight <= 0) continue;
        for (auto const& e : entries) {
            std::string const type = api::util::shortName(e.value("type", std::string()));
            if (type == "item") {
                auto item = util::resolveItem(e.value("name", std::string()));
                if (!item) continue;
                api::drop::LootDrop drop(*item, static_cast<float>(e.value("weight", 1)) / totalWeight);
                for (auto const& f : e.value("functions", json::array())) api::util::applyFunction(f, drop);
                for (auto const& c : e.value("conditions", json::array())) api::util::applyCondition(c, drop);
                for (auto const& c : pool.value("conditions", json::array())) api::util::applyCondition(c, drop);
                drops.push_back(std::move(drop));
            } else if (type == "loot_table") {
                if (auto const* nested = util::LootTableHelper::get().getLootTable(e.value("name", std::string()))) {
                    auto more = toDrops(*nested, depth + 1);
                    for (auto& d : more) drops.push_back(std::move(d));
                }
            }
        }
    }
    return drops;
}

MobEntry::MobEntry(std::string identifier, json const& definition, std::vector<api::drop::LootDrop> drops)
: mIdentifier(std::move(identifier)),
  mDrops(std::move(drops)) {
    mLightLevel = lightLevelOf(mIdentifier, families(definition));
    mExperience = experienceOf(mIdentifier, definition);
    mSpawnEgg   = util::resolveItem(mIdentifier + "_spawn_egg");
    auto box = [&](json const& comps) {
        if (collisionWidth > 0 || !comps.contains("minecraft:collision_box")) return;
        json const c    = comps["minecraft:collision_box"];
        collisionWidth  = c.value("width", 0.0f);
        collisionHeight = c.value("height", 0.0f);
    };
    box(definition.value("components", json::object()));
    json const groups = definition.value("component_groups", json::object());
    for (auto const& [k, g] : groups.items()) box(g);
}

std::string MobEntry::getMobName() const {
    std::string name = util::gameTranslate("entity." + idName(mIdentifier) + ".name");
    if (!name.empty() && std::islower(static_cast<unsigned char>(name[0]))) name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
    return name;
}

}
