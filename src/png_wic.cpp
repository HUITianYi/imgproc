#include "png_wic.h"

#ifdef _WIN32

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include <windows.h>
#include <wincodec.h>

static std::wstring to_wide(const std::string& s) {
  if (s.empty()) return std::wstring();
  auto conv = [&](UINT cp, DWORD flags) -> std::wstring {
    int n = MultiByteToWideChar(cp, flags, s.c_str(), -1, nullptr, 0);
    if (n <= 0) return std::wstring();
    std::wstring w;
    w.resize(static_cast<std::size_t>(n - 1));
    MultiByteToWideChar(cp, flags, s.c_str(), -1, &w[0], n);
    return w;
  };

  std::wstring w = conv(CP_UTF8, MB_ERR_INVALID_CHARS);
  if (!w.empty()) return w;
  return conv(CP_ACP, 0);
}

struct ComInit {
  HRESULT hr = E_FAIL;
  ComInit() { hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED); }
  ~ComInit() {
    if (SUCCEEDED(hr)) CoUninitialize();
  }
};

template <class T>
struct ComPtr {
  T* p = nullptr;
  ~ComPtr() {
    if (p) p->Release();
  }
  T** out() { return &p; }
  T* get() const { return p; }
  T* operator->() const { return p; }
  ComPtr() = default;
  ComPtr(const ComPtr&) = delete;
  ComPtr& operator=(const ComPtr&) = delete;
};

static bool load_png_rgb24(const std::wstring& wpath, ImageRGB& out, std::string& err) {
  out = {};
  err.clear();

  ComInit com;
  if (FAILED(com.hr)) {
    err = "COM init failed";
    return false;
  }

  ComPtr<IWICImagingFactory> factory;
  HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(factory.out()));
  if (FAILED(hr)) {
    err = "WIC factory create failed";
    return false;
  }

  ComPtr<IWICBitmapDecoder> decoder;
  hr = factory->CreateDecoderFromFilename(wpath.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, decoder.out());
  if (FAILED(hr)) {
    err = "WIC decoder create failed";
    return false;
  }

  ComPtr<IWICBitmapFrameDecode> frame;
  hr = decoder->GetFrame(0, frame.out());
  if (FAILED(hr)) {
    err = "WIC get frame failed";
    return false;
  }

  UINT w = 0, h = 0;
  hr = frame->GetSize(&w, &h);
  if (FAILED(hr) || w == 0 || h == 0) {
    err = "WIC invalid size";
    return false;
  }
  if (w > 200000 || h > 200000) {
    err = "image too large";
    return false;
  }

  WICPixelFormatGUID pf{};
  hr = frame->GetPixelFormat(&pf);
  if (FAILED(hr)) {
    err = "WIC get pixel format failed";
    return false;
  }

  ComPtr<IWICFormatConverter> conv;
  hr = factory->CreateFormatConverter(conv.out());
  if (FAILED(hr)) {
    err = "WIC converter create failed";
    return false;
  }

  hr = conv->Initialize(frame.get(), GUID_WICPixelFormat24bppRGB, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
  if (FAILED(hr)) {
    err = "WIC convert to 24bppRGB failed";
    return false;
  }

  const std::size_t stride = static_cast<std::size_t>(w) * 3u;
  std::vector<std::uint8_t> buf(static_cast<std::size_t>(h) * stride);
  hr = conv->CopyPixels(nullptr, static_cast<UINT>(stride), static_cast<UINT>(buf.size()), buf.data());
  if (FAILED(hr)) {
    err = "WIC copy pixels failed";
    return false;
  }

  out.w = static_cast<int>(w);
  out.h = static_cast<int>(h);
  out.p = std::move(buf);
  return true;
}

static bool load_png_gray8(const std::wstring& wpath, ImageGray& out, std::string& err) {
  out = {};
  err.clear();

  ComInit com;
  if (FAILED(com.hr)) {
    err = "COM init failed";
    return false;
  }

  ComPtr<IWICImagingFactory> factory;
  HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(factory.out()));
  if (FAILED(hr)) {
    err = "WIC factory create failed";
    return false;
  }

  ComPtr<IWICBitmapDecoder> decoder;
  hr = factory->CreateDecoderFromFilename(wpath.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, decoder.out());
  if (FAILED(hr)) {
    err = "WIC decoder create failed";
    return false;
  }

  ComPtr<IWICBitmapFrameDecode> frame;
  hr = decoder->GetFrame(0, frame.out());
  if (FAILED(hr)) {
    err = "WIC get frame failed";
    return false;
  }

  UINT w = 0, h = 0;
  hr = frame->GetSize(&w, &h);
  if (FAILED(hr) || w == 0 || h == 0) {
    err = "WIC invalid size";
    return false;
  }
  if (w > 200000 || h > 200000) {
    err = "image too large";
    return false;
  }

  ComPtr<IWICFormatConverter> conv;
  hr = factory->CreateFormatConverter(conv.out());
  if (FAILED(hr)) {
    err = "WIC converter create failed";
    return false;
  }

  hr = conv->Initialize(frame.get(), GUID_WICPixelFormat8bppGray, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
  if (FAILED(hr)) {
    err = "WIC convert to 8bppGray failed";
    return false;
  }

  const std::size_t stride = static_cast<std::size_t>(w);
  std::vector<std::uint8_t> buf(static_cast<std::size_t>(h) * stride);
  hr = conv->CopyPixels(nullptr, static_cast<UINT>(stride), static_cast<UINT>(buf.size()), buf.data());
  if (FAILED(hr)) {
    err = "WIC copy pixels failed";
    return false;
  }

  out.w = static_cast<int>(w);
  out.h = static_cast<int>(h);
  out.p = std::move(buf);
  return true;
}

static bool save_png_impl(const std::wstring& wpath, int w, int h, const std::uint8_t* data, UINT stride, WICPixelFormatGUID fmt,
                          std::string& err) {
  err.clear();

  ComInit com;
  if (FAILED(com.hr)) {
    err = "COM init failed";
    return false;
  }

  ComPtr<IWICImagingFactory> factory;
  HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(factory.out()));
  if (FAILED(hr)) {
    err = "WIC factory create failed";
    return false;
  }

  ComPtr<IWICStream> stream;
  hr = factory->CreateStream(stream.out());
  if (FAILED(hr)) {
    err = "WIC stream create failed";
    return false;
  }

  hr = stream->InitializeFromFilename(wpath.c_str(), GENERIC_WRITE);
  if (FAILED(hr)) {
    err = "WIC stream init failed";
    return false;
  }

  ComPtr<IWICBitmapEncoder> encoder;
  hr = factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, encoder.out());
  if (FAILED(hr)) {
    err = "WIC encoder create failed";
    return false;
  }

  hr = encoder->Initialize(stream.get(), WICBitmapEncoderNoCache);
  if (FAILED(hr)) {
    err = "WIC encoder init failed";
    return false;
  }

  ComPtr<IWICBitmapFrameEncode> frame;
  ComPtr<IPropertyBag2> bag;
  hr = encoder->CreateNewFrame(frame.out(), bag.out());
  if (FAILED(hr)) {
    err = "WIC create frame failed";
    return false;
  }

  hr = frame->Initialize(bag.get());
  if (FAILED(hr)) {
    err = "WIC frame init failed";
    return false;
  }

  hr = frame->SetSize(static_cast<UINT>(w), static_cast<UINT>(h));
  if (FAILED(hr)) {
    err = "WIC set size failed";
    return false;
  }

  WICPixelFormatGUID target = fmt;
  hr = frame->SetPixelFormat(&target);
  if (FAILED(hr) || target != fmt) {
    err = "WIC set pixel format failed";
    return false;
  }

  hr = frame->WritePixels(static_cast<UINT>(h), stride, static_cast<UINT>(static_cast<std::size_t>(stride) * static_cast<std::size_t>(h)),
                          const_cast<BYTE*>(reinterpret_cast<const BYTE*>(data)));
  if (FAILED(hr)) {
    err = "WIC write pixels failed";
    return false;
  }

  hr = frame->Commit();
  if (FAILED(hr)) {
    err = "WIC frame commit failed";
    return false;
  }

  hr = encoder->Commit();
  if (FAILED(hr)) {
    err = "WIC encoder commit failed";
    return false;
  }

  return true;
}

bool load_png(const std::string& path, ImageGray& out_gray, ImageRGB& out_rgb, std::string& err) {
  out_gray = {};
  out_rgb = {};
  err.clear();

  std::wstring wpath = to_wide(path);
  if (wpath.empty()) {
    err = "invalid path encoding (expect UTF-8)";
    return false;
  }

  ImageGray g;
  std::string err_g;
  if (load_png_gray8(wpath, g, err_g)) {
    out_gray = std::move(g);
    return true;
  }

  ImageRGB rgb;
  std::string err_rgb;
  if (load_png_rgb24(wpath, rgb, err_rgb)) {
    out_rgb = std::move(rgb);
    return true;
  }

  err = !err_g.empty() ? err_g : err_rgb;
  if (err.empty()) err = "failed to decode png";
  return false;
}

bool save_png_gray(const std::string& path, const ImageGray& im, std::string& err) {
  if (!valid(im)) {
    err = "invalid image";
    return false;
  }
  std::wstring wpath = to_wide(path);
  if (wpath.empty()) {
    err = "invalid path encoding (expect UTF-8)";
    return false;
  }
  UINT stride = static_cast<UINT>(im.w);
  return save_png_impl(wpath, im.w, im.h, im.p.data(), stride, GUID_WICPixelFormat8bppGray, err);
}

bool save_png_rgb(const std::string& path, const ImageRGB& im, std::string& err) {
  if (!valid(im)) {
    err = "invalid image";
    return false;
  }
  std::wstring wpath = to_wide(path);
  if (wpath.empty()) {
    err = "invalid path encoding (expect UTF-8)";
    return false;
  }
  UINT stride = static_cast<UINT>(static_cast<std::size_t>(im.w) * 3u);
  return save_png_impl(wpath, im.w, im.h, im.p.data(), stride, GUID_WICPixelFormat24bppRGB, err);
}

#else

bool load_png(const std::string&, ImageGray&, ImageRGB&, std::string& err) {
  err = "PNG support requires Windows (_WIN32)";
  return false;
}

bool save_png_gray(const std::string&, const ImageGray&, std::string& err) {
  err = "PNG support requires Windows (_WIN32)";
  return false;
}

bool save_png_rgb(const std::string&, const ImageRGB&, std::string& err) {
  err = "PNG support requires Windows (_WIN32)";
  return false;
}

#endif
