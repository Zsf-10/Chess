#include "framework.h"
#include "ChessDlg.h"
#include "BoardSerializer.h"
#include "TextUtils.h"

namespace {

CString WideString(const std::string& utf8Text)
{
    return CString(Utf8ToWide(utf8Text).c_str());
}

} // namespace

BEGIN_MESSAGE_MAP(CChessDlg, CDialogEx)
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_WM_CLOSE()
    ON_BN_CLICKED(IDC_BUTTON_START, &CChessDlg::OnStartGame)
    ON_BN_CLICKED(IDC_BUTTON_IMPORT, &CChessDlg::OnImportBoard)
    ON_BN_CLICKED(IDC_BUTTON_EXPORT, &CChessDlg::OnExportBoard)
    ON_COMMAND(ID_GAME_NEW, &CChessDlg::OnStartGame)
    ON_COMMAND(ID_FILE_IMPORT, &CChessDlg::OnImportBoard)
    ON_COMMAND(ID_FILE_EXPORT, &CChessDlg::OnExportBoard)
    ON_COMMAND(ID_FILE_EXIT, &CChessDlg::OnFileExit)
    ON_COMMAND(ID_HELP_GUIDE, &CChessDlg::OnHelpGuide)
    ON_COMMAND(ID_HELP_ABOUT, &CChessDlg::OnHelpAbout)
    ON_MESSAGE(WM_XQ_SQUARE_CLICKED, &CChessDlg::OnBoardSquareClicked)
END_MESSAGE_MAP()

CChessDlg::CChessDlg(CWnd* parent)
    : CDialogEx(IDD_CHESS_DIALOG, parent)
{
}

void CChessDlg::DoDataExchange(CDataExchange* dataExchange)
{
    CDialogEx::DoDataExchange(dataExchange);
    DDX_Control(dataExchange, IDC_LIST_HISTORY, m_history);
}

BOOL CChessDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    m_history.SetExtendedStyle(
        m_history.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_history.InsertColumn(0, L"回合", LVCFMT_CENTER, 48);
    m_history.InsertColumn(1, L"红方", LVCFMT_LEFT, 175);
    m_history.InsertColumn(2, L"黑方", LVCFMT_LEFT, 175);

    if (m_menu.LoadMenu(IDR_MAINMENU)) {
        SetMenu(&m_menu);
    }

    // 资源编辑器中的占位静态文本只用于确定初始位置，随后由棋盘控件替换。
    CWnd* placeholder = GetDlgItem(IDC_BOARD_PLACEHOLDER);
    CRect boardRect(16, 16, 500, 600);
    if (placeholder != nullptr) {
        placeholder->GetWindowRect(&boardRect);
        ScreenToClient(&boardRect);
        placeholder->DestroyWindow();
    }
    m_board.Create(this, boardRect, IDC_BOARD_PLACEHOLDER);

    CRect client;
    GetClientRect(&client);
    LayoutControls(client.Width(), client.Height());
    RefreshView();
    SetMessage(L"点击“开始对局”后，由红方先行。");
    return TRUE;
}

void CChessDlg::OnSize(UINT type, int width, int height)
{
    CDialogEx::OnSize(type, width, height);
    if (m_board.GetSafeHwnd() != nullptr && m_history.GetSafeHwnd() != nullptr) {
        LayoutControls(width, height);
    }
}

void CChessDlg::OnGetMinMaxInfo(MINMAXINFO* info)
{
    // 限制最小尺寸，避免右侧按钮和行棋记录被压缩到无法使用。
    info->ptMinTrackSize.x = 1000;
    info->ptMinTrackSize.y = 720;
    CDialogEx::OnGetMinMaxInfo(info);
}

void CChessDlg::LayoutControls(int width, int height)
{
    if (width < 400 || height < 400) {
        return;
    }

    constexpr int margin = 24;
    constexpr int gap = 22;
    const int sideWidth = std::clamp(width / 3, 310, 380);
    const int sideX = width - margin - sideWidth;
    const int boardWidth = std::max(200, sideX - gap - margin);
    const int boardHeight = std::max(300, height - margin * 2 - 28);
    m_board.MoveWindow(margin, margin, boardWidth, boardHeight);

    auto moveControl = [this](int id, int x, int y, int w, int h) {
        CWnd* control = GetDlgItem(id);
        if (control != nullptr) {
            control->MoveWindow(x, y, w, h);
        }
    };

    // 给中文字体预留足够的实际像素高度，避免高 DPI 下字形顶部被裁切。
    moveControl(IDC_STATIC_TITLE, sideX, margin, sideWidth, 40);
    moveControl(IDC_STATIC_SUBTITLE, sideX, margin + 44, sideWidth, 28);
    moveControl(IDC_STATIC_STATE_GROUP, sideX, margin + 84, sideWidth, 142);
    moveControl(IDC_STATIC_STATUS, sideX + 14, margin + 112, sideWidth - 28, 26);
    moveControl(IDC_STATIC_TURN, sideX + 14, margin + 146, sideWidth - 28, 26);
    moveControl(IDC_STATIC_MOVES, sideX + 14, margin + 180, sideWidth - 28, 26);
    moveControl(IDC_BUTTON_START, sideX, margin + 242, sideWidth, 44);
    moveControl(IDC_BUTTON_IMPORT, sideX, margin + 298, (sideWidth - 10) / 2, 40);
    moveControl(IDC_BUTTON_EXPORT, sideX + (sideWidth + 10) / 2,
                margin + 298, (sideWidth - 10) / 2, 40);
    moveControl(IDC_STATIC_SELECTION, sideX, margin + 352, sideWidth, 78);
    moveControl(IDC_STATIC_HISTORY_TITLE, sideX, margin + 444, sideWidth, 28);

    const int historyY = margin + 480;
    const int historyHeight = std::max(100, height - historyY - 92);
    moveControl(IDC_LIST_HISTORY, sideX, historyY, sideWidth, historyHeight);
    moveControl(IDC_STATIC_TIP, sideX, height - 70, sideWidth, 42);
    moveControl(IDC_STATIC_MESSAGE, margin, height - 26, width - margin * 2, 20);

    // 侧栏宽度变化时同步调整两列着法文字的显示宽度。
    if (m_history.GetSafeHwnd() != nullptr) {
        const int moveColumnWidth = std::max(100, (sideWidth - 56) / 2);
        m_history.SetColumnWidth(1, moveColumnWidth);
        m_history.SetColumnWidth(2, moveColumnWidth);
    }
}

bool CChessDlg::ConfirmDiscardCurrentGame()
{
    if (!m_game.isPlaying() || m_game.history().empty()) {
        return true;
    }

    const int answer = AfxMessageBox(
        L"当前对局尚未结束，此操作会清空行棋记录。是否继续？",
        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);
    return answer == IDYES;
}

void CChessDlg::OnStartGame()
{
    if (!ConfirmDiscardCurrentGame()) {
        return;
    }

    m_game.startNewGame();
    ClearSelection();
    RefreshView();
    SetMessage(L"新对局开始，红方先行。");
}

void CChessDlg::OnImportBoard()
{
    if (!ConfirmDiscardCurrentGame()) {
        return;
    }

    const CString filter =
        L"中国象棋棋盘 (*.xqboard)|*.xqboard|所有文件 (*.*)|*.*||";
    CFileDialog fileDialog(TRUE, L"xqboard", nullptr,
                           OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
                           filter, this);
    if (fileDialog.DoModal() != IDOK) {
        return;
    }

    const std::string path = WideToUtf8(
        std::wstring(fileDialog.GetPathName().GetString()));
    xq::Board loadedBoard;
    xq::Side currentSide = xq::Side::Red;
    std::vector<xq::Move> loadedHistory;
    std::string error;
    if (!xq::BoardSerializer::loadFromFile(
            path, loadedBoard, currentSide, loadedHistory, &error)
        || !m_game.loadGame(loadedBoard, currentSide, loadedHistory, &error)) {
        AfxMessageBox(WideString(error), MB_ICONWARNING);
        return;
    }

    ClearSelection();
    RefreshView();
    CString importMessage;
    importMessage.Format(L"导入成功，已恢复 %d 步行棋记录。", m_game.moveCount());
    SetMessage(importMessage);
    if (!m_game.isPlaying()) {
        ShowGameResult();
    }
}

void CChessDlg::OnExportBoard()
{
    const CString filter = L"中国象棋棋盘 (*.xqboard)|*.xqboard||";
    CFileDialog fileDialog(FALSE, L"xqboard", L"我的对局.xqboard",
                           OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY,
                           filter, this);
    if (fileDialog.DoModal() != IDOK) {
        return;
    }

    const std::string path = WideToUtf8(
        std::wstring(fileDialog.GetPathName().GetString()));
    std::string error;
    if (!xq::BoardSerializer::saveToFile(
            path, m_game.board(), m_game.currentSide(), m_game.history(), &error)) {
        AfxMessageBox(WideString(error), MB_ICONWARNING);
        return;
    }

    SetMessage(L"棋盘已导出：" + fileDialog.GetPathName());
}

LRESULT CChessDlg::OnBoardSquareClicked(WPARAM wParam, LPARAM lParam)
{
    if (!m_game.isPlaying()) {
        SetMessage(m_game.status() == xq::GameStatus::Ready
                       ? L"请先点击“开始对局”。"
                       : L"本局已经结束，可开始新对局或导入棋盘。");
        return 0;
    }

    const xq::Position clicked{
        static_cast<int>(wParam), static_cast<int>(lParam)};
    const xq::Piece piece = m_game.board().at(clicked);

    if (m_selected && clicked == *m_selected) {
        ClearSelection();
        RefreshView();
        return 0;
    }

    // 点击当前方其他棋子时直接切换选择，不把它误判为吃己方子。
    if (piece.side == m_game.currentSide()) {
        SelectPiece(clicked);
        return 0;
    }

    if (!m_selected) {
        SetMessage(L"请先选择" + WideString(xq::sideName(m_game.currentSide()))
                   + L"棋子。");
        return 0;
    }

    std::string error;
    if (!m_game.makeMove(*m_selected, clicked, &error)) {
        SetMessage(WideString(error));
        return 0;
    }

    ClearSelection();
    RefreshView();
    if (m_game.isPlaying() && m_game.isInCheck(m_game.currentSide())) {
        SetMessage(L"将军！请" + WideString(xq::sideName(m_game.currentSide()))
                   + L"应将。");
    } else {
        SetMessage(L"走子成功。");
    }

    if (!m_game.isPlaying()) {
        ShowGameResult();
    }
    return 0;
}

void CChessDlg::SelectPiece(const xq::Position& position)
{
    m_selected = position;
    m_selectedMoves = m_game.rules().legalMovesForPiece(
        m_game.board(), m_game.currentSide(), position);
    RefreshView();
}

void CChessDlg::ClearSelection()
{
    m_selected.reset();
    m_selectedMoves.clear();
}

CString CChessDlg::MoveRecordText(const xq::MoveRecord& record)
{
    return WideString(xq::moveText(record));
}

void CChessDlg::RefreshView()
{
    std::optional<xq::Position> checkedGeneral;
    if (m_game.isPlaying() && m_game.isInCheck(m_game.currentSide())) {
        checkedGeneral = m_game.board().findGeneral(m_game.currentSide());
    }
    m_board.SetPosition(m_game.board(), m_game.lastMove(), m_selected,
                        m_selectedMoves, checkedGeneral);

    CString status = L"当前状态：" + WideString(xq::statusText(m_game.status()));
    if (m_game.isPlaying() && m_game.isInCheck(m_game.currentSide())) {
        status += L" · 将军！";
    }
    SetDlgItemText(IDC_STATIC_STATUS, status);

    CString turn = L"行棋方：—";
    if (m_game.isPlaying()) {
        turn = L"行棋方：" + WideString(xq::sideName(m_game.currentSide()));
    }
    SetDlgItemText(IDC_STATIC_TURN, turn);

    CString moves;
    moves.Format(L"步数：%d 步", m_game.moveCount());
    SetDlgItemText(IDC_STATIC_MOVES, moves);
    SetDlgItemText(IDC_BUTTON_START,
                    m_game.status() == xq::GameStatus::Ready
                        ? L"开始对局"
                        : L"重新开始");

    if (m_selected) {
        const xq::Piece piece = m_game.board().at(*m_selected);
        CString selection;
        selection.Format(
            L"已选：%s%s\n%s\n共 %d 个合法落点",
            WideString(xq::sideName(piece.side)).GetString(),
            WideString(xq::pieceName(piece.type, piece.side)).GetString(),
            WideString(xq::positionText(*m_selected)).GetString(),
            static_cast<int>(m_selectedMoves.size()));
        SetDlgItemText(IDC_STATIC_SELECTION, selection);
    } else {
        SetDlgItemText(IDC_STATIC_SELECTION,
                        L"未选择棋子\n点击当前行棋方的棋子查看合法落点。");
    }

    const auto& history = m_game.history();
    const int rowCount = static_cast<int>((history.size() + 1) / 2);
    m_history.DeleteAllItems();
    for (int row = 0; row < rowCount; ++row) {
        CString round;
        round.Format(L"%d", row + 1);
        m_history.InsertItem(row, round);

        const std::size_t redIndex = static_cast<std::size_t>(row * 2);
        if (redIndex < history.size()) {
            m_history.SetItemText(row, 1, MoveRecordText(history[redIndex]));
        }
        const std::size_t blackIndex = redIndex + 1;
        if (blackIndex < history.size()) {
            m_history.SetItemText(row, 2, MoveRecordText(history[blackIndex]));
        }
    }
    if (rowCount > 0) {
        m_history.EnsureVisible(rowCount - 1, FALSE);
    }
}

void CChessDlg::ShowGameResult()
{
    if (m_game.status() != xq::GameStatus::RedWon
        && m_game.status() != xq::GameStatus::BlackWon) {
        return;
    }

    const xq::Side winner = m_game.status() == xq::GameStatus::RedWon
        ? xq::Side::Red
        : xq::Side::Black;
    const xq::Side loser = xq::oppositeSide(winner);
    const CString reason = m_game.isInCheck(loser)
        ? L"对方将帅已无路可走（将死）。"
        : L"对方无任何合法着法（困毙）。";

    CString result;
    result.Format(L"%s获胜！\n%s\n总步数：%d 步。",
                  WideString(xq::sideName(winner)).GetString(),
                  reason.GetString(), m_game.moveCount());
    AfxMessageBox(result, MB_ICONINFORMATION);
}

void CChessDlg::SetMessage(const CString& message)
{
    SetDlgItemText(IDC_STATIC_MESSAGE, message);
}

void CChessDlg::OnFileExit()
{
    SendMessage(WM_CLOSE);
}

void CChessDlg::OnClose()
{
    if (ConfirmDiscardCurrentGame()) {
        CDialogEx::OnClose();
    }
}

void CChessDlg::OnHelpGuide()
{
    AfxMessageBox(
        L"基本操作\n"
        L"点击“开始对局”，红方先行。点击己方棋子后，绿色圆点表示可走的空位，"
        L"绿色圆圈表示可吃子的对方棋子。再次点击已选棋子可取消选择。\n\n"
        L"第一版规则\n"
        L"支持将帅九宫、飞将、士仕斜行、象相不过河与塞象眼、马腿、车直行、"
        L"炮架、兵卒过河，以及禁止送将和将帅照面。被将死或困毙的一方判负。\n\n"
        L"导入与导出\n"
        L"新版导出会保存当前布局、行棋方和行棋历史；导入 .xqboard 文件后，"
        L"会恢复记录并可以继续进行本地双人对战。旧版仅布局文件也可以导入，"
        L"但其中没有可恢复的历史记录。",
        MB_ICONINFORMATION);
}

void CChessDlg::OnHelpAbout()
{
    AfxMessageBox(
        L"中国象棋\n\n"
        L"基于 C++17、Visual Studio 2022 与 MFC。\n"
        L"规则引擎与图形界面分离，棋子由程序使用 GDI 实时绘制，"
        L"不依赖 Qt、外部图片、网络服务或第三方象棋引擎。",
        MB_ICONINFORMATION);
}
