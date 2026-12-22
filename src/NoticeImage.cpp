#include "framework.h"
#include "NoticeImage.h"

#include <climits>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "msimg32.lib")

namespace {
struct CoInitGuard {
    HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ~CoInitGuard()
    {
        if (SUCCEEDED(result)) CoUninitialize();
    }
};
}

CNoticeImage::CNoticeImage()
{
}

CNoticeImage::~CNoticeImage()
{
    Clear();
}

void CNoticeImage::Clear()
{
    if (m_bitmap != nullptr) {
        DeleteObject(m_bitmap);
        m_bitmap = nullptr;
    }
    if (m_factory != nullptr) {
        m_factory->Release();
        m_factory = nullptr;
    }
    m_width = 0;
    m_height = 0;
}

bool CNoticeImage::Load(const CString& filePath)
{
    Clear();
    CoInitGuard com;
    if (FAILED(com.result) && com.result != RPC_E_CHANGED_MODE) return false;

    HRESULT hr = CoCreateInstance(
        CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&m_factory));
    if (FAILED(hr)) return false;

    IWICBitmapDecoder* decoder = nullptr;
    hr = m_factory->CreateDecoderFromFilename(
        filePath, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
    if (FAILED(hr)) return false;

    IWICBitmapFrameDecode* frame = nullptr;
    hr = decoder->GetFrame(0, &frame);
    decoder->Release();
    if (FAILED(hr)) return false;

    IWICFormatConverter* converter = nullptr;
    hr = m_factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) {
        hr = converter->Initialize(frame, GUID_WICPixelFormat32bppPBGRA,
                                   WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeCustom);
    }
    frame->Release();
    if (FAILED(hr)) {
        if (converter != nullptr) converter->Release();
        return false;
    }

    UINT width = 0;
    UINT height = 0;
    hr = converter->GetSize(&width, &height);
    if (FAILED(hr) || width == 0 || height == 0
        || width > static_cast<UINT>(INT_MAX) || height > static_cast<UINT>(INT_MAX)
        || width > UINT_MAX / 4 || height > UINT_MAX / (width * 4)) {
        converter->Release();
        return false;
    }

    BITMAPINFO bitmapInfo{};
    bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapInfo.bmiHeader.biWidth = static_cast<LONG>(width);
    bitmapInfo.bmiHeader.biHeight = -static_cast<LONG>(height);
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;

    void* pixels = nullptr;
    HDC screen = ::GetDC(nullptr);
    m_bitmap = CreateDIBSection(screen, &bitmapInfo, DIB_RGB_COLORS,
                                &pixels, nullptr, 0);
    ::ReleaseDC(nullptr, screen);
    if (m_bitmap == nullptr || pixels == nullptr) {
        converter->Release();
        Clear();
        return false;
    }

    const UINT stride = width * 4;
    const UINT bufferSize = stride * height;
    hr = converter->CopyPixels(nullptr, stride, bufferSize,
                               static_cast<BYTE*>(pixels));
    converter->Release();
    if (FAILED(hr)) {
        Clear();
        return false;
    }

    m_width = static_cast<int>(width);
    m_height = static_cast<int>(height);
    return true;
}

bool CNoticeImage::IsLoaded() const
{
    return m_bitmap != nullptr && m_width > 0 && m_height > 0;
}

void CNoticeImage::Draw(CDC& target, const CRect& area, BYTE opacity) const
{
    if (!IsLoaded() || opacity == 0 || area.Width() <= 0 || area.Height() <= 0) return;

    const double scale = std::min(
        static_cast<double>(area.Width()) / m_width,
        static_cast<double>(area.Height()) / m_height);
    const int width = std::max(1, static_cast<int>(m_width * scale));
    const int height = std::max(1, static_cast<int>(m_height * scale));
    const int x = area.left + (area.Width() - width) / 2;
    const int y = area.top + (area.Height() - height) / 2;

    CDC source;
    if (!source.CreateCompatibleDC(&target)) return;
    HGDIOBJ oldBitmap = SelectObject(source.GetSafeHdc(), m_bitmap);
    if (oldBitmap == nullptr || oldBitmap == HGDI_ERROR) return;
    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.BlendFlags = 0;
    blend.SourceConstantAlpha = opacity;
    blend.AlphaFormat = AC_SRC_ALPHA;
    target.AlphaBlend(x, y, width, height, &source, 0, 0,
                      m_width, m_height, blend);
    SelectObject(source.GetSafeHdc(), oldBitmap);
}
