#include <string>
#include <iostream>
#include <fstream>
#include <optional>

#include "server.hpp"
#include "../engine/utils/get_executable_path.hpp"

namespace fs = std::filesystem;

int main() {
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

    server.run();
    return 0;
}