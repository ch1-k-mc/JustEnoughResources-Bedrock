// Licensed under the "Don't Be a Jerk" non-commercial license (see LICENSE).
// Based on way2muchnoise/JustEnoughResources (master @28890c0), ported to C++ and modified.
// Copyright (c) 2016 way2muchnoise
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace jeresources::util {

void setLangDir(std::filesystem::path dir);
std::string currentLanguage();
std::string translate(std::string const& key);
std::string translateAndFormat(std::string const& key, std::vector<std::string> const& args);
std::string gameTranslate(std::string const& key);

}
