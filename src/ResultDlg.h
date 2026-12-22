#pragma once

#include "resource.h"
#include "ModernButton.h"

// 终局结果对话框。DoModal 返回 IDOK 表示重新开始，IDCANCEL 表示回到棋盘。
class CResultDlg final : public CDialogEx {
public:
    CResultDlg(const CString& title, const CString& detail, CWnd* parent = nullptr);

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_RESULT_DIALOG };
#endif

protected:
    BOOL OnInitDialog() override;
    afx_msg void OnRestart();
    afx_msg void OnBackToBoard();
    afx_msg HBRUSH OnCtlColor(CDC* dc, CWnd* wnd, UINT ctlColor);
    DECLARE_MESSAGE_MAP()

private:
    CString m_title;
    CString m_detail;
    CBrush m_background;
    CFont m_titleFont;
    CFont m_detailFont;
    CStatic m_titleLabel;
    CStatic m_detailLabel;
    CModernButton m_restartButton;
    CModernButton m_backButton;
};
