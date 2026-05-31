#pragma once

#include <bgfx/bgfx.h>


bgfx::UniformHandle u_color = BGFX_INVALID_HANDLE;
bgfx::UniformHandle u_lightDir = BGFX_INVALID_HANDLE;

void initializeUniformHandle() {
    u_color = bgfx::createUniform("u_color", bgfx::UniformType::Vec4);
    u_color = bgfx::createUniform("u_lightDir", bgfx::UniformType::Vec3);
}