#include "pnm.h"

#include <cctype>
#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

static bool read_token(std::istream &is, std::string &out)
{
    out.clear();
    while (true)
    {
        int c = is.peek();
        if (c == EOF)
            return false;
        if (std::isspace(static_cast<unsigned char>(c)))
        {
            is.get();
            continue;
        }
        if (c == '#')
        {
            std::string line;
            std::getline(is, line);
            continue;
        }
        break;
    }
    while (true)
    {
        int c = is.peek();
        if (c == EOF)
            break;
        if (std::isspace(static_cast<unsigned char>(c)) || c == '#')
            break;
        out.push_back(static_cast<char>(is.get()));
    }
    return !out.empty();
}

static bool parse_int(const std::string &s, int &out)
{
    if (s.empty())
        return false;
    long long v = 0;
    for (char ch : s)
    {
        if (ch < '0' || ch > '9')
            return false;
        v = v * 10 + (ch - '0');
        if (v > std::numeric_limits<int>::max())
            return false;
    }
    out = static_cast<int>(v);
    return true;
}

bool load_pnm(const std::string &path, ImageGray &out_gray, ImageRGB &out_rgb, std::string &err)
{
    out_gray = {};
    out_rgb = {};
    err.clear();

    std::ifstream f(path, std::ios::binary);
    if (!f)
    {
        err = "failed to open input";
        return false;
    }

    std::string magic, sw, sh, smax;
    if (!read_token(f, magic) || !read_token(f, sw) || !read_token(f, sh) || !read_token(f, smax))
    {
        err = "invalid header";
        return false;
    }

    int w = 0, h = 0, maxv = 0;
    if (!parse_int(sw, w) || !parse_int(sh, h) || !parse_int(smax, maxv))
    {
        err = "invalid size/maxval";
        return false;
    }
    if (w <= 0 || h <= 0)
    {
        err = "non-positive size";
        return false;
    }
    if (maxv != 255)
    {
        err = "only maxval=255 supported";
        return false;
    }

    int c = f.get();
    if (c == EOF)
    {
        err = "missing pixel data";
        return false;
    }
    if (!std::isspace(static_cast<unsigned char>(c)))
        f.unget();

    if (magic == "P5")
    {
        std::vector<std::uint8_t> buf(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
        f.read(reinterpret_cast<char *>(buf.data()), static_cast<std::streamsize>(buf.size()));
        if (!f)
        {
            err = "unexpected EOF in pixel data";
            return false;
        }
        out_gray.w = w;
        out_gray.h = h;
        out_gray.p = std::move(buf);
        return true;
    }

    if (magic == "P6")
    {
        std::vector<std::uint8_t> buf(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 3u);
        f.read(reinterpret_cast<char *>(buf.data()), static_cast<std::streamsize>(buf.size()));
        if (!f)
        {
            err = "unexpected EOF in pixel data";
            return false;
        }
        out_rgb.w = w;
        out_rgb.h = h;
        out_rgb.p = std::move(buf);
        return true;
    }

    err = "unsupported magic (only P5/P6)";
    return false;
}

bool save_pgm(const std::string &path, const ImageGray &im, std::string &err)
{
    err.clear();
    if (!valid(im))
    {
        err = "invalid image";
        return false;
    }
    std::ofstream f(path, std::ios::binary);
    if (!f)
    {
        err = "failed to open output";
        return false;
    }
    f << "P5\n"
      << im.w << " " << im.h << "\n255\n";
    f.write(reinterpret_cast<const char *>(im.p.data()), static_cast<std::streamsize>(im.p.size()));
    if (!f)
    {
        err = "failed to write pixel data";
        return false;
    }
    return true;
}

bool save_ppm(const std::string &path, const ImageRGB &im, std::string &err)
{
    err.clear();
    if (!valid(im))
    {
        err = "invalid image";
        return false;
    }
    std::ofstream f(path, std::ios::binary);
    if (!f)
    {
        err = "failed to open output";
        return false;
    }
    f << "P6\n"
      << im.w << " " << im.h << "\n255\n";
    f.write(reinterpret_cast<const char *>(im.p.data()), static_cast<std::streamsize>(im.p.size()));
    if (!f)
    {
        err = "failed to write pixel data";
        return false;
    }
    return true;
}
