#pragma once

#include <string>

#include "image.h"

bool load_pnm(const std::string &path, ImageGray &out_gray, ImageRGB &out_rgb, std::string &err);
bool save_pgm(const std::string &path, const ImageGray &im, std::string &err);
bool save_ppm(const std::string &path, const ImageRGB &im, std::string &err);
