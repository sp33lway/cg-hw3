#pragma once

#include "Geometry.h"

#include <array>
#include <vector>

struct Vertex {
  Vec3 world;   // храню положение в мире
  Vec3 normal;  // храню нормаль к поверхности в этой вершине
  Vec3 uv;      // храню координаты точки на текстуре
};

struct Triangle {
  std::array<Vertex, 3> vertices;
  bool hasUv;
};

struct Mesh {
  std::vector<Triangle> triangles;
  Vec3 center;
  float radius;
};

bool loadMesh(const char* path, Mesh& result);
