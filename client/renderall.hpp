#pragma once

#include <raylib.h>
#include <raymath.h> // Нужен для работы с матрицами
#include <optional>

#include "../engine/structures/coords.hpp"
#include "../engine/structures/color.hpp"
#include "../engine/instance/Instance.hpp"


void DrawPart(Instance& BasePart, Mesh& cubeMesh, Material& cubeMat) {
    Color4 color = std::get<Color4>(BasePart.getCorrectlyProperty("Color"));
    CFrame cf = std::get<CFrame>(BasePart.getCorrectlyProperty("CFrame"));
    Vec3 size = std::get<Vec3>(BasePart.getCorrectlyProperty("Size"));
    Vec3 pos = cf.position;
    Rotation rot = cf.rotation;

    if (BasePart.isA("Part")) {
        // Самый простейший Part

        //DrawCube({ 0, 0, 0 }, 2.0f, 2.0f, 2.0f, RED);
        //DrawCube({ cf.position.x, cf.position.y, cf.position.z }, 2.0f, 2.0f, 2.0f, RED);
        // Позиция, размер (width, height, length), угол, ось вращения, цвет
        /*DrawCubeEx(
            { cf.position.x, cf.position.y, cf.position.z },
            { size.x, size.y, size.z },
            45.0f,
            { cf.rotation.yaw, cf.rotation.pitch, cf.rotation.roll },
            { color.r, color.g, color.b, color.a }
        );*/

        // Google Search AI Mode выдал базу и решил, что мне нужны матрицы. Чтож, пускай так и будет
        // 1. Создаем матрицы
        Matrix matScale = MatrixScale(size.x, size.y, size.z);
        Matrix matRotation = MatrixRotateXYZ({ 
            rot.pitch * DEG2RAD, 
            rot.yaw * DEG2RAD, 
            rot.roll * DEG2RAD 
        });
        Matrix matTranslation = MatrixTranslate(pos.x, pos.y, pos.z);

        // 2. Объединяем их ПРАВИЛЬНО (в raylib порядок слева направо: Scale * Rotation * Translation)
        Matrix finalMatrix = MatrixMultiply(MatrixMultiply(matScale, matRotation), matTranslation);

        // 3. Подготовка материала (важно обновлять цвет перед отрисовкой)
        //Mesh cubeMesh = GenMeshCube(1.0f, 1.0f, 1.0f);
        //Material cubeMat = LoadMaterialDefault();
        cubeMat.maps[MATERIAL_MAP_DIFFUSE].color = { 
            (unsigned char)color.r,
            (unsigned char)color.g,
            (unsigned char)color.b,
            (unsigned char)color.a
        };

        // 4. Отрисовка
        DrawMesh(cubeMesh, cubeMat, finalMatrix);

    }
};


void drawSky(Instance& Lightning) {
    Color4 SkyColor = std::get<Color4>(Lightning.getCorrectlyProperty("SkyColor"));
    ClearBackground(
        {
            (unsigned char)SkyColor.r,
            (unsigned char)SkyColor.g,
            (unsigned char)SkyColor.b,
            (unsigned char)SkyColor.a
        }
    );
};


void drawScene(Instance& World, Mesh& cubeMesh, Material& cubeMat) {
    for (Instance* const child : World.children) {
        if (child->isA("BasePart")) DrawPart(*child, cubeMesh, cubeMat);
        if (child->isA("Lightning")) drawSky(*child);
    }
};

void drawRoot(Instance& Root, Mesh& cubeMesh, Material& cubeMat) {
    for (Instance* const child : Root.children) {
        if (child->isA("Lightning")) {
            drawSky(*child);
            break;
        }
    }
    for (Instance* const child : Root.children) {
        if (child->isA("World")) {
            drawScene(*child, cubeMesh, cubeMat);
            break;
        }
    }
};
