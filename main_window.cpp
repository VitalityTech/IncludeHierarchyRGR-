#include "pch.h"
#include "main_window.h"
#include "Resource.h"

MainWindow::MainWindow(HINSTANCE hInstance)
    : m_hInstance(hInstance)
{
}

MainWindow::~MainWindow()
{
    if (m_uiFont) DeleteObject(m_uiFont);
    if (m_monoFont) DeleteObject(m_monoFont);
}

ATOM MainWindow::RegisterWindowClass(HINSTANCE hInstance)
{
    WCHAR szClass[100]{};
    LoadStringW(hInstance, IDC_INCLUDEHIERARCHYRGR, szClass, 100);

    WNDCLASSEXW wcex{};
    wcex.cbSize = sizeof(WNDCLASSEXW);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = MainWindow::StaticWndProc;
    wcex.hInstance = hInstance;
    wcex.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcex.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_INCLUDEHIERARCHYRGR);
    wcex.lpszClassName = szClass;

    return RegisterClassExW(&wcex);
}

bool MainWindow::Create(int nCmdShow)
{
    WCHAR szTitle[128]{};
    WCHAR szClass[100]{};
    LoadStringW(m_hInstance, IDS_APP_TITLE, szTitle, 128);
    LoadStringW(m_hInstance, IDC_INCLUDEHIERARCHYRGR, szClass, 100);

    m_hwnd = CreateWindowExW(
        0,
        szClass,
        szTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1120, 720,
        nullptr,
        nullptr,
        m_hInstance,
        this);

    if (!m_hwnd)
    {
        return false;
    }

    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);
    return true;
}

LRESULT CALLBACK MainWindow::StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE)
    {
        auto cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
    }
    else
    {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self)
    {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
        OnCreate();
        return 0;

    case WM_SIZE:
        OnSize(LOWORD(lParam), HIWORD(lParam));
        return 0;

    case WM_COMMAND:
        OnCommand(LOWORD(wParam));
        return 0;

    case WM_NOTIFY:
    {
        auto hdr = reinterpret_cast<LPNMHDR>(lParam);
        if (hdr && hdr->idFrom == IDC_TREE_HIERARCHY && hdr->code == TVN_SELCHANGEDW)
        {
            OnTreeSelectionChanged(reinterpret_cast<LPNMTREEVIEWW>(lParam));
        }
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(m_hwnd, msg, wParam, lParam);
}

void MainWindow::OnCreate()
{
    m_uiFont = CreateFontW(
        -15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    m_monoFont = CreateFontW(
        -14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");

    m_editPath = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        0, 0, 100, 26, m_hwnd, reinterpret_cast<HMENU>(IDC_EDIT_PATH), m_hInstance, nullptr);

    m_btnBrowse = CreateWindowExW(
        0, L"BUTTON", L"Обрати папку...",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 120, 28, m_hwnd, reinterpret_cast<HMENU>(IDC_BTN_BROWSE), m_hInstance, nullptr);

    m_btnAnalyze = CreateWindowExW(
        0, L"BUTTON", L"Аналізувати",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
        0, 0, 110, 28, m_hwnd, reinterpret_cast<HMENU>(IDC_BTN_ANALYZE), m_hInstance, nullptr);

    m_btnClear = CreateWindowExW(
        0, L"BUTTON", L"Очистити",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 95, 28, m_hwnd, reinterpret_cast<HMENU>(IDC_BTN_CLEAR), m_hInstance, nullptr);

    m_chkSystem = CreateWindowExW(
        0, L"BUTTON", L"Показувати системні <...>",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
        0, 0, 200, 24, m_hwnd, reinterpret_cast<HMENU>(IDC_CHK_SYSTEM), m_hInstance, nullptr);
    SendMessageW(m_chkSystem, BM_SETCHECK, BST_CHECKED, 0);

    m_chkCycles = CreateWindowExW(
        0, L"BUTTON", L"Лише файли з циклами",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
        0, 0, 180, 24, m_hwnd, reinterpret_cast<HMENU>(IDC_CHK_CYCLES_ONLY), m_hInstance, nullptr);

    m_btnExpand = CreateWindowExW(
        0, L"BUTTON", L"Розгорнути все",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 120, 26, m_hwnd, reinterpret_cast<HMENU>(IDC_BTN_EXPAND), m_hInstance, nullptr);

    m_btnCollapse = CreateWindowExW(
        0, L"BUTTON", L"Згорнути все",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 115, 26, m_hwnd, reinterpret_cast<HMENU>(IDC_BTN_COLLAPSE), m_hInstance, nullptr);

    m_btnHtml = CreateWindowExW(
        0, L"BUTTON", L"Відкрити HTML-граф",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 155, 26, m_hwnd, reinterpret_cast<HMENU>(IDC_BTN_EXPORT_HTML), m_hInstance, nullptr);

    m_treeView.Create(m_hwnd, m_hInstance, IDC_TREE_HIERARCHY);

    m_editDetails = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
        0, 0, 100, 100, m_hwnd, reinterpret_cast<HMENU>(IDC_EDIT_DETAILS), m_hInstance, nullptr);

    m_statusBar = CreateWindowExW(
        0, STATUSCLASSNAMEW, L"",
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0, m_hwnd, reinterpret_cast<HMENU>(IDC_STATUS_BAR), m_hInstance, nullptr);

    HWND controls[] = {
        m_editPath, m_btnBrowse, m_btnAnalyze, m_btnClear,
        m_chkSystem, m_chkCycles, m_btnExpand, m_btnCollapse, m_btnHtml, m_statusBar
    };
    for (HWND ctrl : controls)
    {
        SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(m_uiFont), TRUE);
    }
    m_treeView.SetFont(m_uiFont);
    SendMessageW(m_editDetails, WM_SETFONT, reinterpret_cast<WPARAM>(m_monoFont), TRUE);

    ShowWelcomeInDetails();

    UpdateStatusBar(L"Готово до роботи. Оберіть папку C++ проєкту.");
}

void MainWindow::OnSize(int width, int height)
{
    const int margin = 10;
    const int row1Y = 10;
    const int row2Y = 44;

    int statusH = 24;
    if (m_statusBar)
    {
        SendMessageW(m_statusBar, WM_SIZE, 0, 0);
        RECT sr{};
        GetWindowRect(m_statusBar, &sr);
        statusH = sr.bottom - sr.top;
    }

    int btnClearW = 95;
    int btnAnalyzeW = 115;
    int btnBrowseW = 130;
    int editW = std::max(120, width - margin * 5 - btnBrowseW - btnAnalyzeW - btnClearW);

    MoveWindow(m_editPath, margin, row1Y, editW, 26, TRUE);
    MoveWindow(m_btnBrowse, margin * 2 + editW, row1Y - 1, btnBrowseW, 28, TRUE);
    MoveWindow(m_btnAnalyze, margin * 3 + editW + btnBrowseW, row1Y - 1, btnAnalyzeW, 28, TRUE);
    MoveWindow(m_btnClear, margin * 4 + editW + btnBrowseW + btnAnalyzeW, row1Y - 1, btnClearW, 28, TRUE);

    MoveWindow(m_chkSystem, margin, row2Y, 210, 24, TRUE);
    MoveWindow(m_chkCycles, margin + 215, row2Y, 185, 24, TRUE);
    MoveWindow(m_btnExpand, margin + 410, row2Y - 1, 120, 26, TRUE);
    MoveWindow(m_btnCollapse, margin + 538, row2Y - 1, 115, 26, TRUE);
    MoveWindow(m_btnHtml, margin + 661, row2Y - 1, 155, 26, TRUE);

    int contentY = 78;
    int contentH = std::max(100, height - contentY - statusH - margin);
    int leftW = std::max(240, (width - margin * 3) * 55 / 100);
    int rightW = std::max(200, width - margin * 3 - leftW);

    m_treeView.Move(margin, contentY, leftW, contentH);
    MoveWindow(m_editDetails, margin * 2 + leftW, contentY, rightW, contentH, TRUE);
}

void MainWindow::OnCommand(WORD id)
{
    switch (id)
    {
    case IDM_OPEN_FOLDER:
    case IDC_BTN_BROWSE:
        BrowseFolder();
        break;

    case IDM_ANALYZE:
    case IDC_BTN_ANALYZE:
        AnalyzeProject();
        break;

    case IDM_CLEAR:
    case IDC_BTN_CLEAR:
        ClearProject();
        break;

    case IDC_CHK_SYSTEM:
    case IDC_CHK_CYCLES_ONLY:
        RefreshTree();
        break;

    case IDM_EXPAND_ALL:
    case IDC_BTN_EXPAND:
        m_treeView.ExpandAll();
        break;

    case IDM_COLLAPSE_ALL:
    case IDC_BTN_COLLAPSE:
        m_treeView.CollapseAll();
        break;

    case IDM_EXPORT_TXT:
        ExportWithDialog(TextTreeExporter{}, L"Текстові файли (*.txt)\0*.txt\0Усі файли (*.*)\0*.*\0", L"txt");
        break;

    case IDM_EXPORT_DOT:
        ExportWithDialog(DotExporter{}, L"Graphviz DOT (*.dot)\0*.dot\0Усі файли (*.*)\0*.*\0", L"dot");
        break;

    case IDM_EXPORT_HTML:
        ExportWithDialog(HtmlReportExporter{}, L"HTML-звіт (*.html)\0*.html\0Усі файли (*.*)\0*.*\0", L"html");
        break;

    case IDC_BTN_EXPORT_HTML:
        ExportAndOpenHtml();
        break;

    case IDM_ABOUT:
        DialogBoxW(m_hInstance, MAKEINTRESOURCEW(IDD_ABOUTBOX), m_hwnd, MainWindow::AboutDlgProc);
        break;

    case IDM_EXIT:
        DestroyWindow(m_hwnd);
        break;
    }
}

void MainWindow::OnTreeSelectionChanged(LPNMTREEVIEWW info)
{
    if (!info)
    {
        return;
    }
    if (m_graph.GetNodes().empty() && m_graph.GetRootDirectory().empty())
    {
        ShowWelcomeInDetails();
        return;
    }
    std::wstring key = m_treeView.GetNodeKeyFromItem(info->itemNew.hItem);
    if (key.empty())
    {
        ShowSummaryInDetails();
    }
    else
    {
        ShowNodeDetails(key);
    }
}

void MainWindow::BrowseFolder()
{
    IFileOpenDialog* dlg = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg));
    if (SUCCEEDED(hr) && dlg)
    {
        DWORD options = 0;
        dlg->GetOptions(&options);
        dlg->SetOptions(options | FOS_PICKFOLDERS | FOS_PATHMUSTEXIST);
        dlg->SetTitle(L"Оберіть папку C++ проєкту");

        if (SUCCEEDED(dlg->Show(m_hwnd)))
        {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dlg->GetResult(&item)) && item)
            {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)
                {
                    SetWindowTextW(m_editPath, path);
                    CoTaskMemFree(path);
                    AnalyzeProject();
                }
                item->Release();
            }
        }
        dlg->Release();
    }
}

void MainWindow::AnalyzeProject()
{
    WCHAR pathBuf[MAX_PATH * 2]{};
    GetWindowTextW(m_editPath, pathBuf, MAX_PATH * 2);
    std::filesystem::path rootDir(pathBuf);

    if (rootDir.empty() || !std::filesystem::exists(rootDir))
    {
        MessageBoxW(m_hwnd, L"Вкажіть існуючу папку C++ проєкту.", L"Помилка", MB_OK | MB_ICONWARNING);
        return;
    }

    UpdateStatusBar(L"Сканування файлів...");
    m_graph = m_scanner.ScanDirectory(rootDir);
    RefreshTree();
    ShowSummaryInDetails();

    const ProjectStats& st = m_graph.GetStats();
    std::wostringstream status;
    status << L"Файлів: " << st.totalFiles
           << L" | #include: " << st.totalIncludes
           << L" | Глибина: " << st.maxDepth
           << L" | Циклів: " << st.cycleCount;
    UpdateStatusBar(status.str());
}

void MainWindow::ClearProject()
{
    m_graph.Clear();
    m_treeView.Clear();
    SetWindowTextW(m_editPath, L"");
    ShowWelcomeInDetails();
    UpdateStatusBar(L"Очищено. Оберіть папку C++ проєкту.");
}

void MainWindow::RefreshTree()
{
    m_treeView.Populate(m_graph, ShowSystemIncludes(), ShowCyclesOnly());
}

void MainWindow::ShowWelcomeInDetails()
{
    SetWindowTextW(
        m_editDetails,
        L"Оберіть папку стороннього C++ проєкту та натисніть «Аналізувати».\r\n\r\n"
        L"Програма побудує дерево #include-ієрархії файлів, визначить циклічні\r\n"
        L"залежності та дозволить експортувати результат у TXT, DOT або HTML/SVG.");
}

void MainWindow::ShowSummaryInDetails()
{
    const ProjectStats& st = m_graph.GetStats();
    std::wostringstream out;
    out << L"=== ЗАГАЛЬНА СТАТИСТИКА ПРОЄКТУ ===\r\n";
    out << L"Папка: " << m_graph.GetRootDirectory().wstring() << L"\r\n\r\n";
    out << L"Усього файлів:        " << st.totalFiles << L"\r\n";
    out << L"  Заголовків (.h):    " << st.headerFiles << L"\r\n";
    out << L"  Модулів (.cpp):     " << st.sourceFiles << L"\r\n\r\n";
    out << L"Усього #include:      " << st.totalIncludes << L"\r\n";
    out << L"  Локальних (\"...\"): " << st.localIncludes << L"\r\n";
    out << L"  Системних (<...>):  " << st.systemIncludes << L"\r\n";
    out << L"  Не знайдено:        " << st.missingIncludes << L"\r\n\r\n";
    out << L"Макс. глибина:        " << st.maxDepth << L"\r\n";
    out << L"Виявлено циклів:      " << st.cycleCount << L"\r\n";

    if (!m_graph.GetCycles().empty())
    {
        out << L"\r\n=== ЦИКЛІЧНІ ЗАЛЕЖНОСТІ ===\r\n";
        for (const auto& cycle : m_graph.GetCycles())
        {
            for (size_t i = 0; i < cycle.size(); ++i)
            {
                if (i > 0) out << L" -> ";
                out << cycle[i];
            }
            out << L"\r\n";
        }
    }

    SetWindowTextW(m_editDetails, out.str().c_str());
}

void MainWindow::ShowNodeDetails(const std::wstring& nodeKey)
{
    auto node = m_graph.FindNode(nodeKey);
    if (!node)
    {
        ShowSummaryInDetails();
        return;
    }

    std::wostringstream out;
    out << L"Файл: " << node->GetId() << L"\r\n";
    out << L"Шлях: " << node->GetFullPath().wstring() << L"\r\n";
    out << L"Тип:  " << (node->GetKind() == FileKind::Source ? L"Модуль реалізації (.cpp/.c)" : L"Заголовний файл (.h/.hpp)") << L"\r\n";
    out << L"Цикл: " << (node->HasCycle() ? L"ТАК (бере участь у циклі)" : L"Ні") << L"\r\n\r\n";

    out << L"--- Підключає (#include) [" << node->GetIncludes().size() << L"] ---\r\n";
    for (const auto& inc : node->GetIncludes())
    {
        out << L"  [рядок " << inc.GetLineNumber() << L"] ";
        if (inc.GetType() == IncludeType::System)
        {
            out << L"<" << inc.GetRawTarget() << L"> (системний)\r\n";
        }
        else if (inc.GetStatus() == ResolveStatus::Resolved)
        {
            out << L"\"" << inc.GetRawTarget() << L"\" -> " << inc.GetResolvedKey() << L"\r\n";
        }
        else
        {
            out << L"\"" << inc.GetRawTarget() << L"\" [НЕ ЗНАЙДЕНО]\r\n";
        }
    }

    out << L"\r\n--- Підключається у файлах (Included By) [" << node->GetIncludedBy().size() << L"] ---\r\n";
    if (node->GetIncludedBy().empty())
    {
        out << L"  (кореневий файл — не підключається іншими файлами)\r\n";
    }
    else
    {
        for (const auto& parent : node->GetIncludedBy())
        {
            out << L"  <- " << parent << L"\r\n";
        }
    }

    SetWindowTextW(m_editDetails, out.str().c_str());
}

void MainWindow::ExportWithDialog(const IHierarchyExporter& exporter, const wchar_t* filter, const wchar_t* defaultExt)
{
    if (m_graph.GetNodes().empty())
    {
        MessageBoxW(m_hwnd, L"Спочатку проаналізуйте C++ проєкт.", L"Інформація", MB_OK | MB_ICONINFORMATION);
        return;
    }

    WCHAR fileBuf[MAX_PATH]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = m_hwnd;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = defaultExt;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

    if (GetSaveFileNameW(&ofn))
    {
        if (exporter.Export(m_graph, fileBuf, ShowSystemIncludes()))
        {
            UpdateStatusBar(std::wstring(L"Експортовано: ") + fileBuf);
        }
        else
        {
            MessageBoxW(m_hwnd, L"Не вдалося зберегти файл.", L"Помилка", MB_OK | MB_ICONERROR);
        }
    }
}

void MainWindow::ExportAndOpenHtml()
{
    if (m_graph.GetNodes().empty())
    {
        MessageBoxW(m_hwnd, L"Спочатку проаналізуйте C++ проєкт.", L"Інформація", MB_OK | MB_ICONINFORMATION);
        return;
    }

    std::filesystem::path tempHtml = std::filesystem::temp_directory_path() / L"include_hierarchy_report.html";
    HtmlReportExporter exporter;
    if (exporter.Export(m_graph, tempHtml, ShowSystemIncludes()))
    {
        ShellExecuteW(m_hwnd, L"open", tempHtml.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        UpdateStatusBar(L"HTML-граф відкрито у браузері.");
    }
    else
    {
        MessageBoxW(m_hwnd, L"Помилка створення HTML-звіту.", L"Помилка", MB_OK | MB_ICONERROR);
    }
}

void MainWindow::UpdateStatusBar(const std::wstring& text)
{
    if (m_statusBar)
    {
        SendMessageW(m_statusBar, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }
}

bool MainWindow::ShowSystemIncludes() const
{
    return SendMessageW(m_chkSystem, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

bool MainWindow::ShowCyclesOnly() const
{
    return SendMessageW(m_chkCycles, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

INT_PTR CALLBACK MainWindow::AboutDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM)
{
    if (msg == WM_INITDIALOG)
    {
        return TRUE;
    }
    if (msg == WM_COMMAND && (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL))
    {
        EndDialog(hDlg, LOWORD(wParam));
        return TRUE;
    }
    return FALSE;
}
