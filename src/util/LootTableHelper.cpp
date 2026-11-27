// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "util/LootTableHelper.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <regex>
#include <sstream>

#include <Windows.h>

namespace jeresources::util {

namespace {

using nlohmann::json;

std::string readFile(std::filesystem::path const& file) {
    std::ifstream     in(file, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

uint32_t u32(std::string const& b, size_t at) {
    uint32_t v = 0;
    std::memcpy(&v, b.data() + at, sizeof(v));
    return v;
}

json parse(std::string const& text) {
    auto j = json::parse(text, nullptr, false, true);
    return j.is_object() ? j : json();
}

std::string toKey(std::filesystem::path p) {
    auto u8 = p.replace_extension().generic_u8string();
    return std::string(u8.begin(), u8.end());
}

std::vector<std::filesystem::path> vanillaPacks() {
    static std::regex const                                    versioned(R"(vanilla_(\d+)\.(\d+)(?:\.(\d+))?)");
    std::vector<std::pair<std::vector<int>, std::filesystem::path>> packs;
    std::error_code                                             ec;
    for (auto const& e : std::filesystem::directory_iterator(gameDataDir() / "behavior_packs", ec)) {
        auto        name = e.path().filename().string();
        std::smatch m;
        if (name == "vanilla") packs.push_back({{0}, e.path()});
        else if (std::regex_match(name, m, versioned)) {
            packs.push_back({{std::stoi(m[1]), std::stoi(m[2]), m[3].matched ? std::stoi(m[3]) : 0}, e.path()});
        }
    }
    std::sort(packs.begin(), packs.end());
    std::vector<std::filesystem::path> out;
    for (auto& [v, p] : packs) out.push_back(std::move(p));
    return out;
}

}

std::filesystem::path gameDataDir() {
    wchar_t buf[MAX_PATH]{};
    ::GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return std::filesystem::path(buf).parent_path() / "data";
}

std::vector<std::pair<std::string, std::string>> readBrarchive(std::filesystem::path const& file) {
    std::vector<std::pair<std::string, std::string>> out;
    std::string const                                b = readFile(file);
    if (b.size() < 16) return out;
    uint32_t const count = u32(b, 8);
    size_t const   start = 16 + static_cast<size_t>(count) * 256;
    if (start > b.size()) return out;
    for (uint32_t i = 0; i < count; ++i) {
        size_t const   e   = 16 + static_cast<size_t>(i) * 256;
        size_t const   len = static_cast<unsigned char>(b[e]);
        uint32_t const off = u32(b, e + 248), size = u32(b, e + 252);
        if (start + off + size > b.size()) continue;
        out.emplace_back(b.substr(e + 1, std::min<size_t>(len, 247)), b.substr(start + off, size));
    }
    return out;
}

LootTableHelper& LootTableHelper::get() {
    static LootTableHelper instance;
    return instance;
}

void LootTableHelper::reload() {
    mTables.clear();
    mEntities.clear();
    std::error_code ec;
    for (auto const& pack : vanillaPacks()) {
        auto const archived = pack / "__brarchive" / "loot_tables";
        for (auto const& e : std::filesystem::recursive_directory_iterator(archived, ec)) {
            if (!e.is_regular_file() || e.path().extension() != ".brarchive") continue;
            auto const dir = std::filesystem::relative(e.path(), archived, ec).replace_extension();
            for (auto& [name, body] : readBrarchive(e.path())) {
                if (auto j = parse(body); !j.is_null()) mTables[toKey(dir / name)] = std::move(j);
            }
        }
        auto const loose = pack / "loot_tables";
        for (auto const& e : std::filesystem::recursive_directory_iterator(loose, ec)) {
            if (!e.is_regular_file() || e.path().extension() != ".json") continue;
            if (auto j = parse(readFile(e.path())); !j.is_null()) mTables[toKey(std::filesystem::relative(e.path(), loose, ec))] = std::move(j);
        }
        for (auto& [name, body] : readBrarchive(pack / "__brarchive" / "entities.brarchive")) {
            auto j = parse(body);
            if (j.is_null() || !j.contains("minecraft:entity")) continue;
            auto const& entity = j["minecraft:entity"];
            if (!entity.contains("description")) continue;
            mEntities[entity["description"].value("identifier", std::string())] = entity;
        }
    }
}

json const* LootTableHelper::getLootTable(std::string name) const {
    if (name.starts_with("loot_tables/")) name = name.substr(12);
    if (name.ends_with(".json")) name.resize(name.size() - 5);
    auto it = mTables.find(name);
    return it == mTables.end() ? nullptr : &it->second;
}

std::vector<std::string> LootTableHelper::getAllChestLootTables() const {
    std::vector<std::string> out;
    for (auto const& [name, table] : mTables) {
        if (name.starts_with("chests/")) out.push_back(name);
    }
    return out;
}

}
