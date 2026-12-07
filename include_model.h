#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <filesystem>

enum class IncludeType
{
    Local,   // #include "file.h"
    System   // #include <file>
};

enum class ResolveStatus
{
    Resolved,       // Found inside scanned project
    Missing,        // Local include not found in project
    ExternalSystem  // System/standard library include <...>
};

enum class FileKind
{
    Header,
    Source,
    Other
};

class IncludeDirective
{
public:
    IncludeDirective(std::wstring rawTarget, IncludeType type, int lineNumber);

    const std::wstring& GetRawTarget() const noexcept { return m_rawTarget; }
    IncludeType GetType() const noexcept { return m_type; }
    int GetLineNumber() const noexcept { return m_lineNumber; }
    ResolveStatus GetStatus() const noexcept { return m_status; }
    const std::wstring& GetResolvedKey() const noexcept { return m_resolvedKey; }

    void SetResolved(const std::wstring& key);
    void SetStatus(ResolveStatus status) noexcept { m_status = status; }

private:
    std::wstring m_rawTarget;
    IncludeType m_type;
    int m_lineNumber = 0;
    ResolveStatus m_status = ResolveStatus::Missing;
    std::wstring m_resolvedKey;
};

class SourceFileNode
{
public:
    SourceFileNode(std::wstring id, std::wstring fileName, std::filesystem::path fullPath, FileKind kind);

    const std::wstring& GetId() const noexcept { return m_id; }
    const std::wstring& GetFileName() const noexcept { return m_fileName; }
    const std::filesystem::path& GetFullPath() const noexcept { return m_fullPath; }
    FileKind GetKind() const noexcept { return m_kind; }

    void AddInclude(const IncludeDirective& directive);
    void AddIncludedBy(const std::wstring& parentId);

    const std::vector<IncludeDirective>& GetIncludes() const noexcept { return m_includes; }
    std::vector<IncludeDirective>& GetIncludesMutable() noexcept { return m_includes; }
    const std::vector<std::wstring>& GetIncludedBy() const noexcept { return m_includedBy; }

    bool HasCycle() const noexcept { return m_hasCycle; }
    void SetHasCycle(bool value) noexcept { m_hasCycle = value; }

private:
    std::wstring m_id;
    std::wstring m_fileName;
    std::filesystem::path m_fullPath;
    FileKind m_kind = FileKind::Other;
    std::vector<IncludeDirective> m_includes;
    std::vector<std::wstring> m_includedBy;
    bool m_hasCycle = false;
};

struct ProjectStats
{
    size_t totalFiles = 0;
    size_t headerFiles = 0;
    size_t sourceFiles = 0;
    size_t totalIncludes = 0;
    size_t localIncludes = 0;
    size_t systemIncludes = 0;
    size_t missingIncludes = 0;
    size_t maxDepth = 0;
    size_t cycleCount = 0;
};

class IncludeGraph
{
public:
    void Clear();

    void SetRootDirectory(const std::filesystem::path& root) { m_rootDirectory = root; }
    const std::filesystem::path& GetRootDirectory() const noexcept { return m_rootDirectory; }

    void AddNode(const std::shared_ptr<SourceFileNode>& node);
    std::shared_ptr<SourceFileNode> FindNode(const std::wstring& id) const;

    const std::map<std::wstring, std::shared_ptr<SourceFileNode>>& GetNodes() const noexcept { return m_nodes; }
    std::vector<std::shared_ptr<SourceFileNode>> GetRootNodes() const;

    void AddCycle(const std::vector<std::wstring>& cycle);
    const std::vector<std::vector<std::wstring>>& GetCycles() const noexcept { return m_cycles; }

    ProjectStats& GetStatsMutable() noexcept { return m_stats; }
    const ProjectStats& GetStats() const noexcept { return m_stats; }

    static std::wstring NormalizeKey(const std::wstring& key);
    static FileKind ClassifyExtension(const std::filesystem::path& path);

private:
    std::filesystem::path m_rootDirectory;
    std::map<std::wstring, std::shared_ptr<SourceFileNode>> m_nodes;
    std::vector<std::vector<std::wstring>> m_cycles;
    ProjectStats m_stats;
};
