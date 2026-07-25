// Сегодня я буду пробовать bgfx
// Особо о шейдерах знаю минимум, так что надеюсь, хоть что-то и получится

#define SDL_MAIN_HANDLED

#include <iostream>
#include <unordered_map>

#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#include <bgfx/bgfx.h>
#include <bgfx/platform.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "GameClient.hpp"
#include "dump.hpp"



#include "idk/some.hpp"
#include "idk/values.hpp"

#include "../engine/utils/crash_handler.hpp"

extern Instance* CRASH_HANDLER_ROOT_POINTER;

typedef std::unordered_map<std::string, std::vector<Mesh>> MeshMap;

const int WIDTH = 800;
const int HEIGHT = 450;

bool isInstancingSupported;

int drawableWidth, drawableHeight;

MeshMap Meshes;

bgfx::ProgramHandle shaderProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle lightProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle postProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle transparencyProgram = BGFX_INVALID_HANDLE;

#include "idk/rootDrawer.hpp"
#include "idk/handleEvent.hpp"
#include "idk/shaderloader.hpp"


int main(int argc, char* argv[]) {
    std::set_terminate(crash_handler);

    SDL_SetMainReady();

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "[Client] Ctirical error:\n" << SDL_GetError() << "\n\n\nIt's so bad bc the core is not inisiliased :<\n" << std::endl;
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "MipuWorld",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        WIDTH, HEIGHT,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );

    SDL_SysWMinfo wminfo;
    SDL_VERSION(&wminfo.version);
    if (!SDL_GetWindowWMInfo(window, &wminfo)) {
        std::cerr << "[Client] Could not get WM info!" << std::endl;
        return 1;
    }

    SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);

    bgfx::Init init;
    init.type     = bgfx::RendererType::Count;
    init.resolution.width  = static_cast<uint32_t>(drawableWidth);
    init.resolution.height = static_cast<uint32_t>(drawableHeight);
    init.resolution.reset  = BGFX_RESET_VSYNC;

#if defined(_WIN32)
    init.platformData.nwh = wminfo.info.win.window;
#elif defined(__APPLE__)
    init.platformData.nwh = wminfo.info.cocoa.window;
#elif defined(__linux__)
    if (wminfo.subsystem == SDL_SYSWM_WAYLAND) {
        init.platformData.ndt = wminfo.info.wl.display;
        init.platformData.nwh = wminfo.info.wl.surface;
    } else if (wminfo.subsystem == SDL_SYSWM_X11) {
        init.platformData.ndt = wminfo.info.x11.display;
        init.platformData.nwh = reinterpret_cast<void*>(uintptr_t(wminfo.info.x11.window));
    }
#endif

    if (!bgfx::init(init)) {
        std::cerr << "[Client] Could not initialize bgfx!" << std::endl;
        return 1;
    }

    
    const bgfx::Caps* caps = bgfx::getCaps();
    isInstancingSupported = (caps->supported & BGFX_CAPS_INSTANCING) != 0;
    std::cout << "[Client] isInstancingSupported is " << (isInstancingSupported ? "true" : "false") << std::endl;

    PosColorVertex::init();
    Meshes["Primitive"] = initiliazePrimitives();
    initQuad();
    shaderProgram = loadShaderProgram("shaders/vs_simple.bin", "shaders/fs_simple.bin");
    lightProgram = loadShaderProgram("shaders/vs_3d_simple.bin", "shaders/fs_3d_light.bin");
    postProgram = loadShaderProgram("shaders/vs_2d_simple.bin", "shaders/fs_post.bin");
    transparencyProgram = loadShaderProgram("shaders/vs_simple.bin", "shaders/fs_transparency.bin");
    initializeUniformHandle();

    //bgfx::setState(BGFX_STATE_DEFAULT);

    //bgfx::setViewRect(0, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
    //bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000FF /*0x1A233AFF*/, 1.0f, 0);

    bool quit = false;
    SDL_Event e;

    std::optional<std::string> addr = std::nullopt;
    if (argc > 1) {
        addr = std::string(argv[1]);
    }

    GameClient client(addr); // Инициализаия клиента

    // Поддержка ассетов
    AssetManager* am = static_cast<AssetManager*>(client.asstsMngr);
    am->onAssetUse.connect([&](const std::string& assetName, bool u) {
        std::cout << "[Client] Working with " << assetName << "(" << (u ? "" : "not ") << "using)" << std::endl;
        if (u) {
            RawAsset* asset = am->getAsset(assetName);
            if (asset && asset->type==AssetType::Mesh) {
                std::cout << "[Client] Okay. Is a Mesh :b" << std::endl;
                try {
                    std::vector<Mesh> m = ImportGLTF(asset->data);
                    Meshes[assetName] = std::move(m);
                    std::cout << "[Client] Yay!!! Mesh are imported!! uvu" << std::endl;
                } catch(...) {
                    std::cerr << "[Client] Something happened while importing gltf :<" << std::endl;
                }
            }
        } else {
            for (const auto& [n,v] : Meshes) {
                if (n.starts_with(assetName)) {
                    Meshes.erase(n);
                }
            }
        }
    });

    
    updateGBuffer(drawableWidth, drawableHeight);
    
    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                quit = true;
            }
            else if (e.type == SDL_WINDOWEVENT && 
                    (e.window.event == SDL_WINDOWEVENT_RESIZED || e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                
                SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
                
                bgfx::reset(static_cast<uint32_t>(drawableWidth), static_cast<uint32_t>(drawableHeight), BGFX_RESET_VSYNC);
                bgfx::setViewRect(0, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
                
                updateGBuffer(drawableWidth, drawableHeight);
            }
            else if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                // Тут больше для отладки
                if (e.key.keysym.scancode == SDL_SCANCODE_TAB) {
                    // dump.hpp
                    std::string d = makeDump(client);
                    createDumpFile(d);
                }
            }
            // idk/handleEvent.hpp
            handleEvent(e, &client);
        }
        client.tick(); // Время с прошлого тика dt определяется внутри класса автоматически
        CRASH_HANDLER_ROOT_POINTER = client.Root;

        // Рендер
        PlayerCamera* Camera = dynamic_cast<PlayerCamera*>(client.CameraInstance); // Вообще, объявлен как Instance*. PlayerCamra от него наследован
        
        // Достаем свойства из камеры
        CFrame CameraCF = std::get<CFrame>(Camera->getCorrectlyProperty("CFrame"));
        std::string CameraMode = std::get<std::string>(Camera->getCorrectlyProperty("Mode"));
        float CameraFOV = std::get<float>(Camera->getCorrectlyProperty("FOV"));

        // Если тип камеры - орбитальная. Конечно лучше отказаться от этого варианта, и обновлять позиции глубоко в дереве, но прочем ладно
        if (CameraMode == "orbital") {
            Instance* target = Camera->getPinnedTo();
            if (target) {
                auto c = std::get<CFrame>(target->getCorrectlyProperty("CFrame"));
                CameraCF.position = Vec3{
                    CameraCF.position.x + c.position.x,
                    CameraCF.position.y + c.position.y,
                    CameraCF.position.z + c.position.z
                };
            }
        }

        // Преобразуем в данные glm::mat4(вроде матрица4 из opengl math для bgfx)
        
        glm::mat4 CameraMatrix = CameraCF.toMat4();
        glm::mat4 CameraViewMatrix = glm::inverse(CameraMatrix);

        glm::mat4 CameraProjMatrix = glm::perspective(
            glm::radians(CameraFOV),
            (float)drawableWidth / drawableHeight,
            0.1f, 1000.0f // Что они значат?
            // Окей, это нижняя и дальняя плоскость
        );

        bgfx::setViewTransform(0, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
        bgfx::setViewTransform(1, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
        bgfx::setViewTransform(2, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
        bgfx::setViewTransform(3, glm::value_ptr(CameraViewMatrix), glm::value_ptr(CameraProjMatrix));
        
        bgfx::touch(0);
        bgfx::touch(1);
        bgfx::touch(2);
        bgfx::touch(3);

        // А здесь будет типо рендер всего дерева
        if (client.Root) {
            //std::cout << "[Client] Drawing root: "; 
            drawRoot(client.Root);
            //std::cout << "YUP ^.^" << std::endl;
        }

        bgfx::frame();
    }

    client.disconnect();
    bgfx::shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();

    //delete client;

    return 0;
}