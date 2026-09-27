#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <functional>

#include "../utils/is_sub_path.hpp"
#include "../utils/get_executable_path.hpp"

namespace MipuWorldAssetManager {
namespace IOGetter {
    namespace fs = std::filesystem;

    void ifThisFileStorage(const std::string& name, std::vector<uint8_t>& buffer, bool& r) {
        static fs::path _p = get_executable_path();

        // Читаем локальный ассет
        fs::path path = _p / "assets" / name.substr(8); // Обрезаем asset://

        auto absolutePath = fs::absolute(path);
        if (!is_sub_path(_p, path)) {
            std::cerr << "[System] !!! Tried to enter under root directory. Asset parsing is cancelled (" << absolutePath << ") !!!";
            return;
        };

        std::cout << "[System] We're got local asset so we're trying to read " << absolutePath << std::endl;
        std::ifstream file(path, std::ios::binary | std::ios::ate);

        if (file.is_open()) {
            std::streamsize size = file.tellg();
            file.seekg(0, std::ios::beg);

            buffer.resize(size);

            if (file.read(reinterpret_cast<char*>(buffer.data()), size)) {
                // Данные в буфере
                r = true;
            }

            file.close();
        } else {
            std::cerr << "[System] Can not read " << name << " :<" << std::endl;
        }
        return;
    }

    // IOGetter не знает о существовании структуры Asset
    void handle(const std::string& a, std::vector<uint8_t>& rawBinaryData, std::function<void(bool)> whenGetted) {
        bool isscc = false;

        #define DEFINEURI(STARTSWITH, FUNCNAME) \
            if (a.starts_with(#STARTSWITH + std::string("://"))) FUNCNAME(a, rawBinaryData, isscc)


        DEFINEURI(asset, ifThisFileStorage);
        else {
            std::cerr << "[System] Unknown asset type " << a << std::endl;
        }


        #undef DEFINEURI

        return whenGetted(isscc);
    }
};
};