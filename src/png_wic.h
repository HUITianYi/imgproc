#pragma once

#include <string>

#include "image.h"

bool load_png(const std::string &path, ImageGray &out_gray, ImageRGB &out_rgb, std::string &err);
bool save_png_gray(const std::string &path, const ImageGray &im, std::string &err);
bool save_png_rgb(const std::string &path, const ImageRGB &im, std::string &err);
