#include "Shaders.h"

#include <algorithm>
#include <cmath>

ScreenVertex vertexShader(Vertex vertex, const Matrix& view,
                          const Matrix& projection, int width, int height) {
  // считаю координаты из obj мировыми, потому что матрица модели единичная
  const Vec3 p = vertex.world;
  // сначала перевожу точку в координаты камеры, потом применяю проекцию
  const Vec4 clip = projection * (view * Vec4{p.x, p.y, p.z, 1});
  const float invW = 1 / clip.w;
  // делю координаты на w, перевожу x и y в пиксели и учитываю, что ось y кадра идёт вниз
  return {vertex, (clip.x * invW + 1) * width / 2,
          (1 - clip.y * invW) * height / 2, clip.z * invW, invW};
}

Color fragmentShader(Vec3 world, Vec3 normal, Vec3 eye, Vec3 baseColor) {
  // нормализую нормаль после интерполяции, чтобы вернуть ей длину 1
  const Vec3 n = normalize(normal);
  const Vec3 light = normalize({-1, 2, 2});  // задаю направление к источнику света
  const Vec3 toEye = normalize(eye - world);
  // считаю рассеянный свет ярче там, где поверхность сильнее повёрнута к источнику
  const float diffuse = std::max(0.0f, dot(n, light));
  float specular = 0;
  // добавляю блик на освещённой стороне и усиливаю его, когда отражённый луч направлен к камере
  if (diffuse > 0) {
    const Vec3 reflected = n * (2 * diffuse) - light;
    specular = std::pow(std::max(0.0f, dot(reflected, toEye)), 24.0f);
  }

  // умножаю цвет текстуры на сумму фонового и рассеянного света, затем добавляю блик
  const float surface = 0.18f + 0.72f * diffuse;
  const float highlight = 0.35f * specular;
  // ограничиваю яркость и перевожу каждый канал из 0–1 в 0–255
  const auto channel = [&](float base) {
    return static_cast<std::uint8_t>(
        255 * std::clamp(base * surface + highlight, 0.0f, 1.0f));
  };
  return {channel(baseColor.x), channel(baseColor.y), channel(baseColor.z)};
}
