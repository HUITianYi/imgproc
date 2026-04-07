#pragma once

#include <cstdint>

#include "image.h"

ImageGray rgb_to_gray(const ImageRGB &rgb);

ImageGray gaussian3x3_gray(const ImageGray &g);
ImageRGB gaussian3x3_rgb(const ImageRGB &rgb);

ImageGray sobel_edges(const ImageGray &g, int threshold);
ImageRGB sharpen3x3(const ImageRGB &rgb);
ImageRGB unsharp_mask(const ImageRGB &rgb, int amount_percent, int blur_passes);
ImageRGB unsharp_mask3x3(const ImageRGB &rgb, int amount_percent);

ImageGray hist_equalize_gray(const ImageGray &g);
ImageRGB hist_equalize_luma(const ImageRGB &rgb);
