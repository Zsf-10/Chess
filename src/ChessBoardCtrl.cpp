#include "framework.h"
#include "ChessBoardCtrl.h"
#include "TextUtils.h"

namespace {

int RoundToInt(double value)
{
    return static_cast<int>(std::lround(value));
}

int LineWidth(double cell, double ratio, int minimum = 1)
{
    return std::max(minimum, RoundToInt(cell * ratio));
}

} // namespace

BEGIN_MESSAGE_MAP(CChessBoardCtrl, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONUP()
END_MESSAGE_MAP()

BOOL CChessBoardCtrl::Create(CWnd* parent, const CRect& rect, UINT controlId)
{
    // 使用自定义窗口类，棋盘和棋子均由本控件绘制，不依赖图片资源。
    const CString className = AfxRegisterWndClass(
        CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        nullptr,
        nullptr);

    return CWnd::CreateEx(0, className, L"ChineseChessBoard",
                          WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                          rect, parent, controlId);
}

void CChessBoardCtrl::SetPosition(
    const xq::Board& board,
    const std::optional<xq::Move>& lastMove,
    const std::optional<xq::Position>& selected,
    const std::vector<xq::Move>& legalMoves,
    const std::optional<xq::Position>& checkedGeneral)
{
    m_board = board;
    m_lastMove = lastMove;
    m_selected = selected;
    m_legalMoves = legalMoves;
    m_checkedGeneral = checkedGeneral;
    Invalidate(FALSE);
}

void CChessBoardCtrl::SetNotice(const CString& text, COLORREF color)
{
    m_noticeImage.Clear();
    m_notice = text;
    m_noticeColor = color;
    m_noticeOpacity = 255;
    Invalidate(FALSE);
}

bool CChessBoardCtrl::SetNoticeImage(const CString& filePath)
{
    m_notice.Empty();
    m_noticeOpacity = 0;
    const bool loaded = m_noticeImage.Load(filePath);
    Invalidate(FALSE);
    return loaded;
}

void CChessBoardCtrl::ClearNotice()
{
    m_notice.Empty();
    m_noticeImage.Clear();
    m_noticeOpacity = 255;
    Invalidate(FALSE);
}

void CChessBoardCtrl::SetNoticeOpacity(BYTE opacity)
{
    m_noticeOpacity = opacity;
    Invalidate(FALSE);
}

CChessBoardCtrl::Geometry CChessBoardCtrl::GetGeometry() const
{
    CRect client;
    GetClientRect(&client);

    Geometry geometry;
    const double usableWidth = std::max(100.0, static_cast<double>(client.Width()) - 84.0);
    const double usableHeight = std::max(100.0, static_cast<double>(client.Height()) - 84.0);
    geometry.cell = std::min(usableWidth / 8.0, usableHeight / 9.0);

    const double boardWidth = geometry.cell * 8.0;
    const double boardHeight = geometry.cell * 9.0;
    geometry.origin.x = RoundToInt((client.Width() - boardWidth) / 2.0);
    geometry.origin.y = RoundToInt((client.Height() - boardHeight) / 2.0);
    return geometry;
}

CPoint CChessBoardCtrl::CenterOf(const xq::Position& position,
                                 const Geometry& geometry) const
{
    return CPoint(
        geometry.origin.x + RoundToInt(position.x * geometry.cell),
        geometry.origin.y + RoundToInt(position.y * geometry.cell));
}

std::optional<xq::Position> CChessBoardCtrl::PositionAt(CPoint point) const
{
    const Geometry geometry = GetGeometry();
    const double relativeX = (point.x - geometry.origin.x) / geometry.cell;
    const double relativeY = (point.y - geometry.origin.y) / geometry.cell;
    const int x = static_cast<int>(std::lround(relativeX));
    const int y = static_cast<int>(std::lround(relativeY));
    const xq::Position position{x, y};

    if (!xq::isInsideBoard(position)) {
        return std::nullopt;
    }

    const CPoint center = CenterOf(position, geometry);
    const double distance = std::hypot(
        static_cast<double>(point.x - center.x),
        static_cast<double>(point.y - center.y));
    if (distance > geometry.cell * 0.46) {
        return std::nullopt;
    }
    return position;
}

bool CChessBoardCtrl::IsLegalDestination(const xq::Position& position) const
{
    return std::any_of(
        m_legalMoves.begin(), m_legalMoves.end(),
        [&position](const xq::Move& move) { return move.to == position; });
}

void CChessBoardCtrl::OnPaint()
{
    CPaintDC paintDC(this);
    CRect client;
    GetClientRect(&client);
    if (client.IsRectEmpty()) {
        return;
    }

    // 内存 DC 双缓冲：先在 bitmap 上完成整盘绘制，再一次复制到窗口。
    CDC bufferDC;
    bufferDC.CreateCompatibleDC(&paintDC);
    CBitmap bufferBitmap;
    bufferBitmap.CreateCompatibleBitmap(&paintDC, client.Width(), client.Height());
    CBitmap* oldBitmap = bufferDC.SelectObject(&bufferBitmap);

    bufferDC.FillSolidRect(client, RGB(244, 243, 239));
    bufferDC.SetBkMode(TRANSPARENT);
    const Geometry geometry = GetGeometry();
    DrawBackground(bufferDC, geometry);
    DrawHighlights(bufferDC, geometry);
    DrawBoardLines(bufferDC, geometry);
    DrawCoordinates(bufferDC, geometry);
    DrawPieces(bufferDC, geometry);
    DrawNotice(bufferDC, geometry);

    paintDC.BitBlt(0, 0, client.Width(), client.Height(), &bufferDC, 0, 0, SRCCOPY);
    bufferDC.SelectObject(oldBitmap);
}

void CChessBoardCtrl::DrawBackground(CDC& dc, const Geometry& geometry) const
{
    const double cell = geometry.cell;
    const CRect frame(
        geometry.origin.x - RoundToInt(cell * 0.34),
        geometry.origin.y - RoundToInt(cell * 0.34),
        geometry.origin.x + RoundToInt(cell * 8.34),
        geometry.origin.y + RoundToInt(cell * 9.34));

    CPen framePen(PS_SOLID, LineWidth(cell, 0.035, 2), RGB(154, 102, 55));
    CBrush frameBrush(RGB(214, 163, 94));
    CPen* oldPen = dc.SelectObject(&framePen);
    CBrush* oldBrush = dc.SelectObject(&frameBrush);
    dc.RoundRect(frame, CPoint(LineWidth(cell, 0.18, 8), LineWidth(cell, 0.18, 8)));

    const int inset = RoundToInt(cell * 0.09);
    CRect surface = frame;
    surface.DeflateRect(inset, inset);
    CPen nullPen(PS_NULL, 1, RGB(0, 0, 0));
    CBrush surfaceBrush(RGB(244, 217, 158));
    dc.SelectObject(&nullPen);
    dc.SelectObject(&surfaceBrush);
    dc.RoundRect(surface, CPoint(LineWidth(cell, 0.12, 6), LineWidth(cell, 0.12, 6)));

    dc.SelectObject(oldBrush);
    dc.SelectObject(oldPen);
}

void CChessBoardCtrl::DrawHighlights(CDC& dc, const Geometry& geometry) const
{
    const double cell = geometry.cell;
    CPen nullPen(PS_NULL, 1, RGB(0, 0, 0));
    CPen* oldPen = dc.SelectObject(&nullPen);
    CBrush* oldBrush = static_cast<CBrush*>(dc.SelectStockObject(HOLLOW_BRUSH));

    if (m_lastMove) {
        CBrush recentBrush(RGB(190, 216, 173));
        dc.SelectObject(&recentBrush);
        for (const xq::Position& position : {m_lastMove->from, m_lastMove->to}) {
            const CPoint center = CenterOf(position, geometry);
            const int radius = RoundToInt(cell * 0.43);
            dc.Ellipse(center.x - radius, center.y - radius,
                       center.x + radius, center.y + radius);
        }
    }

    if (m_checkedGeneral) {
        CPen checkPen(PS_SOLID, LineWidth(cell, 0.055, 3), RGB(214, 52, 44));
        dc.SelectObject(&checkPen);
        dc.SelectStockObject(HOLLOW_BRUSH);
        const CPoint center = CenterOf(*m_checkedGeneral, geometry);
        const int radius = RoundToInt(cell * 0.49);
        dc.Ellipse(center.x - radius, center.y - radius,
                   center.x + radius, center.y + radius);
    }

    if (m_selected) {
        CPen selectionPen(PS_SOLID, LineWidth(cell, 0.045, 3), RGB(22, 132, 91));
        dc.SelectObject(&selectionPen);
        dc.SelectStockObject(HOLLOW_BRUSH);
        const CPoint center = CenterOf(*m_selected, geometry);
        const int radius = RoundToInt(cell * 0.48);
        dc.Ellipse(center.x - radius, center.y - radius,
                   center.x + radius, center.y + radius);
    }

    // 空位用实心圆点，可吃子的位置用圆圈，两种提示不会混淆。
    CBrush destinationBrush(RGB(15, 125, 82));
    CPen capturePen(PS_SOLID, LineWidth(cell, 0.035, 2), RGB(15, 125, 82));
    for (const xq::Move& move : m_legalMoves) {
        const CPoint center = CenterOf(move.to, geometry);
        if (m_board.at(move.to).isEmpty()) {
            dc.SelectObject(&nullPen);
            dc.SelectObject(&destinationBrush);
            const int radius = std::max(4, RoundToInt(cell * 0.095));
            dc.Ellipse(center.x - radius, center.y - radius,
                       center.x + radius, center.y + radius);
        } else {
            dc.SelectObject(&capturePen);
            dc.SelectStockObject(HOLLOW_BRUSH);
            const int radius = RoundToInt(cell * 0.465);
            dc.Ellipse(center.x - radius, center.y - radius,
                       center.x + radius, center.y + radius);
        }
    }

    dc.SelectObject(oldBrush);
    dc.SelectObject(oldPen);
}

void CChessBoardCtrl::DrawBoardLines(CDC& dc, const Geometry& geometry) const
{
    CPen gridPen(PS_SOLID, LineWidth(geometry.cell, 0.018), RGB(100, 69, 31));
    CPen* oldPen = dc.SelectObject(&gridPen);

    for (int y = 0; y < xq::kBoardRows; ++y) {
        const CPoint left = CenterOf(xq::Position{0, y}, geometry);
        const CPoint right = CenterOf(xq::Position{8, y}, geometry);
        dc.MoveTo(left);
        dc.LineTo(right);
    }

    // 除左右边线外，竖线在楚河汉界处断开。
    for (int x = 0; x < xq::kBoardColumns; ++x) {
        if (x == 0 || x == 8) {
            dc.MoveTo(CenterOf(xq::Position{x, 0}, geometry));
            dc.LineTo(CenterOf(xq::Position{x, 9}, geometry));
        } else {
            dc.MoveTo(CenterOf(xq::Position{x, 0}, geometry));
            dc.LineTo(CenterOf(xq::Position{x, 4}, geometry));
            dc.MoveTo(CenterOf(xq::Position{x, 5}, geometry));
            dc.LineTo(CenterOf(xq::Position{x, 9}, geometry));
        }
    }

    dc.MoveTo(CenterOf(xq::Position{3, 0}, geometry));
    dc.LineTo(CenterOf(xq::Position{5, 2}, geometry));
    dc.MoveTo(CenterOf(xq::Position{5, 0}, geometry));
    dc.LineTo(CenterOf(xq::Position{3, 2}, geometry));
    dc.MoveTo(CenterOf(xq::Position{3, 7}, geometry));
    dc.LineTo(CenterOf(xq::Position{5, 9}, geometry));
    dc.MoveTo(CenterOf(xq::Position{5, 7}, geometry));
    dc.LineTo(CenterOf(xq::Position{3, 9}, geometry));
    dc.SelectObject(oldPen);

    CFont riverFont;
    riverFont.CreateFont(
        -std::max(16, RoundToInt(geometry.cell * 0.42)), 0, 0, 0, FW_BOLD,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"宋体");
    CFont* oldFont = dc.SelectObject(&riverFont);
    dc.SetTextColor(RGB(118, 81, 38));

    const CPoint leftTop = CenterOf(xq::Position{0, 4}, geometry);
    const CPoint rightBottom = CenterOf(xq::Position{8, 5}, geometry);
    CRect leftRiver(
        leftTop.x + RoundToInt(geometry.cell * 0.45),
        leftTop.y + RoundToInt(geometry.cell * 0.10),
        leftTop.x + RoundToInt(geometry.cell * 3.45),
        leftTop.y + RoundToInt(geometry.cell * 0.90));
    CRect rightRiver(
        rightBottom.x - RoundToInt(geometry.cell * 3.45),
        leftTop.y + RoundToInt(geometry.cell * 0.10),
        rightBottom.x - RoundToInt(geometry.cell * 0.45),
        leftTop.y + RoundToInt(geometry.cell * 0.90));
    dc.DrawText(L"楚  河", leftRiver, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    dc.DrawText(L"汉  界", rightRiver, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    dc.SelectObject(oldFont);
}

void CChessBoardCtrl::DrawCoordinates(CDC& dc, const Geometry& geometry) const
{
    CFont coordinateFont;
    coordinateFont.CreatePointFont(std::max(80, RoundToInt(geometry.cell * 1.6)), L"微软雅黑", &dc);
    CFont* oldFont = dc.SelectObject(&coordinateFont);
    dc.SetTextColor(RGB(120, 92, 56));

    for (int x = 0; x < xq::kBoardColumns; ++x) {
        const CPoint top = CenterOf(xq::Position{x, 0}, geometry);
        const CPoint bottom = CenterOf(xq::Position{x, 9}, geometry);
        CRect topRect(
            top.x - RoundToInt(geometry.cell * 0.30),
            top.y - RoundToInt(geometry.cell * 0.55),
            top.x + RoundToInt(geometry.cell * 0.30),
            top.y - RoundToInt(geometry.cell * 0.30));
        CRect bottomRect(
            bottom.x - RoundToInt(geometry.cell * 0.30),
            bottom.y + RoundToInt(geometry.cell * 0.30),
            bottom.x + RoundToInt(geometry.cell * 0.30),
            bottom.y + RoundToInt(geometry.cell * 0.55));
        CString number;
        number.Format(L"%d", x + 1);
        dc.DrawText(number, topRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        dc.DrawText(number, bottomRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    dc.SelectObject(oldFont);
}

void CChessBoardCtrl::DrawPieces(CDC& dc, const Geometry& geometry) const
{
    const double cell = geometry.cell;
    CBrush pieceBrush(RGB(248, 231, 190));
    CPen borderPen(PS_SOLID, LineWidth(cell, 0.025, 2), RGB(107, 74, 37));
    CFont pieceFont;
    pieceFont.CreateFont(
        -std::max(18, RoundToInt(cell * 0.48)), 0, 0, 0, FW_BOLD,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"宋体");
    CPen redSidePen(PS_SOLID, LineWidth(cell, 0.018), RGB(181, 42, 36));
    CPen blackSidePen(PS_SOLID, LineWidth(cell, 0.018), RGB(32, 45, 50));
    CFont* oldFont = dc.SelectObject(&pieceFont);
    CPen* oldPen = dc.SelectObject(&borderPen);
    CBrush* oldBrush = dc.SelectObject(&pieceBrush);

    for (int index = 0; index < xq::kBoardSize; ++index) {
        const xq::Position position = xq::toPosition(index);
        const xq::Piece piece = m_board.at(position);
        if (piece.isEmpty()) {
            continue;
        }

        const COLORREF sideColor = piece.side == xq::Side::Red
            ? RGB(181, 42, 36)
            : RGB(32, 45, 50);
        const CPoint center = CenterOf(position, geometry);
        const int outerRadius = RoundToInt(cell * 0.405);
        dc.SelectObject(&borderPen);
        dc.SelectObject(&pieceBrush);
        dc.Ellipse(center.x - outerRadius, center.y - outerRadius,
                   center.x + outerRadius, center.y + outerRadius);

        dc.SelectObject(piece.side == xq::Side::Red
                            ? static_cast<CPen*>(&redSidePen)
                            : static_cast<CPen*>(&blackSidePen));
        dc.SelectStockObject(HOLLOW_BRUSH);
        const int innerRadius = RoundToInt(cell * 0.335);
        dc.Ellipse(center.x - innerRadius, center.y - innerRadius,
                   center.x + innerRadius, center.y + innerRadius);

        dc.SetTextColor(sideColor);
        CRect textRect(
            center.x - RoundToInt(cell * 0.36),
            center.y - RoundToInt(cell * 0.40),
            center.x + RoundToInt(cell * 0.36),
            center.y + RoundToInt(cell * 0.40));
        const std::wstring name = Utf8ToWide(xq::pieceName(piece.type, piece.side));
        dc.DrawText(CString(name.c_str()), textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    dc.SelectObject(oldBrush);
    dc.SelectObject(oldPen);
    dc.SelectObject(oldFont);
}

void CChessBoardCtrl::DrawNotice(CDC& dc, const Geometry& geometry) const
{
    if (m_notice.IsEmpty() && !m_noticeImage.IsLoaded()) {
        return;
    }

    const CPoint center = CenterOf(xq::Position{4, 4}, geometry);
    if (m_noticeImage.IsLoaded()) {
        const int width = RoundToInt(geometry.cell * 5.4);
        const int height = RoundToInt(geometry.cell * 4.2);
        m_noticeImage.Draw(dc, CRect(center.x - width / 2, center.y - height / 2,
                                     center.x + width / 2, center.y + height / 2),
                           m_noticeOpacity);
        return;
    }

    // 图片缺失时使用文字提示牌，保证程序仍然可玩。
    const int halfWidth = RoundToInt(geometry.cell * 1.75);
    const int halfHeight = RoundToInt(geometry.cell * 0.72);
    CRect banner(center.x - halfWidth, center.y - halfHeight,
                 center.x + halfWidth, center.y + halfHeight);
    CPen border(PS_SOLID, LineWidth(geometry.cell, 0.035, 2), m_noticeColor);
    CBrush background(RGB(255, 249, 235));
    CPen* oldPen = dc.SelectObject(&border);
    CBrush* oldBrush = dc.SelectObject(&background);
    dc.RoundRect(banner, CPoint(18, 18));

    CFont font;
    font.CreateFont(-std::max(28, RoundToInt(geometry.cell * 0.72)),
                    0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"微软雅黑");
    CFont* oldFont = dc.SelectObject(&font);
    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(m_noticeColor);
    dc.DrawText(m_notice, banner, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    dc.SelectObject(oldFont);
    dc.SelectObject(oldBrush);
    dc.SelectObject(oldPen);
}

BOOL CChessBoardCtrl::OnEraseBkgnd(CDC* dc)
{
    // 背景已经在内存 DC 中绘制，禁止系统再次擦除以降低闪烁。
    return TRUE;
}

void CChessBoardCtrl::OnLButtonUp(UINT flags, CPoint point)
{
    const auto position = PositionAt(point);
    if (position) {
        CWnd* parent = GetParent();
        if (parent != nullptr) {
            parent->SendMessage(WM_XQ_SQUARE_CLICKED,
                                static_cast<WPARAM>(position->x),
                                static_cast<LPARAM>(position->y));
        }
    }
    CWnd::OnLButtonUp(flags, point);
}
