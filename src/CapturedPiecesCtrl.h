#pragma once

#include "Board.h"

// 双方损失棋子面板。显示数据来自 ChessGame，悔棋时同步刷新。
class CCapturedPiecesCtrl final : public CWnd {
public:
    BOOL Create(CWnd* parent, const CRect& rect, UINT controlId);
    void SetPieces(const std::vector<xq::Piece>& capturedPieces);

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* dc);
    DECLARE_MESSAGE_MAP()

private:
    void DrawRow(CDC& dc, const CRect& row, xq::Side side,
                 const std::vector<const xq::Piece*>& pieces) const;
    std::vector<xq::Piece> m_pieces;
};
