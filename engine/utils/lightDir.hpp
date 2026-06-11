#pragma once

#include <cmath>
#include <numbers>
#include "../structures/coords.hpp"

Vec3 lightDir(float n, int l) {
    // Возвращает такое типо такое типо да типо
    // n - цикл вращения. Пусть будет нормализован до единицы
    // А l - ну, на сколько градусов смещено солнце. На самом деле я без понятия, как это должно работать
    // Я знаю только самое классическое: синус - это Y, косинус - это X
    float x,y,z,b;
  
    float cycle = n*2.0f*std::numbers::pi_v<float>;
    float c = static_cast<float>(l) * std::numbers::pi_v<float> / 180;
    x = std::sin(cycle);
    b = std::cos(cycle);
    y = b * std::cos(c);
    z = b * std::sin(c);
  
    return {x,y,z};
}

// Хорошо, я узнал, как это реализуемо
// Я проверил заранее реализацию через Node.JS, и мне кажется, это работает
// На самом деле я никогда не понимал школьную геометрию, она стало моим натуральным врагом

// Цикл является нормализованным значением времени 