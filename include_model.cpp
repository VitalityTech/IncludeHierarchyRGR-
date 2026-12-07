#include "pch.h"
#include "include_model.h"

IncludeDirective::IncludeDirective(std::wstring rawTarget, IncludeType type, int lineNumber)
    : m_rawTarget(std::move(rawTarget))
    , m_type(type)
    , m_lineNumber(lineNumber)
    , m_status(type == IncludeType::System ? ResolveStatus::ExternalSystem : ResolveStatus::Missing)
{
}

void IncludeDirective::SetResolved(const std::wstring& key)
{
    m_resolvedKey = key;
    m_status = ResolveStatus::Resolved;
}

SourceFileNode::SourceFileNode(std::wstring id, std::wstring fileName, std::filesystem::path fullPath, FileKind kind)
    : m_id(std::move(id))
    , m_fileName(std::move(fileName))
    , m_fullPath(std::move(fullPath))
    , m_kind(kind)
{
}

void SourceFileNode::AddInclude(const IncludeDirective& directive)
{
    m_includes.push_back(directive);
}

void SourceFileNode::AddIncludedBy(const std::wstring& parentId)
{
    if (std::find(m_includedBy.begin(), m_includedBy.end(), parentId) == m_includedBy.end())
    {
        m_includedBy.push_back(parentId);
    }
}

void IncludeGraph::Clear()
{
    m_rootDirectory.clear();
    m_nodes.clear();
    m_cycles.clear();
    m_stats = ProjectStats{};
}

void IncludeGraph::AddNode(const std::shared_ptr<SourceFileNode>& node)
{
    if (node)
    {
        m_nodes[node->GetId()] = node;
    }
}

std::shared_ptr<SourceFileNode> IncludeGraph::FindNode(const std::wstring& id) const
{
    auto it = m_nodes.find(NormalizeKey(id));
    if (it != m_nodes.end())
    {
        return it->second;
    }
    return nullptr;
}

std::vector<std::shared_ptr<SourceFileNode>> IncludeGraph::GetRootNodes() const
{
    std::vector<std::shared_ptr<SourceFileNode>> roots;
    for (const auto& [id, node] : m_nodes)
    {
        if (node->GetIncludedBy().empty())
        {
            roots.push_back(node);
        }
    }
    if (roots.empty())
    {
        for (const auto& [id, node] : m_nodes)
        {
            roots.push_back(node);
        }
    }
    return roots;
}

void IncludeGraph::AddCycle(const std::vector<std::wstring>& cycle)
{
    m_cycles.push_back(cycle);
}

std::wstring IncludeGraph::NormalizeKey(const std::wstring& key)
{
    std::wstring result = key;
    std::replace(result.begin(), result.end(), L'\\', L'/');
    std::transform(result.begin(), result.end(), result.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(towlower(ch));
    });
    return result;
}

FileKind IncludeGraph::ClassifyExtension(const std::filesystem::path& path)
{
    std::wstring ext = NormalizeKey(path.extension().wstring());
    if (ext == L".h" || ext == L".hpp" || ext == L".hxx" || ext == L".hh" || ext == L".inl")
    {
        return FileKind::Header;
    }
    if (ext == L".c" || ext == L".cpp" || ext == L".cc" || ext == L".cxx" || ext == L".c++")
    {
        return FileKind::Source;
    }
    return FileKind::Other;
}
