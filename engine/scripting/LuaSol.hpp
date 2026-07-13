#pragma once

#include <vector>
#include <cstdint>
#include <iostream>

#include <sol/sol.hpp>

std::vector<uint8_t> LuaSol_ToByteCode(const std::string& data) {
    sol::state temp_state;
    std::vector<uint8_t> bytecode;

    sol::load_result target = temp_state.load(data);
    if (target.valid()) {
        sol::protected_function bytecode_function = target;
        auto bc = bytecode_function.dump();
        
        bytecode.assign(
            reinterpret_cast<const uint8_t*>(bc.data()), 
            reinterpret_cast<const uint8_t*>(bc.data()) + bc.size()
        );
    }
    return bytecode;
}

class RawLuaSolVM {
public:
    static sol::state& get_shared_lua() {
        static sol::state lua;
        static bool initialized = false;
        
        if (!initialized) {
            initialized = true;
            lua.open_libraries(
                sol::lib::base, sol::lib::package,
                sol::lib::table, sol::lib::math
            );
            
            lua["SystemLog"] = [](const std::string& message) {
                std::cout << "[ScriptingLog]: " << message << std::endl;
            };
        }
        return lua;
    }

    RawLuaSolVM() {
        get_shared_lua();
    }
};