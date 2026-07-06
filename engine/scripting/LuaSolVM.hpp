#include <iostream>
#include <vector>
#include <string>
#include <atomic>
#include <cstdint>
#include <chrono>

#include <sol/sol.hpp>

class LuaSolVM {
    protected:
        sol::state lua;
        sol::protected_function script_func = nullptr;

        sol::thread threadL;
        sol::coroutine co;
        
        lua_State* threadL = nullptr;
        int threadRef = LUA_NOREF;

        std::chrono::steady_clock::time_point tickStartTime;
        int64_t maxTickDurationMs = 100;

        static void TimeoutHook(lua_State* L, lua_Debug* ar) {
            sol::state_view lua(L);
    
            ScriptingVM* vm = lua[sol::attr::registry_index]["__vm_instance"];
            if (!vm) return;

            auto now = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - vm->tickStartTime).count();

            if (duration > vm->maxTickDurationMs) {
                luaL_error(L, "Script execution timeout!"); 
            }
        }

        static int SystemWait(sol::this_state ts, sol::optional<float> waitTime) {
            sol::state_view lua(ts);
    
            LuaSolVM* vm = lua[sol::attr::registry_index]["__vm_instance"];
            if (vm) {
                vm->waiting = true;
                vm->shouldWait = waitTime.value_or(0.0f); 
            }

            return lua_yield(ts, 0); 
        }

        void encodeLuaToByteCode(std::string val, std::vector<uint8_t>& data) {
            sol::load_result target = lua.load(val);
            if (target.valid()) {
                sol::protected_function bytecode_function = target;
        
                data = bytecode_function.dump();
            }
        }
    public:
        std::string err = "";
        
        std::atomic<bool> initialized = false;

        std::vector<uint8_t> byteCodeScriptBuffer;
        
        bool failed = false;
        bool ended = false;
        bool ready = false;
        bool running = false;

        bool waiting = false;
        float shouldWait = 0.0f;

        LuaSolVM() {
            lua.open_libraries(sol::lib::base, sol::lib::package);

            lua[sol::attr::registry_index]["__vm_instance"] = this;

            lua["SystemLog"] = [](const std::string& message) {
                std::cout << "[ScriptingLog]: " << message << std::endl;
            };
            lua["SystemWait"] = &SystemWait;
        }

        void readyToRun() {
            sol::load_result raw_chunk = lua.load_buffer(
                reinterpret_cast<const char*>(byteCodeScriptBuffer.data()), 
                byteCodeScriptBuffer.size(), 
                "@compiled_script"
            );

            if (!raw_chunk.valid()) {
                sol::error err = raw_chunk;
                err = std::string("Cannot run this: ") + err.what();
                return;
            }

            script_func = raw_chunk;

            threadL = sol::thread::create(lua.lua_state());
            co = sol::coroutine(threadL.lua_state(), script_func);
        
            ready = true;
            running = true;
        }

        // Загружаем код
        void loadCode(const std::string& data, bool r) {
            // Преобразуем в байт-код на случай необходимости
            encodeLuaToByteCode(data, byteCodeScriptBuffer);
            if (r) readyToRun();
            initialized = true;
        }

        void loadCode(std::vector<uint8_t> data, bool r) {
            // Тут ваще ничо не надо.
            // Просто передаем владение на скопированный буффер самому классу,
            // ибо больше нету вариантов.

            byteCodeScriptBuffer = std::move(data);
            if (r) readyToRun();
            initialized = true;
        }


        void tick(float dt) {
            if (!running || failed) return;

            if (waiting) {
                shouldWait -= dt;
                if (shouldWait <= 0.0f) {
                    waiting = false;
                } else {
                    return;
                }
            }

            tickStartTime = std::chrono::steady_clock::now();

            lua_State* raw_thread_ptr = threadL.lua_state();

            lua_sethook(raw_thread_ptr, TimeoutHook, LUA_MASKCOUNT, 2000);

            sol::protected_function_result result = co(dt);

            lua_sethook(raw_thread_ptr, nullptr, 0, 0);

            if (result.status() == sol::call_status::yielded) {
            } 
            else if (result.status() == sol::call_status::ok) {
                running = false;
                ended = true;
            } 
            else {
                failed = true;
                running = false;
            
                sol::error error_info = result;
                err = std::string("Error during the run: ") + error_info.what();
            }
        }

        ~LuaSolVM() {
        }
};