#include "framework.h"
#include "ModernButton.h"

BEGIN_MESSAGE_MAP(CModernButton, CButton)
    ON_WM_MOUSEMOVE()
    ON_WM_MOUSELEAVE()
END_MESSAGE_MAP()

CModernButton::CModernButton()
{
    m_font.CreatePointFont(105, L"微软雅黑");
}

void CModernButton::SetVisualStyle(VisualStyle style)
{
    m_style = style;
    Invalidate(FALSE);
}

void CModernButton::DrawItem(LPDRAWITEMSTRUCT drawItem)
{
    CDC dc;
    dc.Attach(drawItem->hDC);
    CRect rect = drawItem->rcItem;
    const bool pressed = (drawItem->itemState & ODS_SELECTED) != 0;
    const bool disabled = (drawItem->itemState & ODS_DISABLED) != 0;

    COLORREF background = RGB(255, 255, 255);
    COLORREF border = RGB(218, 221, 226);
    COLORREF foreground = RGB(50, 55, 63);
    if (m_style == VisualStyle::Primary) {
        background = RGB(40, 111, 82);
        border = background;
        foreground = RGB(255, 255, 255);
    } else if (m_style == VisualStyle::Danger) {
        background = RGB(250, 244, 242);
        border = RGB(220, 188, 179);
        foreground = RGB(165, 63, 48);
    }

    if (m_hovered && !disabled) {
        if (m_style == VisualStyle::Primary) background = RGB(31, 94, 69);
        else background = RGB(237, 242, 239);
    }
    if (pressed && !disabled) {
        if (m_style == VisualStyle::Primary) background = RGB(25, 78, 58);
        else background = RGB(222, 231, 225);
    }
    if (disabled) {
        background = RGB(239, 239, 237);
        border = RGB(226, 226, 224);
        foreground = RGB(154, 154, 151);
    }

    CPen pen(PS_SOLID, 1, border);
    CBrush brush(background);
    CPen* oldPen = dc.SelectObject(&pen);
    CBrush* oldBrush = dc.SelectObject(&brush);
    dc.RoundRect(rect, CPoint(12, 12));

    CString text;
    GetWindowText(text);
    CFont* oldFont = dc.SelectObject(&m_font);
    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(foreground);
    dc.DrawText(text, rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    dc.SelectObject(oldFont);
    dc.SelectObject(oldBrush);
    dc.SelectObject(oldPen);
    dc.Detach();
}

void CModernButton::OnMouseMove(UINT flags, CPoint point)
{
    if (!m_hovered) {
        m_hovered = true;
        Invalidate(FALSE);
        TRACKMOUSEEVENT tracking{};
        tracking.cbSize = sizeof(tracking);
        tracking.dwFlags = TME_LEAVE;
        tracking.hwndTrack = GetSafeHwnd();
        TrackMouseEvent(&tracking);
    }
    CButton::OnMouseMove(flags, point);
}

void CModernButton::OnMouseLeave()
{
    m_hovered = false;
    Invalidate(FALSE);
    CButton::OnMouseLeave();
}
