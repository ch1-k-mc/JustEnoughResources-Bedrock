// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#include "util/TranslationHelper.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <sstream>

#include "nlohmann/json.hpp"

#include "mc/locale/I18n.h"
#include "mc/locale/Localization.h"

namespace jeresources::util {

namespace {
std::filesystem::path                                     gDir;
std::map<std::string, std::map<std::string, std::string>> gLangs;

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::map<std::string, std::string> const& lang(std::string const& code) {
    if (auto it = gLangs.find(code); it != gLangs.end()) return it->second;
    auto&         out = gLangs[code];
    std::ifstream in(gDir / (code + ".json"), std::ios::binary);
    if (!in) return out;
    std::stringstream ss;
    ss << in.rdbuf();
    auto j = nlohmann::json::parse(ss.str(), nullptr, false);
    if (!j.is_object()) return out;
    for (auto& [k, v] : j.items()) {
        if (v.is_string()) out[k] = v.get<std::string>();
    }
    return out;
}
}

void setLangDir(std::filesystem::path dir) {
    gDir = std::move(dir);
    gLangs.clear();
}

std::string currentLanguage() {
    try {
        return lower(getI18n().getCurrentLanguage()->mCode.get());
    } catch (...) {
        return "en_us";
    }
}

std::string translate(std::string const& key) {
    for (auto const& code : {currentLanguage(), std::string("en_us")}) {
        auto const& l = lang(code);
        if (auto it = l.find(key); it != l.end()) return it->second;
    }
    return key;
}

std::string translateAndFormat(std::string const& key, std::vector<std::string> const& args) {
    std::string out = translate(key);
    size_t      pos = 0;
    for (auto const& a : args) {
        pos = out.find("%s", pos);
        if (pos == std::string::npos) break;
        out.replace(pos, 2, a);
        pos += a.size();
    }
    return out;
}

std::string gameTranslate(std::string const& key) { return getI18n().get(key, nullptr); }

}
