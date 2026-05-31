#pragma once

#include <bgfx/bgfx.h>
#include <fstream>

// Будем отсчитывать позицию относительно позиции самого исполняемого файла
// Фкнция есть внутри моего модуля
#include "../../engine/utils/get_executable_path.hpp"


bgfx::ShaderHandle loadShader(const char* _filename) {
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

    return BGFX_INVALID_HANDLE;
}

bgfx::ProgramHandle loadShaderProgram(const char* _vsName, const char* _fsName) {
    bgfx::ShaderHandle vsh = loadShader(_vsName);
    bgfx::ShaderHandle fsh = loadShader(_fsName);
    
    bgfx::ProgramHandle program = bgfx::createProgram(vsh, fsh, true);
    return program;
}