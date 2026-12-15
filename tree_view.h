#pragma once

#include "include_model.h"
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <set>

class HierarchyTreeView
{
public:
    bool Create(HWND parent, HINSTANCE hInstance, int controlId);
    void Move(int x, int y, int width, int height);
    void SetFont(HFONT font);

    void Populate(const IncludeGraph& graph, bool showSystem, bool cyclesOnly);
    void Clear();
    void ExpandAll();
    void CollapseAll();

    std::wstring GetNodeKeyFromItem(HTREEITEM item) const;

private:
    void InsertNodeRecursive(
        HTREEITEM parentItem,
        const IncludeGraph& graph,
        const std::wstring& nodeId,
        bool showSystem,
        std::set<std::wstring>& activePath,
        int depthLimit);

    void SetExpandStateRecursive(HTREEITEM item, UINT action);
    HTREEITEM InsertTextItem(HTREEITEM parent, const std::wstring& text, const std::wstring& nodeKey);

    HWND m_hwnd = nullptr;
    std::vector<std::wstring> m_itemKeys;
};
