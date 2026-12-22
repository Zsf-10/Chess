#pragma once

// 轻量自绘按钮：统一圆角、配色、字体和悬停反馈，不依赖第三方界面库。
class CModernButton final : public CButton {
public:
    enum class VisualStyle {
        Primary,
        Secondary,
        Danger
    };

    CModernButton();
    void SetVisualStyle(VisualStyle style);

protected:
    void DrawItem(LPDRAWITEMSTRUCT drawItem) override;
    afx_msg void OnMouseMove(UINT flags, CPoint point);
    afx_msg void OnMouseLeave();
    DECLARE_MESSAGE_MAP()

private:
    VisualStyle m_style = VisualStyle::Secondary;
    bool m_hovered = false;
    CFont m_font;
};
