#pragma once
#include <fstream>
#include <sstream>
#include <string>

inline std::string readFile(const std::string& rel) {
    std::ifstream f(std::string(P36_SOURCE_DIR) + "/" + rel, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
