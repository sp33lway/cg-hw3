#pragma once

#include "Image.h"
#include "Mesh.h"

struct ScreenVertex {
  Vertex vertex;           // сохраняю исходные данные вершины для расчёта пикселей
  float x, y, depth, invW;  // храню позицию в кадре, глубину и 1/w для интерполяции
};

ScreenVertex vertexShader(Vertex vertex, const Matrix& view,
                          const Matrix& projection, int width, int height);
Color fragmentShader(Vec3 world, Vec3 normal, Vec3 eye, Vec3 baseColor);
