#include "pch.h"
#include "tree_view.h"

bool HierarchyTreeView::Create(HWND parent, HINSTANCE hInstance, int controlId)
{
    m_hwnd = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_TREEVIEWW,
        L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | TVS_HASLINES | TVS_LINESATROOT | TVS_HASBUTTONS | TVS_SHOWSELALWAYS,
        0, 0, 100, 100,
        parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(controlId)),
        hInstance,
        nullptr);

    return m_hwnd != nullptr;
}

void HierarchyTreeView::Move(int x, int y, int width, int height)
{
    if (m_hwnd)
    {
        MoveWindow(m_hwnd, x, y, width, height, TRUE);
    }
}

void HierarchyTreeView::SetFont(HFONT font)
{
    if (m_hwnd && font)
    {
        SendMessageW(m_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
}

void HierarchyTreeView::Clear()
{
    if (!m_hwnd)
    {
        return;
    }

    SendMessageW(m_hwnd, WM_SETREDRAW, FALSE, 0);
    TreeView_DeleteAllItems(m_hwnd);
    m_itemKeys.clear();
    SendMessageW(m_hwnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(m_hwnd, nullptr, TRUE);
}

void HierarchyTreeView::Populate(const IncludeGraph& graph, bool showSystem, bool cyclesOnly)
{
    if (!m_hwnd)
    {
        return;
    }

    SendMessageW(m_hwnd, WM_SETREDRAW, FALSE, 0);
    TreeView_DeleteAllItems(m_hwnd);
    m_itemKeys.clear();

    auto roots = graph.GetRootNodes();
    for (const auto& root : roots)
    {
        if (cyclesOnly && !root->HasCycle())
        {
            continue;
        }
        std::set<std::wstring> activePath;
        InsertNodeRecursive(TVI_ROOT, graph, root->GetId(), showSystem, activePath, 24);
    }

    if (cyclesOnly && TreeView_GetCount(m_hwnd) == 0)
    {
        for (const auto& [id, node] : graph.GetNodes())
        {
            if (node->HasCycle())
            {
                std::set<std::wstring> activePath;
                InsertNodeRecursive(TVI_ROOT, graph, id, showSystem, activePath, 16);
            }
        }
    }

    SendMessageW(m_hwnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(m_hwnd, nullptr, TRUE);
}

void HierarchyTreeView::InsertNodeRecursive(
    HTREEITEM parentItem,
    const IncludeGraph& graph,
    const std::wstring& nodeId,
    bool showSystem,
    std::set<std::wstring>& activePath,
    int depthLimit)
{
    auto node = graph.FindNode(nodeId);
    if (!node || depthLimit <= 0)
    {
        return;
    }

    std::wstring label = node->GetId();
    label += (node->GetKind() == FileKind::Source) ? L"  [CPP]" : L"  [H]";
    if (node->HasCycle())
    {
        label += L"  [CYCLE]";
    }

    HTREEITEM currentItem = InsertTextItem(parentItem, label, node->GetId());
    if (!currentItem)
    {
        return;
    }

    if (!activePath.insert(nodeId).second)
    {
        return;
    }

    for (const auto& inc : node->GetIncludes())
    {
        if (inc.GetType() == IncludeType::System && !showSystem)
        {
            continue;
        }

        if (inc.GetStatus() == ResolveStatus::Resolved)
        {
            if (activePath.find(inc.GetResolvedKey()) != activePath.end())
            {
                InsertTextItem(currentItem, inc.GetResolvedKey() + L"  [CYCLE REF]", inc.GetResolvedKey());
            }
            else
            {
                InsertNodeRecursive(currentItem, graph, inc.GetResolvedKey(), showSystem, activePath, depthLimit - 1);
            }
        }
        else if (inc.GetStatus() == ResolveStatus::ExternalSystem)
        {
            InsertTextItem(currentItem, L"<" + inc.GetRawTarget() + L">  [SYSTEM]", L"");
        }
        else
        {
            InsertTextItem(currentItem, L"\"" + inc.GetRawTarget() + L"\"  [MISSING]", L"");
        }
    }

    activePath.erase(nodeId);
}

HTREEITEM HierarchyTreeView::InsertTextItem(HTREEITEM parent, const std::wstring& text, const std::wstring& nodeKey)
{
    m_itemKeys.push_back(nodeKey);
    LPARAM idx = static_cast<LPARAM>(m_itemKeys.size() - 1);

    TVINSERTSTRUCTW tvis{};
    tvis.hParent = parent;
    tvis.hInsertAfter = TVI_LAST;
    tvis.item.mask = TVIF_TEXT | TVIF_PARAM;
    tvis.item.pszText = const_cast<LPWSTR>(text.c_str());
    tvis.item.lParam = idx;

    return TreeView_InsertItem(m_hwnd, &tvis);
}

void HierarchyTreeView::ExpandAll()
{
    HTREEITEM root = TreeView_GetRoot(m_hwnd);
    while (root)
    {
        SetExpandStateRecursive(root, TVE_EXPAND);
        root = TreeView_GetNextSibling(m_hwnd, root);
    }
}

void HierarchyTreeView::CollapseAll()
{
    HTREEITEM root = TreeView_GetRoot(m_hwnd);
    while (root)
    {
        SetExpandStateRecursive(root, TVE_COLLAPSE);
        root = TreeView_GetNextSibling(m_hwnd, root);
    }
}

void HierarchyTreeView::SetExpandStateRecursive(HTREEITEM item, UINT action)
{
    TreeView_Expand(m_hwnd, item, action);
    HTREEITEM child = TreeView_GetChild(m_hwnd, item);
    while (child)
    {
        SetExpandStateRecursive(child, action);
        child = TreeView_GetNextSibling(m_hwnd, child);
    }
}

std::wstring HierarchyTreeView::GetNodeKeyFromItem(HTREEITEM item) const
{
    if (!m_hwnd || !item)
    {
        return {};
    }

    TVITEMW tvi{};
    tvi.mask = TVIF_PARAM;
    tvi.hItem = item;
    if (TreeView_GetItem(m_hwnd, &tvi))
    {
        size_t idx = static_cast<size_t>(tvi.lParam);
        if (idx < m_itemKeys.size())
        {
            return m_itemKeys[idx];
        }
    }
    return {};
}
