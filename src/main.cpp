#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>

#include "Geometry.h"
#include "Image.h"
#include "Mesh.h"
#include "Shaders.h"

namespace {
// рисую видимые пиксели одного треугольника в общий кадр
void rasterize(const std::array<ScreenVertex, 3>& triangle, Vec3 eye,
               const Texture* texture, Image& image);
}  // namespace

int main(int argc, char** argv) {
  // по умолчанию читаю model.obj и сохраняю результат в render.bmp
  const char* input = argc > 1 ? argv[1] : "model.obj";
  const char* output = argc > 2 ? argv[2] : "render.bmp";

  // собираю треугольники модели и узнаю её размер для камеры
  Mesh mesh{};
  if (!loadMesh(input, mesh)) {
    return 1;
  }

  // ищу tga с тем же именем, что у obj, либо беру путь из третьего аргумента
  std::filesystem::path texturePath(input);
  texturePath.replace_extension(".tga");
  if (argc > 3) {
    texturePath = argv[3];
  }
  Texture texture;
  if ((argc > 3 || std::filesystem::exists(texturePath)) &&
      !texture.load(texturePath)) {
    std::cerr << "Cannot read true-color TGA: " << texturePath << '\n';
    return 1;
  }

  const Vec3 center = mesh.center;
  const float radius = mesh.radius;
  Image image(640, 640);
  // ставлю камеру на расстоянии трёх радиусов и направляю её на центр модели
  const Camera camera{center + normalize({2, 1, 4}) * (3 * radius), center};
  const Matrix view = camera.view();
  const Matrix projection = camera.projection(
      static_cast<float>(image.width) / image.height, radius, 5 * radius);

  // сначала перевожу три вершины в координаты кадра, потом закрашиваю
  // треугольник
  for (const auto& triangle : mesh.triangles) {
    std::array<ScreenVertex, 3> screen{};
    for (int i = 0; i < 3; ++i) {
      screen[i] = vertexShader(triangle.vertices[i], view, projection,
                               image.width, image.height);
    }
    // использую текстуру там, где есть и картинка, и координаты uv
    const bool useTexture = triangle.hasUv && !texture.pixels.empty();
    rasterize(screen, camera.position, useTexture ? &texture : nullptr, image);
  }

  // сохраняю готовый цветовой буфер на диск
  if (!saveBmp(image, output)) {
    std::cerr << "Cannot write image: " << output << '\n';
    return 1;
  }
  std::cout << "Rendered " << mesh.triangles.size() << " triangles to "
            << output << '\n';
}

namespace {
// по знаку площади определяю, с какой стороны от ребра находится точка
float edge(const ScreenVertex& a, const ScreenVertex& b, float x, float y) {
  return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
}

void rasterize(const std::array<ScreenVertex, 3>& triangle, Vec3 eye,
               const Texture* texture, Image& image) {
  const auto& [a, b, c] = triangle;
  const float area = edge(a, b, c.x, c.y);
  // пропускаю треугольник с почти нулевой площадью, чтобы не делить на слишком
  // маленькое число
  if (std::abs(area) < 1e-6f) {
    return;
  }

  // перебираю только пиксели в прямоугольнике вокруг треугольника
  const int left =
      std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
  const int right = std::min(
      image.width - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));
  const int top =
      std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
  const int bottom = std::min(
      image.height - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));

  for (int y = top; y <= bottom; ++y) {
    for (int x = left; x <= right; ++x) {
      // беру центр пикселя и считаю три веса по отношению площадей
      const float u = edge(b, c, x + 0.5f, y + 0.5f) / area;
      const float v = edge(c, a, x + 0.5f, y + 0.5f) / area;
      const float w = edge(a, b, x + 0.5f, y + 0.5f) / area;
      // пропускаю пиксель с отрицательным весом, его центр снаружи треугольника
      if (u < 0 || v < 0 || w < 0) {
        continue;
      }

      // интерполирую глубину в ndc обычными экранными весами
      const float z = u * a.depth + v * b.depth + w * c.depth;
      const int index = y * image.width + x;
      // пропускаю фрагмент, если в буфере уже есть глубина ближе к камере или
      // на том же расстоянии
      if (z >= image.depth[index]) {
        continue;
      }

      // поправляю веса через 1/w, чтобы позиция, нормаль и uv учитывали
      // перспективу
      const float aw = u * a.invW;
      const float bw = v * b.invW;
      const float cw = w * c.invW;
      const float scale = 1 / (aw + bw + cw);
      const Vec3 world =
          (a.vertex.world * aw + b.vertex.world * bw + c.vertex.world * cw) *
          scale;
      const Vec3 normal =
          (a.vertex.normal * aw + b.vertex.normal * bw + c.vertex.normal * cw) *
          scale;
      // использую цвет текстуры, а без неё беру постоянный синий цвет
      Vec3 baseColor{0.38f, 0.66f, 0.82f};
      if (texture) {
        const Vec3 uv =
            (a.vertex.uv * aw + b.vertex.uv * bw + c.vertex.uv * cw) * scale;
        baseColor = texture->sample(uv);
      }
      // считаю свет и записываю цвет вместе с новой глубиной пикселя
      image.pixels[index] = fragmentShader(world, normal, eye, baseColor);
      image.depth[index] = z;
    }
  }
}
}  // namespace
