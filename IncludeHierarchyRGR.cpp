#include "pch.h"
#include "Resource.h"
#include "main_window.h"

int APIENTRY wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    HRESULT hrCom = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_TREEVIEW_CLASSES | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    MainWindow::RegisterWindowClass(hInstance);
    MainWindow mainWindow(hInstance);

    if (!mainWindow.Create(nCmdShow))
    {
        if (SUCCEEDED(hrCom)) CoUninitialize();
        return FALSE;
    }

    HACCEL hAccel = LoadAcceleratorsW(hInstance, MAKEINTRESOURCEW(IDC_INCLUDEHIERARCHYRGR));
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        if (!TranslateAcceleratorW(mainWindow.GetHwnd(), hAccel, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (SUCCEEDED(hrCom))
    {
        CoUninitialize();
    }
    return static_cast<int>(msg.wParam);
}
