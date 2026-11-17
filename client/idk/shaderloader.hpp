#pragma once

#include <bgfx/bgfx.h>
#include <fstream>
#include <string>

// Будем отсчитывать позицию относительно позиции самого исполняемого файла
// Фкнция есть внутри моего модуля
#include "../../engine/utils/get_executable_path.hpp"



bgfx::ProgramHandle shaderProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle lightProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle postProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle transparencyProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle shadowMapProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle AOProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle AOBLProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle finalProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle upSampleProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle blurProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle downSampleProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle brightPassProgram = BGFX_INVALID_HANDLE;
bgfx::ProgramHandle RmlUiRenderProgram = BGFX_INVALID_HANDLE;


// Загрузка шейдера
inline bgfx::ShaderHandle loadShader(const char* _filename) {
    auto dir = get_executable_path() / _filename;

    std::ifstream file(dir.string(), std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "[Shader] Failed to open shader file: " << _filename << std::endl;
        return BGFX_INVALID_HANDLE;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    const bgfx::Memory* mem = bgfx::alloc(static_cast<uint32_t>(size));
    if (file.read(reinterpret_cast<char*>(mem->data), size)) {
        return bgfx::createShader(mem);
    }

    // Потенциальная утечка памяти
    bgfx::makeRef(mem->data, mem->size); 
    return BGFX_INVALID_HANDLE;
}



inline const char* getShaderDir() {
    switch (bgfx::getRendererType()) {
        case bgfx::RendererType::Direct3D11: return "dx11";
        case bgfx::RendererType::Direct3D12: return "dx12";
        case bgfx::RendererType::Vulkan:     return "vulkan";
        case bgfx::RendererType::OpenGLES:   return "opengl_es";
        case bgfx::RendererType::OpenGL:     return "opengl";
        case bgfx::RendererType::Metal:      return "metal";
        default:                             return "vulkan"; // Аномальный случай
    }
}

inline bgfx::ProgramHandle loadShaderProgram(const std::string& v, const std::string& f) {
    const char* _vsName = v.c_str();
    const char* _fsName = f.c_str();

    bgfx::ShaderHandle vsh = loadShader(_vsName);
    bgfx::ShaderHandle fsh = loadShader(_fsName);
    
    bgfx::ProgramHandle program = bgfx::createProgram(vsh, fsh, true);
    return program;
}

// Загрузка всех шейдеров
// Перенесено в функцию
inline void loadShaders() {
    // Я не знаю, как склеивать C-строки
    // поэтому возьму std::string

    #define LOADSHDR(VAR, VERTEX, FRAGMENT) \
        VAR = loadShaderProgram(path+#VERTEX, path+#FRAGMENT); \
        std::cout << "\n - " << #VAR << ":" << (bgfx::isValid(VAR) ? " OK" : " !!!!! NOT OK !!!!!")

    std::string path = "shaders/";
    path += std::string(getShaderDir()) + "/";

    std::cout << "\n\n\n[Client] Loading shaders:";

    LOADSHDR(shaderProgram, vs_simple.bin, fs_simple.bin);
    LOADSHDR(lightProgram, vs_3d_simple.bin, fs_3d_light.bin);
    LOADSHDR(postProgram, vs_2d_simple.bin, fs_post.bin);
    LOADSHDR(transparencyProgram, vs_simple.bin, fs_transparency.bin);
    LOADSHDR(shadowMapProgram, vs_3d_simple1.bin, fs_depth_only.bin);
    LOADSHDR(AOProgram, vs_2d_simple.bin, fs_ao.bin);
    LOADSHDR(AOBLProgram, vs_2d_simple.bin, fs_aobl.bin);
    LOADSHDR(finalProgram, vs_2d_simple.bin, fs_final.bin);
    LOADSHDR(upSampleProgram, vs_2d_simple.bin, fs_upsample.bin);
    LOADSHDR(blurProgram, vs_2d_simple.bin, fs_blur.bin);
    LOADSHDR(downSampleProgram, vs_2d_simple.bin, fs_downsample.bin);
    LOADSHDR(brightPassProgram, vs_2d_simple.bin, fs_brightpass.bin);
    LOADSHDR(RmlUiRenderProgram, vs_rmlui.bin, fs_rmlui.bin);

    std::cout << "\nHope that all shahers is OK :< \n\n" << std::endl;

    #undef LOADSHDR
}