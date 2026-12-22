#pragma once

#include <wincodec.h>

// 使用 Windows 自带 WIC 解码 PNG，再用 GDI AlphaBlend 做透明度绘制。
// 图片随 exe 所在目录下的 assets 文件夹分发，不依赖 Qt 或第三方图像库。
class CNoticeImage final {
public:
    CNoticeImage();
    ~CNoticeImage();

    bool Load(const CString& filePath);
    bool IsLoaded() const;
    void Draw(CDC& target, const CRect& area, BYTE opacity) const;
    void Clear();

private:
    IWICImagingFactory* m_factory = nullptr;
    HBITMAP m_bitmap = nullptr;
    int m_width = 0;
    int m_height = 0;
};
