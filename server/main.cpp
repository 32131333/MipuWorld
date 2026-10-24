#include <string>
#include <iostream>
#include <fstream>
#include <optional>

#include "server.hpp"
#include "../engine/utils/get_executable_path.hpp"
#include "../engine/utils/crash_handler.hpp"

namespace fs = std::filesystem;

extern Instance* CRASH_HANDLER_ROOT_POINTER;

int main() {
    std::set_terminate(crash_handler);

    fs::path r = get_executable_path();
    
    fs::path d_r = r / "dream.json";
    std::string dream = "";
    if (fs::exists(d_r) && fs::is_regular_file(d_r)) {
        std::ifstream file(d_r);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                if (!dream.empty()) dream += "\n";
                dream += line;
            }
        }
    }

    GameServer server(std::nullopt,
        dream.empty() ? std::optional<std::string>{} : dream);

    CRASH_HANDLER_ROOT_POINTER = server.DreamModel;

    server.run();

    
    // Освобождение перед закрытием (на всякий случай)
    MipuWorldAssetManager::freeAllAssets();
    return 0;
} 