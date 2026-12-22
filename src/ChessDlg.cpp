#include "framework.h"
#include "ChessDlg.h"
#include "BoardSerializer.h"
#include "ResultDlg.h"
#include "TextUtils.h"

namespace {

CString WideString(const std::string& utf8Text)
{
    return CString(Utf8ToWide(utf8Text).c_str());
}

constexpr UINT_PTR kNoticeTimer = 1;
constexpr UINT kNoticeIntervalMs = 30;
constexpr ULONGLONG kFadeDurationMs = 1500;
constexpr ULONGLONG kTerminalHoldMs = 2000;
constexpr COLORREF kWindowBackground = RGB(244, 243, 239);

} // namespace

BEGIN_MESSAGE_MAP(CChessDlg, CDialogEx)
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_WM_CLOSE()
    ON_WM_TIMER()
    ON_WM_CTLCOLOR()
    ON_BN_CLICKED(IDC_BUTTON_START, &CChessDlg::OnStartGame)
    ON_BN_CLICKED(IDC_BUTTON_UNDO, &CChessDlg::OnUndoMove)
    ON_BN_CLICKED(IDC_BUTTON_RESIGN, &CChessDlg::OnResign)
    ON_BN_CLICKED(IDC_BUTTON_DRAW, &CChessDlg::OnOfferDraw)
    ON_BN_CLICKED(IDC_BUTTON_IMPORT, &CChessDlg::OnImportBoard)
    ON_BN_CLICKED(IDC_BUTTON_EXPORT, &CChessDlg::OnExportBoard)
    ON_COMMAND(ID_GAME_NEW, &CChessDlg::OnStartGame)
    ON_COMMAND(ID_GAME_UNDO, &CChessDlg::OnUndoMove)
    ON_COMMAND(ID_GAME_RESIGN, &CChessDlg::OnResign)
    ON_COMMAND(ID_GAME_DRAW, &CChessDlg::OnOfferDraw)
    ON_COMMAND(ID_FILE_IMPORT, &CChessDlg::OnImportBoard)
    ON_COMMAND(ID_FILE_EXPORT, &CChessDlg::OnExportBoard)
    ON_COMMAND(ID_FILE_EXIT, &CChessDlg::OnFileExit)
    ON_COMMAND(ID_HELP_GUIDE, &CChessDlg::OnHelpGuide)
    ON_COMMAND(ID_HELP_ABOUT, &CChessDlg::OnHelpAbout)
    ON_MESSAGE(WM_XQ_SQUARE_CLICKED, &CChessDlg::OnBoardSquareClicked)
END_MESSAGE_MAP()

CChessDlg::CChessDlg(CWnd* parent)
    : CDialogEx(IDD_CHESS_DIALOG, parent)
    , m_backgroundBrush(kWindowBackground)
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
    SetWindowText(L"中国象棋");

    m_titleFont.CreateFont(-34, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"微软雅黑");
    m_subtitleFont.CreatePointFont(100, L"微软雅黑");
    m_sectionFont.CreateFont(-19, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"微软雅黑");
    GetDlgItem(IDC_STATIC_TITLE)->SetFont(&m_titleFont);
    GetDlgItem(IDC_STATIC_SUBTITLE)->SetFont(&m_subtitleFont);
    GetDlgItem(IDC_STATIC_HISTORY_TITLE)->SetFont(&m_sectionFont);
    GetDlgItem(IDC_STATIC_CAPTURED_TITLE)->SetFont(&m_sectionFont);

    m_startButton.SubclassDlgItem(IDC_BUTTON_START, this);
    m_importButton.SubclassDlgItem(IDC_BUTTON_IMPORT, this);
    m_exportButton.SubclassDlgItem(IDC_BUTTON_EXPORT, this);
    m_undoButton.SubclassDlgItem(IDC_BUTTON_UNDO, this);
    m_resignButton.SubclassDlgItem(IDC_BUTTON_RESIGN, this);
    m_drawButton.SubclassDlgItem(IDC_BUTTON_DRAW, this);
    m_startButton.SetVisualStyle(CModernButton::VisualStyle::Primary);
    m_resignButton.SetVisualStyle(CModernButton::VisualStyle::Danger);

    m_history.SetExtendedStyle(m_history.GetExtendedStyle() | LVS_EX_FULLROWSELECT);
    m_history.InsertColumn(0, L"#", LVCFMT_CENTER, 40);
    m_history.InsertColumn(1, L"红方", LVCFMT_LEFT, 160);
    m_history.InsertColumn(2, L"黑方", LVCFMT_LEFT, 160);
    m_history.SetBkColor(RGB(255, 255, 255));
    m_history.SetTextBkColor(RGB(255, 255, 255));

    if (m_menu.LoadMenu(IDR_MAINMENU)) {
        SetMenu(&m_menu);
    }

    CWnd* placeholder = GetDlgItem(IDC_BOARD_PLACEHOLDER);
    CRect boardRect(16, 16, 500, 600);
    if (placeholder != nullptr) {
        placeholder->GetWindowRect(&boardRect);
        ScreenToClient(&boardRect);
        placeholder->DestroyWindow();
    }
    m_board.Create(this, boardRect, IDC_BOARD_PLACEHOLDER);

    CWnd* capturedPlaceholder = GetDlgItem(IDC_CAPTURED_PIECES);
    CRect capturedRect(500, 400, 740, 490);
    if (capturedPlaceholder != nullptr) {
        capturedPlaceholder->GetWindowRect(&capturedRect);
        ScreenToClient(&capturedRect);
        capturedPlaceholder->DestroyWindow();
    }
    m_captured.Create(this, capturedRect, IDC_CAPTURED_PIECES);

    CRect client;
    GetClientRect(&client);
    LayoutControls(client.Width(), client.Height());
    RefreshView();
    SetMessage(L"点击“开始对局”，由红方先行。Ctrl+Z 可悔棋。");
    return TRUE;
}

BOOL CChessDlg::PreTranslateMessage(MSG* message)
{
    if (message->message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000)) {
        if (message->wParam == 'Z') {
            OnUndoMove();
            return TRUE;
        }
        if (message->wParam == 'N') {
            OnStartGame();
            return TRUE;
        }
    }
    return CDialogEx::PreTranslateMessage(message);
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
    info->ptMinTrackSize.x = 1000;
    info->ptMinTrackSize.y = 740;
    CDialogEx::OnGetMinMaxInfo(info);
}

void CChessDlg::LayoutControls(int width, int height)
{
    if (width < 500 || height < 600) return;

    constexpr int margin = 26;
    constexpr int gap = 24;
    const int sideWidth = std::clamp(width / 3, 340, 400);
    const int sideX = width - margin - sideWidth;
    const int boardWidth = std::max(240, sideX - gap - margin);
    const int boardHeight = std::max(400, height - margin * 2 - 30);
    m_board.MoveWindow(margin, margin, boardWidth, boardHeight);

    auto move = [this](int id, int x, int y, int w, int h) {
        CWnd* control = GetDlgItem(id);
        if (control != nullptr) control->MoveWindow(x, y, w, h);
    };

    const bool compact = height < 850;
    int historyY = 0;
    if (compact) {
        // 矮窗口压缩垂直留白，但保留所有功能，不让控件互相覆盖。
        move(IDC_STATIC_TITLE, sideX, 14, sideWidth, 38);
        move(IDC_STATIC_SUBTITLE, sideX, 50, sideWidth, 24);
        move(IDC_STATIC_STATE_GROUP, sideX, 78, sideWidth, 118);
        move(IDC_STATIC_STATUS, sideX + 16, 98, sideWidth - 32, 24);
        move(IDC_STATIC_TURN, sideX + 16, 126, sideWidth - 32, 24);
        move(IDC_STATIC_MOVES, sideX + 16, 154, sideWidth - 32, 24);
        move(IDC_BUTTON_START, sideX, 208, sideWidth, 40);
        move(IDC_BUTTON_IMPORT, sideX, 258, (sideWidth - 10) / 2, 36);
        move(IDC_BUTTON_EXPORT, sideX + (sideWidth + 10) / 2, 258, (sideWidth - 10) / 2, 36);
        move(IDC_BUTTON_UNDO, sideX, 304, (sideWidth - 10) / 2, 36);
        move(IDC_BUTTON_RESIGN, sideX + (sideWidth + 10) / 2, 304, (sideWidth - 10) / 2, 36);
        move(IDC_BUTTON_DRAW, sideX, 348, sideWidth, 36);
        move(IDC_STATIC_SELECTION, sideX, 394, sideWidth, 58);
        move(IDC_STATIC_CAPTURED_TITLE, sideX, 458, sideWidth, 24);
        move(IDC_CAPTURED_PIECES, sideX, 486, sideWidth, 74);
        move(IDC_STATIC_HISTORY_TITLE, sideX, 572, sideWidth, 24);
        historyY = 600;
    } else {
        move(IDC_STATIC_TITLE, sideX, margin, sideWidth, 44);
        move(IDC_STATIC_SUBTITLE, sideX, margin + 46, sideWidth, 28);
        move(IDC_STATIC_STATE_GROUP, sideX, margin + 84, sideWidth, 142);
        move(IDC_STATIC_STATUS, sideX + 16, margin + 112, sideWidth - 32, 26);
        move(IDC_STATIC_TURN, sideX + 16, margin + 146, sideWidth - 32, 26);
        move(IDC_STATIC_MOVES, sideX + 16, margin + 180, sideWidth - 32, 26);
        move(IDC_BUTTON_START, sideX, margin + 242, sideWidth, 44);
        move(IDC_BUTTON_IMPORT, sideX, margin + 298, (sideWidth - 10) / 2, 40);
        move(IDC_BUTTON_EXPORT, sideX + (sideWidth + 10) / 2, margin + 298,
             (sideWidth - 10) / 2, 40);
        move(IDC_BUTTON_UNDO, sideX, margin + 350, (sideWidth - 10) / 2, 40);
        move(IDC_BUTTON_RESIGN, sideX + (sideWidth + 10) / 2, margin + 350,
             (sideWidth - 10) / 2, 40);
        move(IDC_BUTTON_DRAW, sideX, margin + 402, sideWidth, 40);
        move(IDC_STATIC_SELECTION, sideX, margin + 456, sideWidth, 70);
        move(IDC_STATIC_CAPTURED_TITLE, sideX, margin + 540, sideWidth, 28);
        move(IDC_CAPTURED_PIECES, sideX, margin + 574, sideWidth, 88);
        move(IDC_STATIC_HISTORY_TITLE, sideX, margin + 678, sideWidth, 28);
        historyY = margin + 714;
    }

    const int historyHeight = std::max(70, height - historyY - 82);
    move(IDC_LIST_HISTORY, sideX, historyY, sideWidth, historyHeight);
    move(IDC_STATIC_TIP, sideX, height - 58, sideWidth, 32);
    move(IDC_STATIC_MESSAGE, margin, height - 26, width - margin * 2, 20);

    const int moveColumnWidth = std::max(100, (sideWidth - 48) / 2);
    m_history.SetColumnWidth(1, moveColumnWidth);
    m_history.SetColumnWidth(2, moveColumnWidth);
}

HBRUSH CChessDlg::OnCtlColor(CDC* dc, CWnd* wnd, UINT ctlColor)
{
    if (ctlColor == CTLCOLOR_STATIC || ctlColor == CTLCOLOR_DLG) {
        dc->SetBkColor(kWindowBackground);
        dc->SetTextColor(RGB(53, 56, 60));
        if (wnd != nullptr) {
            const int id = wnd->GetDlgCtrlID();
            if (id == IDC_STATIC_TITLE) dc->SetTextColor(RGB(34, 65, 54));
            else if (id == IDC_STATIC_SUBTITLE || id == IDC_STATIC_TIP
                     || id == IDC_STATIC_MESSAGE) dc->SetTextColor(RGB(112, 116, 119));
            else if (id == IDC_STATIC_TURN) dc->SetTextColor(RGB(157, 54, 45));
        }
        return m_backgroundBrush;
    }
    return CDialogEx::OnCtlColor(dc, wnd, ctlColor);
}

bool CChessDlg::ConfirmDiscardCurrentGame()
{
    if (!m_game.isPlaying() || m_game.history().empty()) return true;
    return AfxMessageBox(L"当前对局尚未结束，此操作会清空行棋记录。是否继续？",
                         MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES;
}

void CChessDlg::OnStartGame()
{
    if (!ConfirmDiscardCurrentGame()) return;
    KillTimer(kNoticeTimer);
    m_reviewMode = false;
    m_resultDialogShown = false;
    m_game.startNewGame();
    ClearSelection();
    m_board.ClearNotice();
    RefreshView();
    SetMessage(L"新对局开始，红方先行。");
}

void CChessDlg::OnUndoMove()
{
    std::string error;
    if (!m_game.undoMove(&error)) {
        SetMessage(WideString(error));
        return;
    }
    KillTimer(kNoticeTimer);
    m_reviewMode = false;
    m_resultDialogShown = false;
    ClearSelection();
    m_board.ClearNotice();
    RefreshView();
    SetMessage(L"已撤销上一步，最后一条行棋记录已删除。");
    ShowCheckNotice();
}

void CChessDlg::OnResign()
{
    if (!m_game.isPlaying()) {
        SetMessage(L"只有进行中的对局可以认输。");
        return;
    }
    const CString side = WideString(xq::sideName(m_game.currentSide()));
    const int answer = AfxMessageBox(
        L"确认由" + side + L"认输吗？对方将直接获胜。",
        MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
    if (answer != IDYES) return;

    std::string error;
    if (m_game.resign(m_game.currentSide(), &error)) {
        ClearSelection();
        RefreshView();
        ShowGameResult();
    }
}

void CChessDlg::OnOfferDraw()
{
    if (!m_game.isPlaying()) {
        SetMessage(L"只有进行中的对局可以求和。");
        return;
    }

    // 同一台电脑双人操作：先由当前方发起，再由对方选择是否接受。
    if (m_game.hasDrawOffer()) {
        const CString offering = WideString(xq::sideName(m_game.drawOfferingSide()));
        const int answer = AfxMessageBox(
            offering + L"发起求和。对方是否接受？\n“是”判和棋，“否”拒绝并继续对局。",
            MB_YESNO | MB_ICONQUESTION);
        std::string error;
        if (m_game.respondDrawOffer(answer == IDYES, &error)) {
            if (m_game.isGameOver()) {
                RefreshView();
                ShowGameResult();
            } else {
                RefreshView();
                SetMessage(L"求和提议已被拒绝，对局继续。");
            }
        }
        return;
    }

    const CString side = WideString(xq::sideName(m_game.currentSide()));
    const int answer = AfxMessageBox(
        L"确认由" + side + L"向对方发起求和吗？",
        MB_YESNO | MB_ICONQUESTION);
    if (answer != IDYES) return;

    std::string error;
    if (m_game.offerDraw(m_game.currentSide(), &error)) {
        SetMessage(side + L"已发起求和。请再次点击“求和”，由对方选择接受或拒绝。");
        RefreshView();
    } else {
        SetMessage(WideString(error));
    }
}

void CChessDlg::OnImportBoard()
{
    if (!ConfirmDiscardCurrentGame()) return;
    const CString filter = L"中国象棋对局 (*.xqboard)|*.xqboard|所有文件 (*.*)|*.*||";
    CFileDialog dialog(TRUE, L"xqboard", nullptr,
                       OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, filter, this);
    if (dialog.DoModal() != IDOK) return;

    const std::string path = WideToUtf8(std::wstring(dialog.GetPathName().GetString()));
    xq::Board board;
    xq::Board openingBoard;
    xq::Side side = xq::Side::Red;
    xq::Side openingSide = xq::Side::Red;
    xq::GameStatus status = xq::GameStatus::Ready;
    std::vector<xq::Move> history;
    std::string error;
    if (!xq::BoardSerializer::loadFromFile(path, board, side, history, status,
                                           openingBoard, openingSide, &error)
        || !m_game.loadGame(board, side, history, status, openingBoard, openingSide, &error)) {
        AfxMessageBox(WideString(error), MB_ICONWARNING);
        return;
    }

    KillTimer(kNoticeTimer);
    m_reviewMode = m_game.isGameOver();
    m_resultDialogShown = false;
    ClearSelection();
    m_board.ClearNotice();
    RefreshView();
    CString message;
    message.Format(L"导入成功，已恢复 %d 步行棋记录。", m_game.moveCount());
    SetMessage(message);
    if (m_game.isGameOver()) ShowGameResult();
    else ShowCheckNotice();
}

void CChessDlg::OnExportBoard()
{
    const CString filter = L"中国象棋对局 (*.xqboard)|*.xqboard||";
    CFileDialog dialog(FALSE, L"xqboard", L"我的对局.xqboard",
                       OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, filter, this);
    if (dialog.DoModal() != IDOK) return;

    const std::string path = WideToUtf8(std::wstring(dialog.GetPathName().GetString()));
    std::string error;
    if (!xq::BoardSerializer::saveToFile(path, m_game.board(), m_game.currentSide(),
                                         m_game.history(), m_game.status(),
                                         m_game.openingBoard(), m_game.openingSide(), &error)) {
        AfxMessageBox(WideString(error), MB_ICONWARNING);
        return;
    }
    SetMessage(L"对局已导出：" + dialog.GetPathName());
}

LRESULT CChessDlg::OnBoardSquareClicked(WPARAM wParam, LPARAM lParam)
{
    if (!m_game.isPlaying()) {
        SetMessage(m_game.status() == xq::GameStatus::Ready
                       ? L"请先点击“开始对局”。"
                       : L"本局已经结束，可悔棋、开始新对局或导入对局。");
        return 0;
    }

    const xq::Position clicked{static_cast<int>(wParam), static_cast<int>(lParam)};
    const xq::Piece piece = m_game.board().at(clicked);
    if (m_selected && clicked == *m_selected) {
        ClearSelection();
        RefreshView();
        return 0;
    }
    if (piece.side == m_game.currentSide()) {
        SelectPiece(clicked);
        return 0;
    }
    if (!m_selected) {
        SetMessage(L"请先选择" + WideString(xq::sideName(m_game.currentSide())) + L"棋子。");
        return 0;
    }

    std::string error;
    if (!m_game.makeMove(*m_selected, clicked, &error)) {
        SetMessage(WideString(error));
        return 0;
    }

    KillTimer(kNoticeTimer);
    m_board.ClearNotice();
    ClearSelection();
    RefreshView();
    if (m_game.isGameOver()) ShowGameResult();
    else {
        SetMessage(L"走子成功。");
        ShowCheckNotice();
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
    m_captured.SetPieces(m_game.capturedPieces());

    CString status = L"当前状态：" + WideString(xq::statusText(m_game.status()));
    if (m_game.isPlaying() && m_game.isInCheck(m_game.currentSide())) status += L" · 将军";
    SetDlgItemText(IDC_STATIC_STATUS, status);
    SetDlgItemText(IDC_STATIC_TURN, m_game.isPlaying()
                       ? L"行棋方：" + WideString(xq::sideName(m_game.currentSide()))
                       : L"行棋方：—");
    CString moves;
    moves.Format(L"步数：%d 步", m_game.moveCount());
    SetDlgItemText(IDC_STATIC_MOVES, moves);
    SetDlgItemText(IDC_BUTTON_START,
                   m_game.status() == xq::GameStatus::Ready ? L"开始对局" : L"重新开始");
    GetDlgItem(IDC_BUTTON_UNDO)->EnableWindow(m_game.canUndo());
    GetDlgItem(IDC_BUTTON_RESIGN)->EnableWindow(m_game.isPlaying());
    GetDlgItem(IDC_BUTTON_DRAW)->EnableWindow(m_game.isPlaying());
    SetDlgItemText(IDC_BUTTON_DRAW,
                   m_game.hasDrawOffer() ? L"回应求和" : L"求和");
    SetDlgItemText(IDC_STATIC_STATUS,
                   m_reviewMode ? L"当前状态：复盘中 · " + WideString(xq::statusText(m_game.status()))
                                : status);

    if (m_selected) {
        const xq::Piece piece = m_game.board().at(*m_selected);
        CString selection;
        selection.Format(L"已选：%s%s    %s\n共 %d 个合法落点",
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
    m_history.DeleteAllItems();
    int rowCount = 0;
    for (const xq::MoveRecord& record : history) {
        // 残局可能由黑方先行，应按实际阵营和回合号落列，不能简单按奇偶步分红黑。
        const int row = std::max(0, record.fullMoveNumber - 1);
        while (rowCount <= row) {
            CString round;
            round.Format(L"%d", rowCount + 1);
            m_history.InsertItem(rowCount, round);
            ++rowCount;
        }
        const int column = record.side == xq::Side::Black ? 2 : 1;
        m_history.SetItemText(row, column, MoveRecordText(record));
    }
    if (rowCount > 0) m_history.EnsureVisible(rowCount - 1, FALSE);
}

CString CChessDlg::NoticeAssetPath(const CString& imageName) const
{
    CString exePath;
    GetModuleFileName(nullptr, exePath.GetBuffer(MAX_PATH), MAX_PATH);
    exePath.ReleaseBuffer();
    const int slash = exePath.ReverseFind(L'\\');
    if (slash >= 0) exePath = exePath.Left(slash);
    return exePath + L"\\assets\\" + imageName + L".png";
}

void CChessDlg::StartNotice(const CString& imageName, const CString& fallbackText,
                            COLORREF color, bool terminal)
{
    KillTimer(kNoticeTimer);
    if (!m_board.SetNoticeImage(NoticeAssetPath(imageName))) {
        m_board.SetNotice(fallbackText, color);
    }
    m_noticeStartedAt = GetTickCount64();
    m_terminalNotice = terminal;
    SetTimer(kNoticeTimer, kNoticeIntervalMs, nullptr);
}

void CChessDlg::ShowCheckNotice()
{
    if (m_game.isPlaying() && m_game.isInCheck(m_game.currentSide())) {
        StartNotice(L"将军", L"将  军", RGB(183, 58, 45), false);
        SetMessage(L"将军！请" + WideString(xq::sideName(m_game.currentSide())) + L"应将。");
    }
}

void CChessDlg::ShowGameResult()
{
    if (!m_game.isGameOver()) return;
    if (m_resultDialogShown) return;

    CString image = L"绝杀";
    CString fallback = L"绝  杀";
    COLORREF color = RGB(173, 50, 40);
    if (m_game.status() == xq::GameStatus::Draw) {
        image = L"和棋";
        fallback = L"和  棋";
        color = RGB(68, 104, 88);
    } else if (m_game.resultDetail().find("困毙") != std::string::npos) {
        image = L"困毙";
        fallback = L"困  毙";
        color = RGB(55, 71, 76);
    }
    StartNotice(image, fallback, color, true);
    SetMessage(WideString(m_game.resultDetail()));
}

void CChessDlg::PresentResultDialog()
{
    if (!m_game.isGameOver() || m_resultDialogShown) return;
    m_resultDialogShown = true;

    CString title = L"和棋";
    if (m_game.status() == xq::GameStatus::RedWon) title = L"红方胜出";
    else if (m_game.status() == xq::GameStatus::BlackWon) title = L"黑方胜出";
    CResultDlg dialog(title, WideString(m_game.resultDetail()), this);
    if (dialog.DoModal() == IDOK) {
        m_game.startNewGame();
        m_reviewMode = false;
        m_resultDialogShown = false;
        m_board.ClearNotice();
        ClearSelection();
        RefreshView();
        SetMessage(L"新对局开始，红方先行。");
    } else {
        m_reviewMode = true;
        m_board.ClearNotice();
        SetMessage(L"复盘模式：可悔棋和导出；悔棋后可继续对局。");
        RefreshView();
    }
}

void CChessDlg::OnTimer(UINT_PTR timerId)
{
    if (timerId == kNoticeTimer) {
        const ULONGLONG elapsed = GetTickCount64() - m_noticeStartedAt;
        const double progress = std::min(1.0,
            static_cast<double>(elapsed) / static_cast<double>(kFadeDurationMs));
        m_board.SetNoticeOpacity(static_cast<BYTE>(progress * 255.0));

        if (m_terminalNotice && elapsed >= kFadeDurationMs + kTerminalHoldMs) {
            KillTimer(kNoticeTimer);
            PresentResultDialog();
        } else if (!m_terminalNotice && elapsed >= kFadeDurationMs) {
            KillTimer(kNoticeTimer);
            m_board.ClearNotice();
        }
    }
    CDialogEx::OnTimer(timerId);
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
    KillTimer(kNoticeTimer);
    if (ConfirmDiscardCurrentGame()) CDialogEx::OnClose();
}

void CChessDlg::OnHelpGuide()
{
    AfxMessageBox(
        L"基本操作\n"
        L"红方先行。点击己方棋子后，绿色圆点表示可走的空位，绿色圆圈表示可吃子位置。"
        L"“悔棋”或 Ctrl+Z 撤销一步并删除最后一条记录；“认输”使对方直接获胜。"
        L"当前方点击“求和”发起提议，对方再次点击后选择接受或拒绝。\n\n"
        L"终局规则\n"
        L"支持将死、困毙、认输、协议和棋、三次重复局面和长将裁定。"
        L"同一局面且同一方行棋出现三次时，无论单方长将、双方循环将军或其他重复，均判和棋。\n\n"
        L"复盘\n"
        L"选择“回到棋盘”可复盘、悔棋和导出，未悔棋前不能继续走子。\n\n"
        L"导入与导出\n"
        L"导出文件保存起始局面、当前局面、行棋方、终局状态和历史着法。", 
        MB_ICONINFORMATION);
}

void CChessDlg::OnHelpAbout()
{
    AfxMessageBox(
        L"中国象棋 Chess v3.0\n\n基于 C++17、Visual Studio 2022 与 MFC实现。\n"
        L"支持完整走子规则、悔棋、认输、求和、重复局面与长将判和"
        L"支持导入导出", 
        MB_ICONINFORMATION);
}
