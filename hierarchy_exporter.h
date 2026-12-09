#pragma once

#include "include_model.h"
#include <filesystem>
#include <string>

class IHierarchyExporter
{
public:
    virtual ~IHierarchyExporter() = default;
    virtual bool Export(const IncludeGraph& graph, const std::filesystem::path& outputPath, bool includeSystem) const = 0;

protected:
    static std::string WideToUtf8(const std::wstring& wide);
    static bool WriteUtf8File(const std::filesystem::path& outputPath, const std::string& content);
};

class TextTreeExporter : public IHierarchyExporter
{
public:
    bool Export(const IncludeGraph& graph, const std::filesystem::path& outputPath, bool includeSystem) const override;

private:
    static void AppendNodeTree(
        const IncludeGraph& graph,
        const std::wstring& nodeId,
        const std::string& prefix,
        bool isLast,
        bool includeSystem,
        std::set<std::wstring>& activePath,
        std::ostringstream& out);
};

class DotExporter : public IHierarchyExporter
{
public:
    bool Export(const IncludeGraph& graph, const std::filesystem::path& outputPath, bool includeSystem) const override;

private:
    static std::string EscapeDot(const std::string& text);
};

class HtmlReportExporter : public IHierarchyExporter
{
public:
    bool Export(const IncludeGraph& graph, const std::filesystem::path& outputPath, bool includeSystem) const override;

private:
    static std::string EscapeHtml(const std::string& text);
};
