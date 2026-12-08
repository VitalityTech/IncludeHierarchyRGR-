#pragma once

#include "include_model.h"
#include "include_parser.h"
#include <filesystem>
#include <unordered_map>

class ProjectScanner
{
public:
    IncludeGraph ScanDirectory(const std::filesystem::path& rootDir) const;

private:
    static bool ShouldSkipDirectory(const std::filesystem::path& dirPath);
    static std::wstring MakeRelativeKey(const std::filesystem::path& rootDir, const std::filesystem::path& filePath);

    void ResolveIncludes(
        IncludeGraph& graph,
        const std::filesystem::path& rootDir,
        const std::unordered_map<std::wstring, std::wstring>& fileNameIndex) const;

    void DetectCyclesAndDepth(IncludeGraph& graph) const;
    void ComputeStats(IncludeGraph& graph) const;
};
