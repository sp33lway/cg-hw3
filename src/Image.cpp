#include "Image.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>

// задаю тёмный фон и бесконечную глубину, чтобы первый фрагмент прошёл проверку
Image::Image(int w, int h)
    : width(w),
      height(h),
      pixels(w * h, {18, 20, 24}),
      depth(w * h, std::numeric_limits<float>::infinity()) {}

bool saveBmp(const Image& image, const char* path) {
  std::ofstream file(path, std::ios::binary);
  // записываю целые числа в bmp младшим байтом вперёд
  const auto writeLE = [&](std::uint32_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) {
      file.put(static_cast<char>((value >> (8 * i)) & 0xff));
    }
  };

  // дополняю каждую строку bmp до количества байтов, кратного четырём
  const int rowBytes = image.width * 3;
  const int padding = (4 - rowBytes % 4) % 4;
  const int dataSize = (rowBytes + padding) * image.height;
  file.write("BM", 2);
  writeLE(54 + dataSize, 4);
  writeLE(0, 4);
  writeLE(54, 4);  // указываю смещение до первого пикселя в файле
  writeLE(40, 4);  // указываю размер заголовка с параметрами картинки
  writeLE(image.width, 4);
  writeLE(image.height, 4);
  writeLE(1, 2);   // указываю одну цветовую плоскость
  writeLE(24, 2);  // указываю 24 бита на пиксель
  writeLE(0, 4);   // записываю без сжатия
  writeLE(dataSize, 4);
  for (int i = 0; i < 4; ++i) {
    writeLE(0, 4);
  }

  // записываю строки снизу вверх, потому что высота bmp положительная, и пишу цвет в порядке bgr
  for (int y = image.height - 1; y >= 0; --y) {
    for (int x = 0; x < image.width; ++x) {
      const Color pixel = image.pixels[y * image.width + x];
      file.put(static_cast<char>(pixel.b));
      file.put(static_cast<char>(pixel.g));
      file.put(static_cast<char>(pixel.r));
    }
    writeLE(0, padding);
  }

  file.close();
  return static_cast<bool>(file);
}

bool Texture::load(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary);
  // читаю размер, формат и ориентацию картинки из первых 18 байтов tga
  std::array<unsigned char, 18> header{};
  if (!file.read(reinterpret_cast<char*>(header.data()), header.size())) {
    return false;
  }

  // проверяю тип tga, где 10 означает сжатие rle, а 2 — цвета без сжатия
  const bool rle = header[2] == 10;
  const int bytesPerPixel = header[16] / 8;
  width = header[12] + 256 * header[13];
  height = header[14] + 256 * header[15];
  topOrigin = (header[17] & 0x20) != 0;
  rightOrigin = (header[17] & 0x10) != 0;
  if (header[1] != 0 || (!rle && header[2] != 2) ||
      (header[16] != 24 && header[16] != 32) || width == 0 || height == 0 ||
      (header[17] & 0xc0) != 0) {
    return false;
  }
  file.ignore(header[0]);  // пропускаю необязательный идентификатор картинки

  const auto pixelCount = static_cast<std::size_t>(width) * height;
  while (pixels.size() < pixelCount) {
    const int packet = rle ? file.get() : 0;
    if (packet == std::char_traits<char>::eof()) {
      return false;
    }
    // прибавляю единицу к значению младших семи бит, чтобы получить число пикселей в пакете
    const int count = (packet & 0x7f) + 1;
    if (static_cast<std::size_t>(count) > pixelCount - pixels.size()) {
      return false;
    }

    // по старшему биту определяю, надо ли повторить один цвет несколько раз
    const bool repeated = (packet & 0x80) != 0;
    const int samples = repeated ? 1 : count;
    for (int i = 0; i < samples; ++i) {
      std::array<unsigned char, 4> bgra{};
      if (!file.read(reinterpret_cast<char*>(bgra.data()), bytesPerPixel)) {
        return false;
      }
      // читаю цвета в порядке bgr, а в памяти храню rgb
      pixels.insert(pixels.end(), repeated ? count : 1,
                    {bgra[2], bgra[1], bgra[0]});
    }
  }
  return true;
}

Vec3 Texture::sample(Vec3 uv) const {
  // перевожу uv в индекс текселя и ограничиваю его границами картинки
  const auto texel = [](float value, int size) {
    return std::min(static_cast<int>(std::clamp(value, 0.0f, 1.0f) * size),
                    size - 1);
  };
  int x = texel(uv.x, width);
  int y = texel(uv.y, height);
  // считаю uv от нижнего левого угла и учитываю порядок хранения tga из заголовка
  if (rightOrigin) {
    x = width - 1 - x;
  }
  if (topOrigin) {
    y = height - 1 - y;
  }
  const Color pixel = pixels[static_cast<std::size_t>(y) * width + x];
  // привожу значения цвета к диапазону от нуля до единицы для расчёта освещения
  return {pixel.r / 255.0f, pixel.g / 255.0f, pixel.b / 255.0f};
}
