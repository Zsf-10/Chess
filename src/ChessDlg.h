#pragma once

#include "resource.h"
#include "ChessBoardCtrl.h"
#include "ChessGame.h"
#include "CapturedPiecesCtrl.h"
#include "ModernButton.h"

class CChessDlg final : public CDialogEx {
public:
    explicit CChessDlg(CWnd* parent = nullptr);

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_CHESS_DIALOG };
#endif

protected:
    void DoDataExchange(CDataExchange* dataExchange) override;
    BOOL OnInitDialog() override;
    BOOL PreTranslateMessage(MSG* message) override;
    afx_msg void OnSize(UINT type, int width, int height);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* info);
    afx_msg void OnClose();
    afx_msg void OnTimer(UINT_PTR timerId);
    afx_msg HBRUSH OnCtlColor(CDC* dc, CWnd* wnd, UINT ctlColor);

    afx_msg void OnStartGame();
    afx_msg void OnUndoMove();
    afx_msg void OnResign();
    afx_msg void OnOfferDraw();
    afx_msg void OnImportBoard();
    afx_msg void OnExportBoard();
    afx_msg void OnFileExit();
    afx_msg void OnHelpGuide();
    afx_msg void OnHelpAbout();
    afx_msg LRESULT OnBoardSquareClicked(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()

private:
    void LayoutControls(int width, int height);
    void SelectPiece(const xq::Position& position);
    void ClearSelection();
    void RefreshView();
    void ShowCheckNotice();
    void StartNotice(const CString& imageName, const CString& fallbackText,
                     COLORREF color, bool terminal);
    void ShowGameResult();
    void PresentResultDialog();
    CString NoticeAssetPath(const CString& imageName) const;
    void SetMessage(const CString& message);
    bool ConfirmDiscardCurrentGame();
    static CString MoveRecordText(const xq::MoveRecord& record);

    xq::ChessGame m_game;
    CChessBoardCtrl m_board;
    CCapturedPiecesCtrl m_captured;
    CListCtrl m_history;
    CMenu m_menu;

    CModernButton m_startButton;
    CModernButton m_importButton;
    CModernButton m_exportButton;
    CModernButton m_undoButton;
    CModernButton m_resignButton;
    CModernButton m_drawButton;

    CBrush m_backgroundBrush;
    CFont m_titleFont;
    CFont m_subtitleFont;
    CFont m_sectionFont;

    std::optional<xq::Position> m_selected;
    std::vector<xq::Move> m_selectedMoves;

    bool m_reviewMode = false;
    bool m_resultDialogShown = false;
    ULONGLONG m_noticeStartedAt = 0;
    bool m_terminalNotice = false;
};
