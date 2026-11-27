// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "jei/villager/VillagerCategory.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <optional>
#include <regex>
#include <vector>

#include "nlohmann/json.hpp"

#include "jei/JeiApi.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/client/renderer/screen/MinecraftUIRenderContext.h"

#include "jei/JEIConfig.h"
#include "util/EntityPreviewRendering.h"
#include "util/ItemHelper.h"
#include "util/LootTableHelper.h"
#include "util/TranslationHelper.h"

namespace jeresources::jei::villager {

namespace {

using nlohmann::json;

constexpr int      kXFirstItem = 95, kXItemDistance = 18, kXItemResult = 150, kYItemDistance = 22;
constexpr int      kPadding = 5, kBgW = 163, kBgH = 120;
constexpr unsigned kTextColor = 0xFF000000u;

struct Trade {
    std::vector<std::string> costA, costB, result;
};

struct VillagerEntry {
    std::string                     id;
    std::string                     entity;
    int                             variant = -1;
    std::string                     displayName;
    std::vector<std::string>        pois;
    std::vector<std::vector<Trade>> levels;
    bool                            hasLevels = true;
};

std::map<std::string, VillagerEntry> gEntries;

std::vector<std::string> itemsOf(json const& want) {
    std::vector<std::string> out;
    if (want.contains("choice")) {
        for (auto const& c : want["choice"]) {
            auto more = itemsOf(c);
            out.insert(out.end(), more.begin(), more.end());
        }
        return out;
    }
    std::string name = want.value("item", std::string());
    if (name.empty()) return out;
    int                     aux = 0;
    static std::regex const withData(R"(^(.+:[^:]+):(\d+)$)");
    std::smatch             m;
    if (std::regex_match(name, m, withData)) {
        aux  = std::stoi(m[2]);
        name = m[1];
    }
    auto const& q     = want.contains("quantity") ? want["quantity"] : json(1);
    int const   count = q.is_number() ? q.get<int>() : q.value("min", 1);
    if (auto item = util::resolveItem(name, aux)) out.push_back(util::itemText(*item, std::max(count, 1)));
    return out;
}

std::vector<Trade> tradesOf(json const& tier) {
    std::vector<Trade> out;
    auto add = [&](json const& trades) {
        for (auto const& t : trades) {
            Trade trade;
            auto const& wants = t.value("wants", json::array());
            if (wants.size() > 0) trade.costA = itemsOf(wants[0]);
            if (wants.size() > 1) trade.costB = itemsOf(wants[1]);
            for (auto const& g : t.value("gives", json::array())) {
                auto more = itemsOf(g);
                trade.result.insert(trade.result.end(), more.begin(), more.end());
            }
            if (!trade.costA.empty() && !trade.result.empty()) out.push_back(std::move(trade));
        }
    };
    if (tier.contains("groups")) {
        for (auto const& g : tier["groups"]) add(g.value("trades", json::array()));
    }
    add(tier.value("trades", json::array()));
    return out;
}

json decodeMcbTrades(std::string const& b) {
    size_t p    = 8;
    bool   bad  = false;
    auto   need = [&](size_t n) {
        if (p + n > b.size()) bad = true;
        return !bad;
    };
    auto u8 = [&]() -> uint32_t { return need(1) ? static_cast<unsigned char>(b[p++]) : 0; };
    auto u32 = [&]() -> uint32_t {
        if (!need(4)) return 0;
        uint32_t v = 0;
        std::memcpy(&v, b.data() + p, 4);
        p += 4;
        return v;
    };
    auto str = [&]() -> std::string {
        uint32_t n = u8();
        if (!need(n)) return {};
        std::string s = b.substr(p, n);
        p += n;
        return s;
    };
    auto alt = [&]() {
        uint32_t qmin = u32(), qmax = u32();
        std::string name = str();
        u8();
        u8();
        u32();
        u32();
        u32();
        return json{{"item", name}, {"quantity", {{"min", qmin}, {"max", qmax}}}};
    };
    auto item = [&]() {
        uint32_t n = u8();
        json     alts = json::array();
        for (uint32_t i = 0; i < n && !bad; ++i) alts.push_back(alt());
        return n == 1 ? alts[0] : json{{"choice", alts}};
    };
    if (b.size() < 8 || b.compare(0, 4, "\x7fMCB") != 0) return nullptr;
    u32();
    if (str() != "tiers") return nullptr;
    json tiers = json::array();
    for (uint32_t t = u8(); t > 0 && !bad; --t) {
        json groups = json::array();
        for (uint32_t g = u8(); g > 0 && !bad; --g) {
            json group  = {{"num_to_select", u32()}};
            json trades = json::array();
            for (uint32_t n = u8(); n > 0 && !bad; --n) {
                json wants = json::array(), gives = json::array();
                for (uint32_t w = u8(); w > 0 && !bad; --w) wants.push_back(item());
                for (uint32_t v = u8(); v > 0 && !bad; --v) gives.push_back(item());
                json trade = {{"wants", wants}, {"gives", gives}, {"trader_exp", u32()}, {"max_uses", u32()}, {"reward_exp", u8() != 0}};
                u32();
                trades.push_back(std::move(trade));
            }
            group["trades"] = std::move(trades);
            groups.push_back(std::move(group));
        }
        u32();
        tiers.push_back({{"groups", groups}});
    }
    if (bad || p != b.size()) return nullptr;
    return {{"tiers", tiers}};
}

std::map<std::string, json> economyTrades() {
    std::map<std::string, json> out;
    std::vector<std::filesystem::path> packs;
    std::error_code                    ec;
    static std::regex const            versioned(R"(vanilla_(\d+)\.(\d+)(?:\.(\d+))?)");
    std::vector<std::pair<std::vector<int>, std::filesystem::path>> ordered;
    for (auto const& e : std::filesystem::directory_iterator(util::gameDataDir() / "behavior_packs", ec)) {
        auto        name = e.path().filename().string();
        std::smatch m;
        if (name == "vanilla") ordered.push_back({{0}, e.path()});
        else if (std::regex_match(name, m, versioned)) ordered.push_back({{std::stoi(m[1]), std::stoi(m[2]), m[3].matched ? std::stoi(m[3]) : 0}, e.path()});
    }
    std::sort(ordered.begin(), ordered.end());
    for (auto const& [v, pack] : ordered) {
        for (auto& [name, body] : util::readBrarchive(pack / "__brarchive" / "trading" / "economy_trades.brarchive")) {
            auto j = body.starts_with("\x7fMCB") ? decodeMcbTrades(body) : json::parse(body, nullptr, false, true);
            if (j.is_object()) out["trading/economy_trades/" + name] = std::move(j);
        }
    }
    return out;
}

size_t charLength(unsigned char c) { return c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }

std::vector<std::string> wrap(jei_draw_api const* api, std::string const& text, int width) {
    std::vector<std::string> lines;
    std::string              line;
    size_t                   lastSpace = std::string::npos;
    for (size_t i = 0; i < text.size();) {
        size_t const n = charLength(static_cast<unsigned char>(text[i]));
        std::string  next = line + text.substr(i, n);
        if (!line.empty() && api->textWidth(api->handle, next.c_str()) > width) {
            if (lastSpace != std::string::npos) {
                lines.push_back(line.substr(0, lastSpace));
                line = line.substr(lastSpace + 1);
            } else {
                lines.push_back(line);
                line.clear();
            }
            lastSpace = std::string::npos;
            continue;
        }
        if (text[i] == ' ') lastSpace = line.size();
        line = std::move(next);
        i += n;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

void onDraw(void*, char const*, char const* data, jei_draw_api const* api, int mouseX, int mouseY) {
    if (!api) return;
    std::string const bg = texturePath("villager.png");
    api->image(api->handle, bg.c_str(), kPadding, kPadding, kBgW, kBgH, 0.0f, 0.0f, kBgW / 256.0f, kBgH / 256.0f);
    auto it = gEntries.find(data ? data : "");
    if (it == gEntries.end()) return;
    auto const& e = it->second;
    util::renderEntityPreview(
        *static_cast<MinecraftUIRenderContext*>(api->uiRenderContext),
        *static_cast<ClientInstance*>(api->clientInstance),
        e.entity,
        api->originX,
        api->originY,
        static_cast<float>(mouseX),
        static_cast<float>(mouseY),
        {7, 43, 59, 79},
        e.variant
    );
    int const levels = static_cast<int>(e.levels.size());
    int const y0     = kYItemDistance * (6 - levels) / 2;
    auto      part   = [&](int x, int y, int u, int v, int w, int h) {
        api->image(api->handle, bg.c_str(), x, y, w, h, u / 256.0f, v / 256.0f, (u + w) / 256.0f, (v + h) / 256.0f);
    };
    for (int i = 0; i < levels; ++i) {
        int const y = y0 + i * kYItemDistance;
        part(130, y, 0, 120, 20, 20);
        part(kXFirstItem, y, 22, 120, 18, 18);
        part(kXFirstItem + kXItemDistance, y, 22, 120, 18, 18);
        part(kXItemResult, y, 22, 120, 18, 18);
        if (e.hasLevels) api->text(api->handle, ("lv. " + std::to_string(i + 1)).c_str(), 72, y + 6, kTextColor, false);
    }
    if (!e.pois.empty()) part(49, 18, 22, 120, 18, 18);
    api->text(api->handle, e.displayName.c_str(), 5, 5, kTextColor, false);
    if (!e.pois.empty()) {
        int y = 18;
        for (auto const& line : wrap(api, util::translate("jer.villager.poi"), 45)) {
            api->text(api->handle, line.c_str(), 5, y, kTextColor, false);
            y += 10;
        }
    }
}

}

bool registerCategory(std::string& error) {
    auto& jei      = ::jei::Api::get();
    json  category = {
        {"uid",         kVillager                                                                                                   },
        {"title",       util::translate("jer.villager.title")                                                                       },
        {"width",       kBgW + kPadding * 2                                                                                         },
        {"height",      kBgH + kPadding * 2                                                                                         },
        {"icon",        "minecraft:emerald"                                                                                         },
        {"iconTexture", {{"path", texturePath("tabs.png")}, {"u0", 0.0}, {"v0", 0.0}, {"u1", 16 / 256.0}, {"v1", 16 / 256.0}}}
    };
    if (!jei.registerRecipeCategory(category.dump())) {
        error = "failed to register the villager category: " + jei.lastError();
        return false;
    }
    jei_category_callbacks cb{};
    cb.draw = &onDraw;
    jei.setCategoryCallbacks(kVillager, &cb, nullptr);

    auto const tables = economyTrades();
    auto const& loot  = util::LootTableHelper::get();
    gEntries.clear();

    std::map<std::string, std::vector<std::string>> jobSites;
    for (auto& [name, body] : util::readBrarchive(util::gameDataDir() / "behavior_packs" / "experimental_poi" / "__brarchive" / "poi" / "blocks.brarchive")) {
        static std::regex const        id(R"(minecraft:[a-z0-9_]+)");
        std::vector<std::string> ids;
        for (auto i = std::sregex_iterator(body.begin(), body.end(), id); i != std::sregex_iterator(); ++i) ids.push_back(i->str());
        auto tag = std::find(ids.begin(), ids.end(), "minecraft:acquirable_job_site");
        if (ids.size() < 3 || tag == ids.end()) continue;
        for (auto b = ids.begin() + 2; b != tag; ++b) {
            if (auto item = util::resolveItem(*b)) jobSites[ids[1].substr(10)].push_back(util::itemText(*item));
        }
    }

    std::vector<VillagerEntry> entries;
    if (auto it = loot.entities().find("minecraft:villager_v2"); it != loot.entities().end()) {
        json const groups = it->second.value("component_groups", json::object());
        for (auto const& [group, comps] : groups.items()) {
            json const table   = comps.value("minecraft:economy_trade_table", json::object());
            json const dweller = comps.value("minecraft:dweller", json::object());
            std::string const path       = table.value("table", std::string());
            std::string const profession = dweller.value("preferred_profession", std::string());
            if (path.empty() || profession.empty()) continue;
            auto t = tables.find(path);
            if (t == tables.end()) continue;
            VillagerEntry e;
            e.id          = "villager/" + profession;
            e.entity      = "minecraft:villager_v2";
            e.variant     = comps.value("minecraft:variant", json::object()).value("value", -1);
            e.displayName = util::gameTranslate(table.value("display_name", std::string()));
            if (auto js = jobSites.find(profession); js != jobSites.end()) e.pois = js->second;
            for (auto const& tier : t->second.value("tiers", json::array())) {
                auto trades = tradesOf(tier);
                if (!trades.empty()) e.levels.push_back(std::move(trades));
            }
            entries.push_back(std::move(e));
        }
    }
    if (auto t = tables.find("trading/economy_trades/wandering_trader_trades.json"); t != tables.end()) {
        VillagerEntry e;
        e.id          = "wandering_trader";
        e.entity      = "minecraft:wandering_trader";
        e.displayName = util::gameTranslate("entity.wandering_trader.name");
        e.hasLevels   = false;
        std::vector<Trade> all;
        for (auto const& tier : t->second.value("tiers", json::array())) {
            auto trades = tradesOf(tier);
            all.insert(all.end(), trades.begin(), trades.end());
        }
        if (!all.empty()) e.levels.push_back(std::move(all));
        entries.push_back(std::move(e));
    }

    json recipes = json::array();
    for (auto& e : entries) {
        if (e.levels.empty()) continue;
        json layout = json::array();
        if (!e.pois.empty()) layout.push_back({{"role", "input"}, {"x", 50}, {"y", 19}, {"background", "none"}, {"items", e.pois}});
        int const levels = static_cast<int>(e.levels.size());
        int const y0     = 1 + kYItemDistance * (6 - levels) / 2;
        for (int i = 0; i < levels; ++i) {
            json a = json::array(), b = json::array(), r = json::array();
            for (auto const& trade : e.levels[i]) {
                a.push_back(trade.costA.front());
                b.push_back(trade.costB.empty() ? "" : trade.costB.front());
                r.push_back(trade.result.front());
            }
            int const y = y0 + i * kYItemDistance;
            layout.push_back({{"role", "input"}, {"x", 1 + kXFirstItem}, {"y", y}, {"background", "none"}, {"items", a}});
            layout.push_back({{"role", "input"}, {"x", 1 + kXFirstItem + kXItemDistance}, {"y", y}, {"background", "none"}, {"items", b}});
            layout.push_back({{"role", "output"}, {"x", 1 + kXItemResult}, {"y", y}, {"background", "none"}, {"items", r}});
        }
        recipes.push_back({
            {"id",     "jeresources:" + e.id},
            {"data",   e.id                 },
            {"layout", layout               }
        });
        std::string const key = e.id;
        gEntries.emplace(key, std::move(e));
    }
    if (!jei.addRecipes(kVillager, recipes.dump())) {
        error = "failed to register the villager recipes: " + jei.lastError();
        return false;
    }
    return true;
}

}
