#pragma once

#include <cstdint>
#include <vector>

struct ImageGray {
  int w = 0;
  int h = 0;
  std::vector<std::uint8_t> p;
};

struct ImageRGB {
  int w = 0;
  int h = 0;
  std::vector<std::uint8_t> p;
};

inline bool valid(const ImageGray& im) {
  return im.w > 0 && im.h > 0 && static_cast<std::size_t>(im.w) * static_cast<std::size_t>(im.h) == im.p.size();
}

inline bool valid(const ImageRGB& im) {
  return im.w > 0 && im.h > 0 &&
         static_cast<std::size_t>(im.w) * static_cast<std::size_t>(im.h) * 3u == im.p.size();
}
