#pragma once

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/euler_angles.hpp>

#include "shaderloader.hpp"
#include "values.hpp"

#include "../../engine/instance/Instance.hpp"
#include "../../engine/structures/color.hpp"
#include "../../engine/structures/coords.hpp"

extern MeshMap Meshes; 
extern bgfx::ProgramHandle shaderProgram;

void DrawPart(Instance* Part) {
    CFrame cf = std::get<CFrame>(Part->getCorrectlyProperty("CFrame"));
    Vec3 scale = std::get<Vec3>(Part->getCorrectlyProperty("Size"));
    Color4 color = std::get<Color4>(Part->getCorrectlyProperty("Color"));
    int primitiveType = std::get<int>(Part->getCorrectlyProperty("Shape"));

    glm::mat4 m = cf.toMat4();
    m = glm::scale(m, glm::vec3(scale.x/2, scale.y/2, scale.z/2));

    bgfx::setTransform(glm::value_ptr(m));

    float rawColor[4] = {
        color.r/255.0f,
        color.g/255.0f,
        color.b/255.0f,
        color.a/255.0f
    };
    bgfx::setUniform(u_color, rawColor);



    if (false) {
        // Здесь логика других наследников парта
    } else {
        // А вот здесь совсем примитивные (Part и BasePart)
        auto& primitives = Meshes.at("Primitive");
        int i = primitiveType >= primitives.size() ? 0 : primitiveType;
        primitives[i].draw(0);
    }

    
    bgfx::setState(
      BGFX_STATE_WRITE_RGB
               | BGFX_STATE_WRITE_A
               | BGFX_STATE_WRITE_Z
               | BGFX_STATE_DEPTH_TEST_LESS
               | BGFX_STATE_CULL_CCW
               | BGFX_STATE_BLEND_ALPHA
    );

    bgfx::submit(0, shaderProgram);
}

void DrawLightning(Instance* Lightning) {
    float lightDirection[3] = {0.0f, 0.0f, 0.0f};
    bgfx::setUniform(u_lightDir, lightDirection);
}

void DrawWorld(Instance* World) {
    for (auto* child : World->children) {
        if (child->isA("BasePart")) {
            DrawPart(child);
        };
        DrawWorld(child);
    }
}

void drawRoot(Instance* Root) {
    for (auto* child : Root->children) {
        if (child->isA("Lightning")) {
            DrawLightning(child);
            break;
        }
    }
    for (auto* child : Root->children) {
        if (child->isA("World")) {
            DrawWorld(child);
            break;
        };
    }
}