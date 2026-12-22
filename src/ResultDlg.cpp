#include "framework.h"
#include "ResultDlg.h"

BEGIN_MESSAGE_MAP(CResultDlg, CDialogEx)
    ON_WM_CTLCOLOR()
    ON_BN_CLICKED(IDOK, &CResultDlg::OnRestart)
    ON_BN_CLICKED(IDCANCEL, &CResultDlg::OnBackToBoard)
END_MESSAGE_MAP()

CResultDlg::CResultDlg(const CString& title, const CString& detail, CWnd* parent)
    : CDialogEx(IDD_RESULT_DIALOG, parent)
    , m_title(title)
    , m_detail(detail)
    , m_background(RGB(248, 247, 243))
{
}

BOOL CResultDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    SetWindowText(L"对局结果");
    CenterWindow(GetParent());

    m_titleFont.CreateFont(-30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"微软雅黑");
    m_detailFont.CreatePointFont(110, L"微软雅黑");

    // 控件来自 Chess.rc，并作为对话框成员管理生命周期，不使用未释放的 new。
    m_titleLabel.SubclassDlgItem(IDC_RESULT_TITLE, this);
    m_detailLabel.SubclassDlgItem(IDC_RESULT_DETAIL, this);
    m_restartButton.SubclassDlgItem(IDOK, this);
    m_backButton.SubclassDlgItem(IDCANCEL, this);

    m_titleLabel.SetWindowText(m_title);
    m_detailLabel.SetWindowText(m_detail);
    m_titleLabel.SetFont(&m_titleFont);
    m_detailLabel.SetFont(&m_detailFont);
    m_restartButton.SetVisualStyle(CModernButton::VisualStyle::Primary);
    m_backButton.SetVisualStyle(CModernButton::VisualStyle::Secondary);

    m_restartButton.SetFocus();
    return FALSE;
}

void CResultDlg::OnRestart()
{
    EndDialog(IDOK);
}

void CResultDlg::OnBackToBoard()
{
    EndDialog(IDCANCEL);
}

HBRUSH CResultDlg::OnCtlColor(CDC* dc, CWnd* wnd, UINT ctlColor)
{
    if (ctlColor == CTLCOLOR_STATIC || ctlColor == CTLCOLOR_DLG) {
        dc->SetBkMode(TRANSPARENT);
        dc->SetTextColor(RGB(49, 56, 52));
        dc->SetBkColor(RGB(248, 247, 243));
        return m_background;
    }
    return CDialogEx::OnCtlColor(dc, wnd, ctlColor);
}
