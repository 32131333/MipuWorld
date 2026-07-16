#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <atomic>
#include <cstdint>
#include <chrono>

#include "LuaSol.hpp"

class LuaSolVM : public RawLuaSolVM {
    protected:
        std::chrono::steady_clock::time_point tickStartTime;
        int64_t maxTickDurationMs = 100;


        static void TimeoutHook(lua_State* L, lua_Debug* ar) {
            sol::state_view lua(L);

            sol::object env_obj = lua["_ENV"];
            if (!env_obj.is<sol::table>()) return;

            sol::table current_env = env_obj.as<sol::table>();
            LuaSolVM* vm = current_env["__this_vm"].get<LuaSolVM*>();
            if (!vm) return;

            auto now = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - vm->tickStartTime).count();

            if (duration > vm->maxTickDurationMs) {
                luaL_error(L, "Script execution timeout!"); 
            }
        }

        static int SystemWait(sol::this_state ts, sol::optional<float> waitTime) {
            sol::state_view lua(ts);
            lua_State* L = ts;
    
            // Проверяем, является ли текущее состояние главным потоком.
            // Из главного потока делать yield нельзя вообще!
            if (lua_pushthread(L) == 1) {
                lua_pop(L, 1);
                return 0; 
            }
            lua_pop(L, 1);

            sol::object env_obj = lua["_ENV"];
            if (env_obj.is<sol::table>()) {
                sol::table current_env = env_obj.as<sol::table>();
                LuaSolVM* vm = current_env["__this_vm"].get<LuaSolVM*>();
                if (vm) {
                    vm->waiting = true;
                    vm->shouldWait = waitTime.value_or(0.0f); 
                }
            }

            return lua_yield(L, 0); 
        }

        void encodeLuaToByteCode(std::string val, std::vector<uint8_t>& data) {
            sol::load_result target = RawLuaSolVM::get_shared_lua().load(val);
            if (target.valid()) {
                sol::protected_function bytecode_function = target;
        
                auto bc = bytecode_function.dump();
                std::vector<uint8_t> d(reinterpret_cast<const uint8_t*>(bc.data()), 
                       reinterpret_cast<const uint8_t*>(bc.data()) + bc.size());

                data.insert(data.end(), d.begin(), d.end());
            }
        }
    public:
        //sol::state lua;
        sol::environment env;
        
        sol::thread lua_thread;
        lua_State* threadL = nullptr;
        
        sol::protected_function script_func;


        std::string err = "";
        
        bool initialized = false;
        bool coreInitialized = false;

        std::vector<uint8_t> byteCodeScriptBuffer;
        
        bool failed = false;
        bool ended = false;
        bool ready = false;
        bool running = false;

        bool waiting = false;
        float shouldWait = 0.0f;

        LuaSolVM() : RawLuaSolVM(), env(RawLuaSolVM::get_shared_lua(), sol::create, RawLuaSolVM::get_shared_lua().globals()) {
            env["wait"] = sol::yielding([this](std::optional<float> seconds) {
                this->waiting = true;
                this->shouldWait = seconds.value_or(0.0f);
            });

            coreInitialized = true;
        }

        void readyToRun() {
            sol::load_result raw_chunk = RawLuaSolVM::get_shared_lua().load_buffer(
                reinterpret_cast<const char*>(byteCodeScriptBuffer.data()), 
                byteCodeScriptBuffer.size(), 
                "@compiled_script"
            );

            if (!raw_chunk.valid()) {
                sol::error err_obj = raw_chunk;
                err = std::string("Cannot run this: ") + err_obj.what();
                failed = true;
                return;
            }

            sol::protected_function target_func = raw_chunk;
            sol::set_environment(env, target_func);
            script_func = target_func;

            // Создаем поток Lua
            lua_thread = sol::thread::create(RawLuaSolVM::get_shared_lua().lua_state());
            threadL = lua_thread.state();

            script_func.push(threadL);
    
            ready = true;
            running = true;
        }

        void readyFromString(const std::string& str) {
            sol::load_result raw_chunk = RawLuaSolVM::get_shared_lua().load(
                str, 
                "@virtual_file", 
                sol::load_mode::text
            );

            if (!raw_chunk.valid()) {
                sol::error error_obj = raw_chunk;
                err = std::string("Cannot run this: ") + error_obj.what();
                failed = true;
                return;
            }

            sol::protected_function target_func = raw_chunk;
            sol::set_environment(env, target_func);
            script_func = target_func;

            // Создаем поток Lua
            lua_thread = sol::thread::create(RawLuaSolVM::get_shared_lua().lua_state());
            threadL = lua_thread.state();

            // Точно так же пушим функцию в стек нового потока
            script_func.push(threadL);
    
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
    
            lua_sethook(threadL, TimeoutHook, LUA_MASKCOUNT, 2000);

            lua_pushnumber(threadL, dt);

            int status = lua_resume(threadL, nullptr, 1);

            lua_sethook(threadL, nullptr, 0, 0);


            if (status == LUA_YIELD) {
                // Скрипт успешно приостановился (через coroutine.yield или SystemWait)
            } 
            else if (status == 0) {
                // Скрипт полностью и успешно завершил выполнение
                running = false;
                ended = true;
            } 
            else {
                failed = true;
                running = false;
                ended = true;
        
                if (lua_isstring(threadL, -1)) {
                    err = std::string("Error during the run: ") + lua_tostring(threadL, -1);
                    lua_pop(threadL, 1);
                } else {
                    err = "Error during the run: Unknown Lua error";
                }
            }
        }


        ~LuaSolVM() {
            script_func = sol::lua_nil;
        }
};