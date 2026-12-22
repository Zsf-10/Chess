#include "framework.h"
#include "ChessDlg.h"

namespace {

// 应用类仍放在 main.cpp 中，不额外增加入口文件。
// 由它完成 MFC 标准的应用初始化并管理主窗口生命周期。
class CChessApp final : public CWinApp {
public:
    BOOL InitInstance() override
    {
        if (!CWinApp::InitInstance()) {
            ::MessageBoxW(nullptr, L"MFC 应用初始化失败。", L"中国象棋",
                          MB_OK | MB_ICONERROR);
            return FALSE;
        }

        // SysListView32 属于 WIN95 公共控件类别。
        // 不额外请求本程序未使用的 ICC_STANDARD_CLASSES 类别。
        INITCOMMONCONTROLSEX commonControls{};
        commonControls.dwSize = sizeof(commonControls);
        commonControls.dwICC = ICC_WIN95_CLASSES;
        InitCommonControlsEx(&commonControls);

        SetRegistryKey(L"CourseDesign");

        CChessDlg mainDialog;
        m_pMainWnd = &mainDialog;
        const INT_PTR result = mainDialog.DoModal();
        if (result == -1) {
            const DWORD errorCode = ::GetLastError();
            CString message;
            message.Format(L"主窗口创建失败，Windows 错误码：%lu。\n"
                           L"请确认 Chess.rc 已包含在项目中并重新生成解决方案。",
                           errorCode);
            ::MessageBoxW(nullptr, message, L"中国象棋", MB_OK | MB_ICONERROR);
        }

        // 主对话框关闭后结束消息循环，进程由 wWinMain 正常退出。
        return FALSE;
    }
};

CChessApp theApp;

} // namespace

// Windows 图形程序入口，作用相当于控制台程序中的 main。
// 按 AfxWinInit → InitApplication → InitInstance → Run 的顺序启动 MFC。
int WINAPI wWinMain(
    _In_ HINSTANCE instance,
    _In_opt_ HINSTANCE previousInstance,
    _In_ PWSTR commandLine,
    _In_ int showCommand)
{
    UNREFERENCED_PARAMETER(previousInstance);
    UNREFERENCED_PARAMETER(commandLine);

    if (!AfxWinInit(instance, nullptr, ::GetCommandLineW(), showCommand)) {
        ::MessageBoxW(nullptr, L"AfxWinInit 初始化失败。", L"中国象棋",
                      MB_OK | MB_ICONERROR);
        return 1;
    }

    if (!theApp.InitApplication()) {
        ::MessageBoxW(nullptr, L"应用程序初始化失败。", L"中国象棋",
                      MB_OK | MB_ICONERROR);
        return 1;
    }

    if (!theApp.InitInstance()) {
        return theApp.ExitInstance();
    }

    theApp.Run();
    return theApp.ExitInstance();
}
