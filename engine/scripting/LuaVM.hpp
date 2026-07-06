#include <iostream>
#include <vector>
#include <string>
#include <atomic>
#include <cstdint>
#include <chrono>

extern "C" {
#include <lua.h>
#include <lualib.h>
#include <lauxlib.h>
}

class LuaVM {
    protected:
        lua_State *L = nullptr;
        lua_State* threadL = nullptr;

        int threadRef = LUA_NOREF;

        std::chrono::steady_clock::time_point tickStartTime;
        int64_t maxTickDurationMs = 100;

        // Что-то просил у ИИ про тайм-аут. Пусть так
        static void TimeoutHook(lua_State* L, lua_Debug* ar) {
            // Чтобы получить доступ к переменным класса внутри статической функции,
            // в LuaJIT/Lua принято доставать указатель на экземпляр класса.
            // Самый простой способ для нашей структуры — прочитать время старта.
            // Но так как хук вызывается на threadL, мы можем привязать это к логике приложения.
            
            // В данном примере для простоты используем глобальный/статический замер, 
            // либо можно хранить указатель на класс внутри Lua (через lua_getallocf или глобальный реестр).
            // Допустим, мы проверяем время напрямую через синглтон или переданный контекст:
            
            // Но еще проще: хук вызывается ОЧЕНЬ часто. Чтобы не перегружать процессор замерами времени,
            // мы проверяем его только внутри хука. Полноценная реализация ниже:


            lua_getfield(L, LUA_REGISTRYINDEX, "__vm_instance");
            auto* vm = static_cast<ScriptingVM*>(lua_touserptr(L, -1));
            lua_pop(L, 1); // Убираем указатель со стека

            if (!vm) return;

            // Проверяем, сколько времени прошло с начала тика
            auto now = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - vm->tickStartTime).count();

            if (duration > vm->maxTickDurationMs) {
                // ВАЖНО: Вызов luaL_error немедленно останавливает выполнение Lua
                // и вызывает аварийный выход из lua_resume с кодом ошибки (LUA_ERRRUN)

                //luaL_error(L, "Script execution timeout! Infinite loop detected.");

                // Заморозить стек
                lua_yield(L, 0);
            }
        }

        static int SystemLog(lua_State* L) {
            const char* message = luaL_checkstring(L, 1);
            std::cout << "[ScriptingLog]: " << message << std::endl;
            return 0;
        }

        static int SystemWait(lua_State* L) {
            lua_getfield(L, LUA_REGISTRYINDEX, "__vm_instance");
            auto* vm = static_cast<LuaVM*>(lua_touserptr(L, -1));
            lua_pop(L, 1);

            if (vm) {
                float waitTime = static_cast<float>(luaL_optnumber(L, 1, 0.0));
                vm->waiting = true;
                vm->shouldWait = waitTime;
            }

            return lua_yield(L, 0); 
        } 

        static int MyLuaWriter(lua_State* L, const void* p, size_t sz, void* ud) {
            auto* buffer = static_cast<std::vector<uint8_t>*>(ud);
            const auto* bytes = static_cast<const uint8_t*>(p);
    
            buffer->insert(buffer->end(), bytes, bytes + sz);
            return 0;
        }

        void encodeLuaToByteCode(std::string val, std::vector<uint8_t>& data) {
            if (luaL_loadstring(L, val.c_str()) != LUA_OK) {
                failed = true;
                err = lua_tostring(L, -1);
            }
            if (lua_dump(L, MyLuaWriter, &data) != 0) {
                err = "bytecode serialization error";
                failed = true;
            }
            ended = true;
            lua_pop(L, 1);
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

        LuaVM() {
            // Инициализируем VM
            L = luaL_newstate();
            
            lua_register(L, "SystemLog", SystemLog);
            lua_register(L, "wait", SystemWait);

            // Загружаем стандартные библиотеки
            luaL_openlibs(L);

            threadL = lua_newthread(L);

            threadRef = luaL_ref(L, LUA_REGISTRYINDEX);

            lua_pushlightuserdata(threadL, this);
            lua_setfield(threadL, LUA_REGISTRYINDEX, "__vm_instance");
        }

        void readyToRun() {
            if (luaL_loadbuffer(threadL, reinterpret_cast<const char*>(byteCodeScriptBuffer.data()), byteCodeScriptBuffer.size(), "=compiled_string") != LUA_OK) {
                failed = true;
                err = std::string("Cannot run this") + std::string(lua_tostring(threadL, -1));
            } else {
                running = true;
            }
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

        void reset() {
            running = false;
            ended = false;
            failed = false;
            waiting = false;
            shouldWait = 0.0f;
            err = "";

            if (!L || byteCodeScriptBuffer.empty()) return;

            if (threadRef != LUA_NOREF) {
                luaL_unref(L, LUA_REGISTRYINDEX, threadRef);
                threadRef = LUA_NOREF;
            }

            threadL = lua_newthread(L);
            
            threadRef = luaL_ref(L, LUA_REGISTRYINDEX);

            lua_pushlightuserdata(threadL, this);
            lua_setfield(threadL, LUA_REGISTRYINDEX, "__vm_instance");

            if (luaL_loadbuffer(threadL, reinterpret_cast<const char*>(byteCodeScriptBuffer.data()), 
                               byteCodeScriptBuffer.size(), "=compiled_string") != LUA_OK) {
                failed = true;
                err = "Reset error (cannot reload bytecode): " + std::string(lua_tostring(threadL, -1));
                lua_pop(threadL, 1);
            }
        }

        void tick(float dt) {
            if (!running) return;

            if (waiting) {
                shouldWait -= dt;
                if (shouldWait <= 0.0f) {
                    waiting = false;
                } else {
                    return;
                }
            }
            
            tickStartTime = std::chrono::steady_clock::now();

            // LUA_MASKCOUNT — тип хука (срабатывать по счетчику инструкций)
            // 2000 — вызывать хук каждые 2000 инструкций Lua (оптимально для баланса скорости и защиты)
            lua_sethook(threadL, TimeoutHook, LUA_MASKCOUNT, 2000);


            lua_pushnumber(threadL, dt);
            int status = lua_resume(threadL, 1);

            lua_sethook(threadL, nullptr, 0, 0);

            // coroutine.yield() передастя dt

            if (status == LUA_YIELD) {
            } 
            else if (status == LUA_OK) {
                running = false;
            } 
            else {
                failed = true;
                err = std::string("Error during the run: ") + std::string(lua_tostring(threadL, -1));
                running = false;
                lua_pop(threadL, 1);
            }
        }

        ~LuaVM() {
            // Ммм. Закрываем VM
            if (threadRef != LUA_NOREF) {
                luaL_unref(L, LUA_REGISTRYINDEX, threadRef);
            }
            lua_close(L);
        }
};