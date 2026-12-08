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
#include <bx/math.h>

#include <magic_enum.hpp>


bgfx::ViewId globalViewId = 0;
bgfx::ViewId usedViews = 0;
const uint8_t usingViewsForRendering = 14;


#include "GameClient.hpp"
#include "dump.hpp"

#include "idk/some.hpp"
#include "idk/values.hpp"

#include "idk/ClientMeshImport.hpp"

#include "rui/Init.hpp"
#include "rui/HandleRmlEvents.hpp"

#include "idk/TaskQueue.hpp"

#include "../engine/utils/crash_handler.hpp"

extern Instance* CRASH_HANDLER_ROOT_POINTER;

//typedef std::unordered_map<std::string, ImportedToMipuWorldModel> ImportedModelsMap;
//typedef std::unordered_map<std::string, std::vector<Mesh>> MeshMap;

extern bgfx::ProgramHandle shaderProgram;
extern bgfx::ProgramHandle lightProgram;
extern bgfx::ProgramHandle postProgram;
extern bgfx::ProgramHandle transparencyProgram;
extern bgfx::ProgramHandle shadowMapProgram;
extern bgfx::ProgramHandle AOProgram;
extern bgfx::ProgramHandle AOBLProgram;


const int WIDTH = 800;
const int HEIGHT = 450;

bool isInstancingSupported;

int drawableWidth, drawableHeight;
int winWidth, winHeight;

//MeshMap Meshes;

//ImportedModelsMap ImportedModels;
std::vector<Mesh> GeometricalPrimitives;

#include "idk/shaderloader.hpp"

MipuWorldAssetManager::Asset* blueNoiseAsset;

#include "idk/rootDrawer.hpp"
#include "idk/handleEvent.hpp"

#include "rui/RmlTextureDefferedLoader.hpp"
extern Rml::Context* gctx;


int main(int argc, char* argv[]) {
    std::set_terminate(crash_handler);

    // Чтение аргументов
    std::optional<std::string> addr = std::nullopt;

    ClientOutputBackend selectedBackend = ClientOutputBackend::Auto;
    if (argc > 1) {
        addr = std::string(argv[1]);
        if (addr.value() == "default") addr = std::nullopt;
    }
    if (argc > 2) {
        std::string backend = std::string(argv[2]);
        if (backend != "default") {
            auto result = magic_enum::enum_cast<ClientOutputBackend>(backend);
			if (result.has_value()) {
                selectedBackend = result.value();
            } else {
                auto entr = magic_enum::enum_entries<ClientOutputBackend>();
                std::cerr << "[Client] Missing backend '" << backend << "'" << ". Select one from this: ";
                for (const auto& [value, name] : entr) {
                    std::cerr << name.data() << " ";
                }
                std::cerr << std::endl;
                return 1;
            }
        };
    }


    // Инициализация SDL2 и bgfx
    // По умолчанию ставим автоматический выбор
    bgfx::RendererType::Enum rendererType = bgfx::RendererType::Count;

    // Но мы можем переопределить его в зависимости от ОС, чтобы выбрать самый современный API
#if defined(_WIN32)
        // В windows обычно bgfx работает предпочтительнее на DirectX
        rendererType = bgfx::RendererType::Direct3D11;
 
        switch(selectedBackend) {
            case(ClientOutputBackend::Auto):
            case(ClientOutputBackend::DirectX11):
                break;
            case(ClientOutputBackend::Vulkan):
                rendererType = bgfx::RendererType::Vulkan;
                break;
            case(ClientOutputBackend::DirectX12):
                std::cout << "[System] You're used DirectX12, but I dont recommend it to use. Use DirectX11 or Vulkan istead" << std::endl;
                rendererType = bgfx::RendererType::Direct3D12;
                break;
            case(ClientOutputBackend::OpenGL):
                rendererType = bgfx::RendererType::OpenGL;
                break;
            default:
                std::cout << "[System] WARNING!!!!! This backend is not supported for this platform(windows). Using DirectX11" << std::endl;
                break;
        }
#elif defined(__APPLE__)
        // У Apple только один Metal
        rendererType = bgfx::RendererType::Metal;

        if (selectedBackend != ClientOutputBackend::Auto) {
            std::cout << "[System] Unfortunality, Apple devices doesnt support any backends except Metal. Using Metal" << std::endl;
        }
#elif defined(__linux__)
        // На Linux лучше по умолчанию запускать Vulkan
        rendererType = bgfx::RendererType::Vulkan;

        if (selectedBackend == ClientOutputBackend::OpenGL) {
            rendererType = bgfx::RendererType::OpenGL;
        } else if (selectedBackend != ClientOutputBackend::Auto) {
            std::cout << "[System] WARNING!!!!! This backend is not supported for this platform(linux). Using Vulkan" << std::endl;
        }
#elif defined(__ANDROID__)
        // Ситуация такая же, что и с Android
        rendererType = bgfx::RendererType::Vulkan;

        if (selectedBackend == ClientOutputBackend::OpenGLES) {
            rendererType = bgfx::RendererType::OpenGLES;
        } else if (selectedBackend != ClientOutputBackend::Auto) {
            std::cout << "[System] WARNING!!!!! This backend is not supported for this platform(android). Using Vulkan" << std::endl;
        }
#endif

    SDL_SetMainReady();

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "[Client] Ctirical error:\n" << SDL_GetError() << "\n\n\nIt's so bad bc the core is not inisiliased :<\n" << std::endl;
        return 1;
    }


    // Если для bgfx выпал OpenGL, нужно его включить и для SDL2
    auto SDL_Flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    if (rendererType == bgfx::RendererType::OpenGL) {
        SDL_Flags |= SDL_WINDOW_OPENGL;
    }

    SDL_Window* window = SDL_CreateWindow(
        "MipuWorld",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        WIDTH, HEIGHT,
        SDL_Flags
    );


    SDL_SysWMinfo wminfo;
    SDL_VERSION(&wminfo.version);
    if (!SDL_GetWindowWMInfo(window, &wminfo)) {
        std::cerr << "[Client] Could not get WM info!" << std::endl;
        return 1;
    }

    SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
    SDL_GetWindowSize(window, &winWidth, &winHeight);
    float dpi_scale = dpi_scale = (float)drawableWidth / (float)winWidth;


    if (rendererType == bgfx::RendererType::OpenGL) {
        // Создаем контекст OpenGL через SDL2
        SDL_GLContext glContext = SDL_GL_CreateContext(window);
        
        if (!glContext) {
            std::cerr << "[Client] SDL Could not create OpenGL context: " << SDL_GetError() << std::endl;
            return 1;
        }
    }


    bgfx::Init init;
    init.type              = rendererType;
    init.resolution.width  = static_cast<uint32_t>(drawableWidth);
    init.resolution.height = static_cast<uint32_t>(drawableHeight);
    init.resolution.reset  = BGFX_RESET_VSYNC | BGFX_RESET_MSAA_X4;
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
    PosColTexCoordVertex::init();
    initiliazePrimitives(GeometricalPrimitives);
    initQuad();
    initializeUniformHandle();

    // Загрузка шейдеров
    // платформа автоматически определится
    loadShaders();

    

    //bgfx::setState(BGFX_STATE_DEFAULT);

    //bgfx::setViewRect(0, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
    //bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000FF /*0x1A233AFF*/, 1.0f, 0);

    bool quit = false;
    SDL_Event e;

    GameClient client(addr); // Инициализаия клиента

    auto asset = MipuWorldAssetManager::use("asset://bluenoise.png");
    blueNoiseAsset = asset.second;
    
    updateGBuffer(drawableWidth, drawableHeight);

    
    RmlUiInit(drawableWidth, drawableHeight, dpi_scale);
    
    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            auto key_modifier_state = RmlUiGetKeyModifierState();
            bool untakenByRml = true;

            if (e.type == SDL_QUIT) {
                quit = true;
            }
            else if (e.type == SDL_WINDOWEVENT && 
                    (e.window.event == SDL_WINDOWEVENT_RESIZED || e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                
                SDL_GetWindowSizeInPixels(window, &drawableWidth, &drawableHeight);
                
                bgfx::reset(
                    static_cast<uint32_t>(drawableWidth), static_cast<uint32_t>(drawableHeight), 
                    BGFX_RESET_VSYNC | BGFX_RESET_MSAA_X4
                );
                bgfx::setViewRect(0, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
                
                if (drawableWidth != 0 && drawableHeight != 0) {
                    dpi_scale = (float)drawableWidth / (float)winWidth;

                    updateGBuffer(drawableWidth, drawableHeight);
                    gctx->SetDimensions({drawableWidth, drawableHeight});
                    gctx->SetDensityIndependentPixelRatio(dpi_scale);
                }
            }
            else if (e.type == SDL_KEYDOWN) {
                if (!e.key.repeat && e.key.keysym.scancode == SDL_SCANCODE_TAB) {
                    // dump.hpp
                    std::string d = makeDump(client);
                    createDumpFile(d);
                }
            }

            // Вызов Rml
            HandleRmlEvents(gctx, e, untakenByRml, key_modifier_state);
            if (RmlTextureDefferedLoader::u) {
                for (int i = 0; i < gctx->GetNumDocuments(); ++i) {
                    gctx->GetDocument(i)->ReloadStyleSheet();
                }
                RmlTextureDefferedLoader::u = false;
            }

            // idk/handleEvent.hpp
            if (untakenByRml) handleEvent(e, &client); // Передача событий уже на игровой мир
        }
        client.tick(); // Время с прошлого тика dt определяется внутри класса автоматически
        CRASH_HANDLER_ROOT_POINTER = client.Root;

        TaskQueue::tick(); // ЖЕЛАТЕЛЬНО ДО РЕНДЕРА

        // Рендер
        PlayerCamera* Camera = static_cast<PlayerCamera*>(client.CameraInstance); // Вообще, объявлен как Instance*. PlayerCamra от него наследован
        

        // А здесь будет типо рендер всего дерева
        if (client.Root && drawableWidth != 0 && drawableHeight != 0) {
            drawRoot(client.Root, Camera);
        } else {
            // Фалбек
            float ortho[16];
            bx::mtxOrtho(ortho,
             0.0f, (float)drawableWidth,
             (float)drawableHeight, 0.0f, 
             0.0f, 1000.0f,
             0.0f,
             bgfx::getCaps()->homogeneousDepth,
             bx::Handedness::Left);
        
            bgfx::setViewTransform(globalViewId, nullptr, ortho);
            bgfx::setViewFrameBuffer(globalViewId, BGFX_INVALID_HANDLE);
            bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
        }
        // ui, нативный ui

        float aaaaa[16];
        bx::mtxOrtho(aaaaa,
            0.0f,
            (float)drawableWidth,
            (float)drawableHeight,
            0.0f,0.0f,
            1000.0f,
            0.0f,
            bgfx::getCaps()->homogeneousDepth,
            bx::Handedness::Left
        );
        globalViewId++;
        bgfx::setViewTransform(globalViewId, nullptr, aaaaa);
        bgfx::setViewFrameBuffer(globalViewId, BGFX_INVALID_HANDLE);
        bgfx::setViewRect(globalViewId, 0, 0, uint16_t(drawableWidth), uint16_t(drawableHeight));
        
        gctx->Update();
        gctx->Render();
        
        // Очистка висячих view
        //if (globalViewId != usedViews) std::cout << "[Client] globalViewId " << globalViewId << " usedViews " << usedViews << std::endl;
        
        for (bgfx::ViewId i = globalViewId; i < usedViews; ++i) {
            bgfx::resetView(i);
        }



        bgfx::frame();

        usedViews = globalViewId;
        globalViewId = 0;
    }

    client.disconnect();
    Rml::Shutdown();
    MipuWorldAssetManager::freeAllAssets();
    bgfx::shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();

    //delete client;

    return 0;
}