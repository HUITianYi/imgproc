#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>

#include "filters.h"
#include "pnm.h"
#include "png_wic.h"

static bool ends_with_ci(const std::string &s, const std::string &suf)
{
    if (s.size() < suf.size())
        return false;
    for (std::size_t i = 0; i < suf.size(); ++i)
    {
        char a = s[s.size() - suf.size() + i];
        char b = suf[i];
        if (a >= 'A' && a <= 'Z')
            a = static_cast<char>(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = static_cast<char>(b - 'A' + 'a');
        if (a != b)
            return false;
    }
    return true;
}

static void print_usage()
{
    std::cerr
        << "Usage:\n"
        << "  imgproc <in.pgm|in.ppm|in.png> <out.pgm|out.ppm|out.png> --mode sobel [--threshold N] [--preblur]\n"
        << "  imgproc <in.ppm|in.png> <out.ppm|out.png> --mode sharpen\n"
        << "  imgproc <in.ppm|in.png> <out.ppm|out.png> --mode unsharp [--amount N] [--blur N]\n"
        << "  imgproc <in.pgm|in.ppm|in.png> <out.pgm|out.ppm|out.png> --mode histeq [--gray]\n"
        << "Options:\n"
        << "  --tag         Always add method tag before extension (avoid overwrite)\n"
        << "  --overwrite   Allow overwrite output file\n";
}

static bool parse_int_arg(const std::string &s, int &out)
{
    if (s.empty())
        return false;
    int v = 0;
    for (char ch : s)
    {
        if (ch < '0' || ch > '9')
            return false;
        v = v * 10 + (ch - '0');
        if (v > 1000000)
            return false;
    }
    out = v;
    return true;
}

static ImageRGB gray_to_rgb(const ImageGray &g)
{
    ImageRGB out;
    if (!valid(g))
        return out;
    out.w = g.w;
    out.h = g.h;
    out.p.resize(static_cast<std::size_t>(out.w) * static_cast<std::size_t>(out.h) * 3u);
    for (std::size_t i = 0, n = g.p.size(); i < n; ++i)
    {
        std::uint8_t v = g.p[i];
        out.p[i * 3u + 0] = v;
        out.p[i * 3u + 1] = v;
        out.p[i * 3u + 2] = v;
    }
    return out;
}

static std::string mode_tag(const std::string &mode, int threshold, bool preblur, int amount, int blur_passes, bool force_gray)
{
    std::string t = "_";
    t += mode;
    if (mode == "sobel")
    {
        if (preblur)
            t += "_preblur";
        if (threshold > 0)
            t += "_t" + std::to_string(threshold);
    }
    else if (mode == "unsharp")
    {
        t += "_a" + std::to_string(amount);
        if (blur_passes > 1)
            t += "_b" + std::to_string(blur_passes);
    }
    else if (mode == "histeq")
    {
        if (force_gray)
            t += "_gray";
    }
    return t;
}

struct SplitPath
{
    std::string dir;
    std::string stem;
    std::string ext;
};

static SplitPath split_path(const std::string &path)
{
    SplitPath sp;
    std::size_t slash = path.find_last_of("/\\");
    std::string file = (slash == std::string::npos) ? path : path.substr(slash + 1);
    sp.dir = (slash == std::string::npos) ? std::string() : path.substr(0, slash + 1);

    std::size_t dot = file.find_last_of('.');
    if (dot != std::string::npos && dot != 0)
    {
        sp.stem = file.substr(0, dot);
        sp.ext = file.substr(dot);
    }
    else
    {
        sp.stem = file;
        sp.ext.clear();
    }
    return sp;
}

static bool file_exists(const std::string &path)
{
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

static std::string add_tag_before_ext(const std::string &path, const std::string &tag)
{
    SplitPath sp = split_path(path);
    return sp.dir + sp.stem + tag + sp.ext;
}

static std::string ensure_unique_path(const std::string &path)
{
    if (!file_exists(path))
        return path;
    SplitPath sp = split_path(path);
    for (int i = 1; i < 1000000; ++i)
    {
        std::string cand = sp.dir + sp.stem + "_" + std::to_string(i) + sp.ext;
        if (!file_exists(cand))
            return cand;
    }
    return path;
}

static std::string finalize_output_path(const std::string &desired, const std::string &tag, bool always_tag, bool overwrite)
{
    if (always_tag)
        return ensure_unique_path(add_tag_before_ext(desired, tag));

    if (!overwrite && file_exists(desired))
        return ensure_unique_path(add_tag_before_ext(desired, tag));

    return desired;
}

int main(int argc, char **argv)
{
    if (argc < 5)
    {
        print_usage();
        return 2;
    }

    std::string in = argv[1];
    std::string out = argv[2];

    std::string mode;
    int threshold = 0;
    int amount = 100;
    int blur_passes = 1;
    bool force_gray = false;
    bool preblur = false;
    bool always_tag = false;
    bool overwrite = false;

    for (int i = 3; i < argc; ++i)
    {
        std::string a = argv[i];
        if (a == "--mode" && i + 1 < argc)
        {
            mode = argv[++i];
            continue;
        }
        if (a == "--threshold" && i + 1 < argc)
        {
            if (!parse_int_arg(argv[++i], threshold))
            {
                std::cerr << "Invalid --threshold\n";
                return 2;
            }
            continue;
        }
        if (a == "--amount" && i + 1 < argc)
        {
            if (!parse_int_arg(argv[++i], amount))
            {
                std::cerr << "Invalid --amount\n";
                return 2;
            }
            continue;
        }
        if (a == "--blur" && i + 1 < argc)
        {
            if (!parse_int_arg(argv[++i], blur_passes))
            {
                std::cerr << "Invalid --blur\n";
                return 2;
            }
            continue;
        }
        if (a == "--gray")
        {
            force_gray = true;
            continue;
        }
        if (a == "--preblur")
        {
            preblur = true;
            continue;
        }
        if (a == "--tag")
        {
            always_tag = true;
            continue;
        }
        if (a == "--overwrite")
        {
            overwrite = true;
            continue;
        }
        std::cerr << "Unknown arg: " << a << "\n";
        return 2;
    }

    if (mode.empty())
    {
        std::cerr << "--mode is required\n";
        return 2;
    }

    ImageGray g;
    ImageRGB rgb;
    std::string err;
    if (ends_with_ci(in, ".png"))
    {
        if (!load_png(in, g, rgb, err))
        {
            std::cerr << "Load failed: " << err << "\n";
            return 1;
        }
    }
    else
    {
        if (!load_pnm(in, g, rgb, err))
        {
            std::cerr << "Load failed: " << err << "\n";
            return 1;
        }
    }

    const bool out_is_pgm = ends_with_ci(out, ".pgm");
    const bool out_is_ppm = ends_with_ci(out, ".ppm");
    const bool out_is_png = ends_with_ci(out, ".png");

    std::string tag = mode_tag(mode, threshold, preblur, amount, blur_passes, force_gray);

    if (mode == "sobel")
    {
        ImageGray src = valid(g) ? g : rgb_to_gray(rgb);
        if (preblur)
            src = gaussian3x3_gray(src);
        ImageGray e = sobel_edges(src, threshold);
        if (out_is_pgm)
        {
            std::string out_path = finalize_output_path(out, tag, always_tag, overwrite);
            if (!save_pgm(out_path, e, err))
            {
                std::cerr << "Save failed: " << err << "\n";
                return 1;
            }
            return 0;
        }
        if (out_is_png)
        {
            std::string out_path = finalize_output_path(out, tag, always_tag, overwrite);
            if (!save_png_gray(out_path, e, err))
            {
                std::cerr << "Save failed: " << err << "\n";
                return 1;
            }
            return 0;
        }
        ImageRGB vis = gray_to_rgb(e);
        std::string desired = out_is_ppm ? out : (out + ".ppm");
        std::string out_path = finalize_output_path(desired, tag, always_tag, overwrite);
        if (!save_ppm(out_path, vis, err))
        {
            std::cerr << "Save failed: " << err << "\n";
            return 1;
        }
        return 0;
    }

    if (mode == "sharpen")
    {
        ImageRGB src = valid(rgb) ? rgb : gray_to_rgb(g);
        ImageRGB s = sharpen3x3(src);
        if (out_is_png)
        {
            std::string out_path = finalize_output_path(out, tag, always_tag, overwrite);
            if (!save_png_rgb(out_path, s, err))
            {
                std::cerr << "Save failed: " << err << "\n";
                return 1;
            }
            return 0;
        }
        std::string desired = out_is_ppm ? out : (out + ".ppm");
        std::string out_path = finalize_output_path(desired, tag, always_tag, overwrite);
        if (!save_ppm(out_path, s, err))
        {
            std::cerr << "Save failed: " << err << "\n";
            return 1;
        }
        return 0;
    }

    if (mode == "unsharp")
    {
        ImageRGB src = valid(rgb) ? rgb : gray_to_rgb(g);
        ImageRGB s = unsharp_mask(src, amount, blur_passes);
        if (out_is_png)
        {
            std::string out_path = finalize_output_path(out, tag, always_tag, overwrite);
            if (!save_png_rgb(out_path, s, err))
            {
                std::cerr << "Save failed: " << err << "\n";
                return 1;
            }
            return 0;
        }
        std::string desired = out_is_ppm ? out : (out + ".ppm");
        std::string out_path = finalize_output_path(desired, tag, always_tag, overwrite);
        if (!save_ppm(out_path, s, err))
        {
            std::cerr << "Save failed: " << err << "\n";
            return 1;
        }
        return 0;
    }

    if (mode == "histeq")
    {
        if (valid(g) || force_gray)
        {
            ImageGray src = valid(g) ? g : rgb_to_gray(rgb);
            ImageGray e = hist_equalize_gray(src);
            if (out_is_png)
            {
                std::string out_path = finalize_output_path(out, tag, always_tag, overwrite);
                if (!save_png_gray(out_path, e, err))
                {
                    std::cerr << "Save failed: " << err << "\n";
                    return 1;
                }
                return 0;
            }
            std::string desired = out_is_pgm ? out : (out + ".pgm");
            std::string out_path = finalize_output_path(desired, tag, always_tag, overwrite);
            if (!save_pgm(out_path, e, err))
            {
                std::cerr << "Save failed: " << err << "\n";
                return 1;
            }
            return 0;
        }
        ImageRGB e = hist_equalize_luma(rgb);
        if (out_is_png)
        {
            std::string out_path = finalize_output_path(out, tag, always_tag, overwrite);
            if (!save_png_rgb(out_path, e, err))
            {
                std::cerr << "Save failed: " << err << "\n";
                return 1;
            }
            return 0;
        }
        std::string desired = out_is_ppm ? out : (out + ".ppm");
        std::string out_path = finalize_output_path(desired, tag, always_tag, overwrite);
        if (!save_ppm(out_path, e, err))
        {
            std::cerr << "Save failed: " << err << "\n";
            return 1;
        }
        return 0;
    }

    std::cerr << "Unknown mode: " << mode << "\n";
    return 2;
}
