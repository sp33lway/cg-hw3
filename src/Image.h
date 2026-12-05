#pragma once

#include "Geometry.h"

#include <cstdint>
#include <filesystem>
#include <vector>

struct Color {
  std::uint8_t r, g, b;
};

struct Image {
  int width, height;
  std::vector<Color> pixels;  // храню цвет каждого пикселя
  std::vector<float> depth;   // храню глубину ближайшего фрагмента в этом же пикселе

  Image(int w, int h);
};

bool saveBmp(const Image& image, const char* path);

struct Texture {
  int width = 0;
  int height = 0;
  bool topOrigin = false;
  bool rightOrigin = false;
  std::vector<Color> pixels;

  // загружаю tga в память, чтобы затем брать цвет по uv
  bool load(const std::filesystem::path& path);
  Vec3 sample(Vec3 uv) const;
};
