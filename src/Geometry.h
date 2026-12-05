#pragma once

#include <array>
#include <cmath>

// храню позицию или направление в трёх компонентах, для uv использую только x и y
struct Vec3 {
  float x, y, z;

  Vec3 operator+(Vec3 b) const { return {x + b.x, y + b.y, z + b.z}; }
  Vec3 operator-(Vec3 b) const { return {x - b.x, y - b.y, z - b.z}; }
  Vec3 operator*(float k) const { return {x * k, y * k, z * k}; }
};

// нахожу косинус угла между единичными векторами через скалярное произведение
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// получаю вектор, перпендикулярный обоим входным
inline Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

// делю на длину, чтобы сохранить направление и получить единичный вектор
inline Vec3 normalize(Vec3 v) {
  const float length = std::sqrt(dot(v, v));
  return length > 0 ? v * (1 / length) : Vec3{};
}

// добавляю компоненту w для переноса и перспективы
struct Vec4 {
  float x, y, z, w;
};

using Matrix = std::array<std::array<float, 4>, 4>;

inline Vec4 operator*(const Matrix& m, Vec4 v) {
  const std::array<float, 4> input{v.x, v.y, v.z, v.w};
  std::array<float, 4> output{};
  // вычисляю каждую компоненту результата по одной строке матрицы
  for (int row = 0; row < 4; ++row) {
    for (int column = 0; column < 4; ++column) {
      output[row] += m[row][column] * input[column];
    }
  }
  return {output[0], output[1], output[2], output[3]};
}

struct Camera {
  Vec3 position;  // храню положение камеры
  Vec3 target;    // задаю точку, на которую смотрит камера

  Matrix view() const;
  Matrix projection(float aspect, float nearPlane, float farPlane) const;
};

inline Matrix Camera::view() const {
  // строю три перпендикулярные оси камеры — назад, вправо и вверх
  const Vec3 back = normalize(position - target);
  const Vec3 right = normalize(cross({0, 1, 0}, back));
  const Vec3 up = cross(back, right);
  // меняю базис первыми тремя столбцами, а последним учитываю положение камеры
  return {{{right.x, right.y, right.z, -dot(right, position)},
           {up.x, up.y, up.z, -dot(up, position)},
           {back.x, back.y, back.z, -dot(back, position)},
           {0, 0, 0, 1}}};
}

inline Matrix Camera::projection(float aspect, float nearPlane, float farPlane) const {
  const float f =
      1 / std::tan(0.3926990817f);  // делю единицу на тангенс половины вертикального угла обзора 45°
  // сохраняю пропорции кадра и задаю глубину между ближней и дальней плоскостями
  // получаю w = -z камеры в последней строке, чтобы после деления дальние точки выглядели ближе к центру кадра
  return {{{f / aspect, 0, 0, 0},
           {0, f, 0, 0},
           {0, 0, -(farPlane + nearPlane) / (farPlane - nearPlane),
            -2 * farPlane * nearPlane / (farPlane - nearPlane)},
           {0, 0, -1, 0}}};
}
