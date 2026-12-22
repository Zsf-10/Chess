#pragma once

#include "resource.h"
#include "ChessBoardCtrl.h"
#include "ChessGame.h"

class CChessDlg final : public CDialogEx {
public:
    explicit CChessDlg(CWnd* parent = nullptr);

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_CHESS_DIALOG };
#endif

protected:
    void DoDataExchange(CDataExchange* dataExchange) override;
    BOOL OnInitDialog() override;
    afx_msg void OnSize(UINT type, int width, int height);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* info);
    afx_msg void OnClose();

    afx_msg void OnStartGame();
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
    void ShowGameResult();
    void SetMessage(const CString& message);
    bool ConfirmDiscardCurrentGame();
    static CString MoveRecordText(const xq::MoveRecord& record);

    xq::ChessGame m_game;
    CChessBoardCtrl m_board;
    CListCtrl m_history;
    CMenu m_menu;

    std::optional<xq::Position> m_selected;
    std::vector<xq::Move> m_selectedMoves;
};
