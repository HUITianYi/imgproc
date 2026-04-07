#include "filters.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

static inline std::uint8_t clamp_u8(int v)
{
    if (v < 0)
        return 0;
    if (v > 255)
        return 255;
    return static_cast<std::uint8_t>(v);
}

static inline std::uint8_t clamp_u8f(float v)
{
    if (v < 0.0f)
        return 0;
    if (v > 255.0f)
        return 255;
    return static_cast<std::uint8_t>(std::lround(v));
}

ImageGray gaussian3x3_gray(const ImageGray &g)
{
    ImageGray out;
    if (!valid(g))
        return out;
    out.w = g.w;
    out.h = g.h;
    out.p.resize(g.p.size());

    const int w = g.w;
    const int h = g.h;
    auto at = [&](int x, int y) -> int
    {
        if (x < 0)
            x = 0;
        if (x >= w)
            x = w - 1;
        if (y < 0)
            y = 0;
        if (y >= h)
            y = h - 1;
        return g.p[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)];
    };

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            int s = 0;
            s += at(x - 1, y - 1);
            s += 2 * at(x, y - 1);
            s += at(x + 1, y - 1);
            s += 2 * at(x - 1, y);
            s += 4 * at(x, y);
            s += 2 * at(x + 1, y);
            s += at(x - 1, y + 1);
            s += 2 * at(x, y + 1);
            s += at(x + 1, y + 1);
            s = (s + 8) >> 4;
            out.p[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] = clamp_u8(s);
        }
    }
    return out;
}

ImageRGB gaussian3x3_rgb(const ImageRGB &rgb)
{
    ImageRGB out;
    if (!valid(rgb))
        return out;
    out.w = rgb.w;
    out.h = rgb.h;
    out.p.resize(rgb.p.size());

    const int w = rgb.w;
    const int h = rgb.h;
    auto idx = [&](int x, int y) -> std::size_t
    { return (static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 3u; };

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            for (int c = 0; c < 3; ++c)
            {
                auto at = [&](int sx, int sy) -> int
                {
                    if (sx < 0)
                        sx = 0;
                    if (sx >= w)
                        sx = w - 1;
                    if (sy < 0)
                        sy = 0;
                    if (sy >= h)
                        sy = h - 1;
                    return rgb.p[idx(sx, sy) + static_cast<std::size_t>(c)];
                };

                int s = 0;
                s += at(x - 1, y - 1);
                s += 2 * at(x, y - 1);
                s += at(x + 1, y - 1);
                s += 2 * at(x - 1, y);
                s += 4 * at(x, y);
                s += 2 * at(x + 1, y);
                s += at(x - 1, y + 1);
                s += 2 * at(x, y + 1);
                s += at(x + 1, y + 1);
                s = (s + 8) >> 4;
                out.p[idx(x, y) + static_cast<std::size_t>(c)] = clamp_u8(s);
            }
        }
    }
    return out;
}

ImageGray rgb_to_gray(const ImageRGB &rgb)
{
    ImageGray out;
    if (!valid(rgb))
        return out;
    out.w = rgb.w;
    out.h = rgb.h;
    out.p.resize(static_cast<std::size_t>(out.w) * static_cast<std::size_t>(out.h));

    const std::uint8_t *src = rgb.p.data();
    for (std::size_t i = 0, n = out.p.size(); i < n; ++i)
    {
        int r = src[i * 3u + 0];
        int g = src[i * 3u + 1];
        int b = src[i * 3u + 2];
        int y = (77 * r + 150 * g + 29 * b + 128) >> 8;
        out.p[i] = clamp_u8(y);
    }
    return out;
}

ImageGray sobel_edges(const ImageGray &g, int threshold)
{
    ImageGray out;
    if (!valid(g))
        return out;
    out.w = g.w;
    out.h = g.h;
    out.p.assign(static_cast<std::size_t>(out.w) * static_cast<std::size_t>(out.h), 0);

    const int w = g.w;
    const int h = g.h;

    auto at = [&](int x, int y) -> int
    { return g.p[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)]; };

    for (int y = 1; y < h - 1; ++y)
    {
        for (int x = 1; x < w - 1; ++x)
        {
            int tl = at(x - 1, y - 1), tc = at(x, y - 1), tr = at(x + 1, y - 1);
            int ml = at(x - 1, y), mc = at(x, y), mr = at(x + 1, y);
            int bl = at(x - 1, y + 1), bc = at(x, y + 1), br = at(x + 1, y + 1);

            (void)mc;

            int gx = (-tl + tr) + (-2 * ml + 2 * mr) + (-bl + br);
            int gy = (-tl - 2 * tc - tr) + (bl + 2 * bc + br);

            int mag = std::abs(gx) + std::abs(gy);
            mag >>= 3;

            int v = mag;
            if (threshold > 0)
                v = (v >= threshold) ? 255 : 0;

            out.p[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] = clamp_u8(v);
        }
    }
    return out;
}

ImageRGB sharpen3x3(const ImageRGB &rgb)
{
    ImageRGB out;
    if (!valid(rgb))
        return out;
    out.w = rgb.w;
    out.h = rgb.h;
    out.p.resize(rgb.p.size());

    const int w = rgb.w;
    const int h = rgb.h;

    auto idx = [&](int x, int y) -> std::size_t
    { return (static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 3u; };

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            for (int c = 0; c < 3; ++c)
            {
                auto sample = [&](int sx, int sy) -> int
                {
                    if (sx < 0)
                        sx = 0;
                    if (sx >= w)
                        sx = w - 1;
                    if (sy < 0)
                        sy = 0;
                    if (sy >= h)
                        sy = h - 1;
                    return rgb.p[idx(sx, sy) + static_cast<std::size_t>(c)];
                };

                int center = sample(x, y);
                int left = sample(x - 1, y);
                int right = sample(x + 1, y);
                int up = sample(x, y - 1);
                int down = sample(x, y + 1);

                int v = 5 * center - left - right - up - down;
                out.p[idx(x, y) + static_cast<std::size_t>(c)] = clamp_u8(v);
            }
        }
    }
    return out;
}

static ImageRGB gaussian3x3_rgb_passes(const ImageRGB &rgb, int passes)
{
    if (passes < 1)
        passes = 1;
    if (passes > 10)
        passes = 10;

    ImageRGB cur = rgb;
    for (int i = 0; i < passes; ++i)
        cur = gaussian3x3_rgb(cur);
    return cur;
}

ImageRGB unsharp_mask(const ImageRGB &rgb, int amount_percent, int blur_passes)
{
    if (amount_percent < 0)
        amount_percent = 0;
    if (amount_percent > 300)
        amount_percent = 300;
    if (blur_passes < 1)
        blur_passes = 1;
    if (blur_passes > 10)
        blur_passes = 10;

    ImageRGB blur = gaussian3x3_rgb_passes(rgb, blur_passes);
    ImageRGB out;
    if (!valid(blur))
        return out;

    out.w = rgb.w;
    out.h = rgb.h;
    out.p.resize(rgb.p.size());

    const int a = amount_percent;
    for (std::size_t i = 0; i < rgb.p.size(); ++i)
    {
        int o = rgb.p[i];
        int b = blur.p[i];
        int v = o + ((o - b) * a) / 100;
        out.p[i] = clamp_u8(v);
    }
    return out;
}

ImageRGB unsharp_mask3x3(const ImageRGB &rgb, int amount_percent)
{
    return unsharp_mask(rgb, amount_percent, 1);
}

ImageGray hist_equalize_gray(const ImageGray &g)
{
    ImageGray out;
    if (!valid(g))
        return out;
    out.w = g.w;
    out.h = g.h;
    out.p.resize(g.p.size());

    std::array<int, 256> hist{};
    for (std::uint8_t v : g.p)
        hist[v]++;

    std::array<int, 256> cdf{};
    int run = 0;
    for (int i = 0; i < 256; ++i)
    {
        run += hist[i];
        cdf[i] = run;
    }

    int cdf_min = 0;
    for (int i = 0; i < 256; ++i)
    {
        if (cdf[i] != 0)
        {
            cdf_min = cdf[i];
            break;
        }
    }

    const int n = static_cast<int>(g.p.size());
    if (n == cdf_min)
    {
        out.p = g.p;
        return out;
    }

    std::array<std::uint8_t, 256> lut{};
    for (int i = 0; i < 256; ++i)
    {
        float t = static_cast<float>(cdf[i] - cdf_min) / static_cast<float>(n - cdf_min);
        lut[i] = clamp_u8f(t * 255.0f);
    }

    for (std::size_t i = 0; i < g.p.size(); ++i)
        out.p[i] = lut[g.p[i]];
    return out;
}

ImageRGB hist_equalize_luma(const ImageRGB &rgb)
{
    ImageRGB out;
    if (!valid(rgb))
        return out;
    out.w = rgb.w;
    out.h = rgb.h;
    out.p.resize(rgb.p.size());

    const std::size_t npx = static_cast<std::size_t>(rgb.w) * static_cast<std::size_t>(rgb.h);
    std::vector<std::uint8_t> ybuf(npx);
    std::vector<std::uint8_t> cbbuf(npx);
    std::vector<std::uint8_t> crbuf(npx);

    for (std::size_t i = 0; i < npx; ++i)
    {
        float r = rgb.p[i * 3u + 0];
        float g = rgb.p[i * 3u + 1];
        float b = rgb.p[i * 3u + 2];

        float y = 0.299f * r + 0.587f * g + 0.114f * b;
        float cb = 128.0f + (-0.168736f * r - 0.331264f * g + 0.5f * b);
        float cr = 128.0f + (0.5f * r - 0.418688f * g - 0.081312f * b);

        ybuf[i] = clamp_u8f(y);
        cbbuf[i] = clamp_u8f(cb);
        crbuf[i] = clamp_u8f(cr);
    }

    ImageGray yimg;
    yimg.w = rgb.w;
    yimg.h = rgb.h;
    yimg.p = std::move(ybuf);

    ImageGray yeq = hist_equalize_gray(yimg);

    for (std::size_t i = 0; i < npx; ++i)
    {
        float y = yeq.p[i];
        float cb = static_cast<float>(cbbuf[i]) - 128.0f;
        float cr = static_cast<float>(crbuf[i]) - 128.0f;

        float r = y + 1.402f * cr;
        float g = y - 0.344136f * cb - 0.714136f * cr;
        float b = y + 1.772f * cb;

        out.p[i * 3u + 0] = clamp_u8f(r);
        out.p[i * 3u + 1] = clamp_u8f(g);
        out.p[i * 3u + 2] = clamp_u8f(b);
    }

    return out;
}
