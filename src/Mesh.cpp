#include "Mesh.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <algorithm>
#include <iostream>
#include <utility>

namespace {
Vec3 fromAssimp(const aiVector3D& v) { return {v.x, v.y, v.z}; }
}  // ограничиваю видимость вспомогательных функций этим файлом

bool loadMesh(const char* path, Mesh& result) {
  // прошу assimp разбить многоугольники на треугольники и достроить отсутствующие нормали
  Assimp::Importer importer;
  const aiScene* scene = importer.ReadFile(
      path, aiProcess_Triangulate | aiProcess_GenSmoothNormals);
  if (!scene || !scene->HasMeshes()) {
    std::cerr << "Cannot load mesh: " << path << '\n'
              << importer.GetErrorString() << '\n';
    return false;
  }

  std::vector<Triangle> triangles;
  // запоминаю минимальные и максимальные координаты модели по каждой оси
  Vec3 low{}, high{};
  for (unsigned i = 0; i < scene->mNumMeshes; ++i) {
    const aiMesh& mesh = *scene->mMeshes[i];
    if (!mesh.HasNormals()) {
      continue;
    }
    for (unsigned j = 0; j < mesh.mNumFaces; ++j) {
      const aiFace& face = mesh.mFaces[j];
      if (face.mNumIndices != 3) {
        continue;
      }

      // беру по индексам грани позицию, нормаль и uv каждого из трёх углов
      Triangle triangle{{}, mesh.HasTextureCoords(0)};
      for (unsigned k = 0; k < 3; ++k) {
        const unsigned index = face.mIndices[k];
        const Vec3 p = fromAssimp(mesh.mVertices[index]);
        if (triangles.empty() && k == 0) {
          low = high = p;
        }
        low = {std::min(low.x, p.x), std::min(low.y, p.y),
               std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y),
                std::max(high.z, p.z)};
        const Vec3 uv =
            triangle.hasUv ? fromAssimp(mesh.mTextureCoords[0][index]) : Vec3{};
        triangle.vertices[k] = {p, fromAssimp(mesh.mNormals[index]), uv};
      }
      triangles.push_back(triangle);
    }
  }

  // вычисляю центр и половину диагонали коробки, чтобы камера охватила всю модель
  const Vec3 center = (low + high) * 0.5f;
  const Vec3 halfSize = high - center;
  const float radius = std::sqrt(dot(halfSize, halfSize));
  if (triangles.empty() || !(radius > 0) || !std::isfinite(radius)) {
    std::cerr << "The model has no renderable geometry.\n";
    return false;
  }
  result = {std::move(triangles), center, radius};
  return true;
}
