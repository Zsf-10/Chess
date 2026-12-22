#include "framework.h"
#include "CapturedPiecesCtrl.h"
#include "TextUtils.h"

BEGIN_MESSAGE_MAP(CCapturedPiecesCtrl, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CCapturedPiecesCtrl::Create(CWnd* parent, const CRect& rect, UINT controlId)
{
    const CString className = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW, ::LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr);
    return CWnd::CreateEx(0, className, L"CapturedPieces",
                          WS_CHILD | WS_VISIBLE, rect, parent, controlId);
}

void CCapturedPiecesCtrl::SetPieces(const std::vector<xq::Piece>& capturedPieces)
{
    m_pieces = capturedPieces;
    Invalidate(FALSE);
}

void CCapturedPiecesCtrl::OnPaint()
{
    CPaintDC paintDC(this);
    CRect client;
    GetClientRect(&client);
    if (client.Width() <= 0 || client.Height() <= 0) return;

    CDC buffer;
    buffer.CreateCompatibleDC(&paintDC);
    CBitmap bitmap;
    bitmap.CreateCompatibleBitmap(&paintDC, client.Width(), client.Height());
    CBitmap* oldBitmap = buffer.SelectObject(&bitmap);
    buffer.FillSolidRect(client, RGB(255, 255, 255));
    buffer.SetBkMode(TRANSPARENT);

    CPen border(PS_SOLID, 1, RGB(228, 229, 226));
    CBrush white(RGB(255, 255, 255));
    CPen* oldPen = buffer.SelectObject(&border);
    CBrush* oldBrush = buffer.SelectObject(&white);
    buffer.RoundRect(client, CPoint(14, 14));
    buffer.SelectObject(oldBrush);
    buffer.SelectObject(oldPen);

    std::vector<const xq::Piece*> red;
    std::vector<const xq::Piece*> black;
    for (const xq::Piece& piece : m_pieces) {
        if (piece.side == xq::Side::Red) red.push_back(&piece);
        else if (piece.side == xq::Side::Black) black.push_back(&piece);
    }

    const int rowHeight = client.Height() / 2;
    DrawRow(buffer, CRect(0, 0, client.Width(), rowHeight), xq::Side::Red, red);
    DrawRow(buffer, CRect(0, rowHeight, client.Width(), client.Height()), xq::Side::Black, black);
    paintDC.BitBlt(0, 0, client.Width(), client.Height(), &buffer, 0, 0, SRCCOPY);
    buffer.SelectObject(oldBitmap);
}

void CCapturedPiecesCtrl::DrawRow(CDC& dc, const CRect& row, xq::Side side,
                                  const std::vector<const xq::Piece*>& pieces) const
{
    CFont labelFont;
    labelFont.CreatePointFont(90, L"微软雅黑", &dc);
    CFont* oldFont = dc.SelectObject(&labelFont);
    dc.SetTextColor(RGB(108, 111, 116));
    CString label;
    label.Format(L"%s损失  %d", side == xq::Side::Red ? L"红方" : L"黑方",
                 static_cast<int>(pieces.size()));
    CRect labelRect = row;
    labelRect.DeflateRect(12, 0, 4, 0);
    dc.DrawText(label, labelRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int startX = 108;
    const int available = std::max(40, row.Width() - startX - 10);
    const int diameter = std::min(28, std::max(18, row.Height() - 14));
    const int step = pieces.size() > 8
        ? std::max(15, available / static_cast<int>(pieces.size()))
        : diameter + 5;

    CFont pieceFont;
    pieceFont.CreatePointFont(std::max(85, diameter * 4), L"宋体", &dc);
    dc.SelectObject(&pieceFont);
    for (std::size_t index = 0; index < pieces.size(); ++index) {
        const int centerX = startX + static_cast<int>(index) * step + diameter / 2;
        if (centerX + diameter / 2 > row.right - 6) break;
        const int centerY = row.top + row.Height() / 2;
        const COLORREF color = side == xq::Side::Red ? RGB(177, 57, 48) : RGB(45, 52, 58);
        CPen pen(PS_SOLID, 1, color);
        CBrush brush(RGB(250, 239, 211));
        CPen* oldPen = dc.SelectObject(&pen);
        CBrush* oldBrush = dc.SelectObject(&brush);
        dc.Ellipse(centerX - diameter / 2, centerY - diameter / 2,
                   centerX + diameter / 2, centerY + diameter / 2);
        dc.SetTextColor(color);
        CRect textRect(centerX - diameter / 2, centerY - diameter / 2,
                       centerX + diameter / 2, centerY + diameter / 2);
        const std::wstring name = Utf8ToWide(xq::pieceName(pieces[index]->type, side));
        dc.DrawText(CString(name.c_str()), textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        dc.SelectObject(oldBrush);
        dc.SelectObject(oldPen);
    }
    dc.SelectObject(oldFont);
}

BOOL CCapturedPiecesCtrl::OnEraseBkgnd(CDC* dc)
{
    return TRUE;
}
