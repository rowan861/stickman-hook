#pragma once

#include "types.hpp"
#include <string>

namespace sh {

std::string getDefaultSavePath();
SaveData loadSaveData(const std::string& path = "");
bool writeSaveData(const SaveData& data, const std::string& path = "");

} // namespace sh
