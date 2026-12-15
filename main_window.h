#pragma once

#include "include_model.h"
#include "project_scanner.h"
#include "hierarchy_exporter.h"
#include "tree_view.h"
#include <windows.h>
#include <string>

class MainWindow
{
public:
    MainWindow(HINSTANCE hInstance);
    ~MainWindow();

    bool Create(int nCmdShow);
    HWND GetHwnd() const noexcept { return m_hwnd; }

    static ATOM RegisterWindowClass(HINSTANCE hInstance);

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static INT_PTR CALLBACK AboutDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);
    void OnCreate();
    void OnSize(int width, int height);
    void OnCommand(WORD id);
    void OnTreeSelectionChanged(LPNMTREEVIEWW info);

    void BrowseFolder();
    void AnalyzeProject();
    void ClearProject();
    void RefreshTree();
    void ShowWelcomeInDetails();
    void ShowSummaryInDetails();
    void ShowNodeDetails(const std::wstring& nodeKey);
    void ExportWithDialog(const IHierarchyExporter& exporter, const wchar_t* filter, const wchar_t* defaultExt);
    void ExportAndOpenHtml();
    void UpdateStatusBar(const std::wstring& text);

    bool ShowSystemIncludes() const;
    bool ShowCyclesOnly() const;

    HINSTANCE m_hInstance = nullptr;
    HWND m_hwnd = nullptr;
    HWND m_editPath = nullptr;
    HWND m_btnBrowse = nullptr;
    HWND m_btnAnalyze = nullptr;
    HWND m_btnClear = nullptr;
    HWND m_chkSystem = nullptr;
    HWND m_chkCycles = nullptr;
    HWND m_btnExpand = nullptr;
    HWND m_btnCollapse = nullptr;
    HWND m_btnHtml = nullptr;
    HWND m_editDetails = nullptr;
    HWND m_statusBar = nullptr;

    HFONT m_uiFont = nullptr;
    HFONT m_monoFont = nullptr;

    HierarchyTreeView m_treeView;
    ProjectScanner m_scanner;
    IncludeGraph m_graph;
};
