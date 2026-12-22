#pragma once

#include "Board.h"
#include "NoticeImage.h"

// wParam 为列，lParam 为行；点击有效棋盘交叉点时发给父窗口。
constexpr UINT WM_XQ_SQUARE_CLICKED = WM_USER + 101;

// 棋盘控件只负责显示和坐标转换，不自行修改对局。
class CChessBoardCtrl final : public CWnd {
public:
    BOOL Create(CWnd* parent, const CRect& rect, UINT controlId);
    void SetPosition(const xq::Board& board,
                     const std::optional<xq::Move>& lastMove,
                     const std::optional<xq::Position>& selected,
                     const std::vector<xq::Move>& legalMoves,
                     const std::optional<xq::Position>& checkedGeneral);
    void SetNotice(const CString& text, COLORREF color = RGB(173, 54, 43));
    bool SetNoticeImage(const CString& filePath);
    void ClearNotice();
    void SetNoticeOpacity(BYTE opacity);

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* dc);
    afx_msg void OnLButtonUp(UINT flags, CPoint point);
    DECLARE_MESSAGE_MAP()

private:
    struct Geometry {
        double cell = 60.0;
        CPoint origin{0, 0};
    };

    Geometry GetGeometry() const;
    CPoint CenterOf(const xq::Position& position, const Geometry& geometry) const;
    std::optional<xq::Position> PositionAt(CPoint point) const;
    void DrawBackground(CDC& dc, const Geometry& geometry) const;
    void DrawHighlights(CDC& dc, const Geometry& geometry) const;
    void DrawBoardLines(CDC& dc, const Geometry& geometry) const;
    void DrawCoordinates(CDC& dc, const Geometry& geometry) const;
    void DrawPieces(CDC& dc, const Geometry& geometry) const;
    void DrawNotice(CDC& dc, const Geometry& geometry) const;
    bool IsLegalDestination(const xq::Position& position) const;

    xq::Board m_board;
    std::optional<xq::Move> m_lastMove;
    std::optional<xq::Position> m_selected;
    std::vector<xq::Move> m_legalMoves;
    std::optional<xq::Position> m_checkedGeneral;
    CString m_notice;
    COLORREF m_noticeColor = RGB(173, 54, 43);
    CNoticeImage m_noticeImage;
    BYTE m_noticeOpacity = 255;
};
