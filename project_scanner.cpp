#include "pch.h"
#include "project_scanner.h"

namespace fs = std::filesystem;

IncludeGraph ProjectScanner::ScanDirectory(const fs::path& rootDir) const
{
    IncludeGraph graph;
    std::error_code ec;
    if (rootDir.empty() || !fs::exists(rootDir, ec) || !fs::is_directory(rootDir, ec))
    {
        return graph;
    }

    fs::path canonicalRoot = fs::weakly_canonical(rootDir, ec);
    if (ec)
    {
        canonicalRoot = rootDir;
    }
    graph.SetRootDirectory(canonicalRoot);

    IncludeParser parser;
    std::unordered_map<std::wstring, std::wstring> fileNameIndex;

    fs::recursive_directory_iterator it(
        canonicalRoot,
        fs::directory_options::skip_permission_denied,
        ec);

    for (const fs::recursive_directory_iterator end; it != end; it.increment(ec))
    {
        if (ec)
        {
            continue;
        }

        const fs::path& currentPath = it->path();
        if (it->is_directory(ec))
        {
            if (ShouldSkipDirectory(currentPath))
            {
                it.disable_recursion_pending();
            }
            continue;
        }

        if (!it->is_regular_file(ec))
        {
            continue;
        }

        FileKind kind = IncludeGraph::ClassifyExtension(currentPath);
        if (kind == FileKind::Other)
        {
            continue;
        }

        std::wstring key = MakeRelativeKey(canonicalRoot, currentPath);
        std::wstring fileName = currentPath.filename().wstring();
        auto node = std::make_shared<SourceFileNode>(key, fileName, currentPath, kind);

        auto directives = parser.ParseFile(currentPath);
        for (const auto& dir : directives)
        {
            node->AddInclude(dir);
        }

        graph.AddNode(node);

        std::wstring lowerName = IncludeGraph::NormalizeKey(fileName);
        if (fileNameIndex.find(lowerName) == fileNameIndex.end())
        {
            fileNameIndex[lowerName] = key;
        }
    }

    ResolveIncludes(graph, canonicalRoot, fileNameIndex);
    DetectCyclesAndDepth(graph);
    ComputeStats(graph);

    return graph;
}

bool ProjectScanner::ShouldSkipDirectory(const fs::path& dirPath)
{
    std::wstring name = IncludeGraph::NormalizeKey(dirPath.filename().wstring());
    return name == L".git" ||
           name == L".vs" ||
           name == L"x64" ||
           name == L"win32" ||
           name == L"debug" ||
           name == L"release" ||
           name == L"build" ||
           name == L"out" ||
           name == L"ipch" ||
           name == L"node_modules";
}

std::wstring ProjectScanner::MakeRelativeKey(const fs::path& rootDir, const fs::path& filePath)
{
    std::error_code ec;
    fs::path rel = fs::relative(filePath, rootDir, ec);
    if (ec || rel.empty())
    {
        return IncludeGraph::NormalizeKey(filePath.filename().wstring());
    }
    return IncludeGraph::NormalizeKey(rel.wstring());
}

void ProjectScanner::ResolveIncludes(
    IncludeGraph& graph,
    const fs::path& rootDir,
    const std::unordered_map<std::wstring, std::wstring>& fileNameIndex) const
{
    std::error_code ec;
    for (const auto& [nodeId, node] : graph.GetNodes())
    {
        const fs::path parentDir = node->GetFullPath().parent_path();

        for (auto& directive : node->GetIncludesMutable())
        {
            if (directive.GetType() == IncludeType::System)
            {
                directive.SetStatus(ResolveStatus::ExternalSystem);
                continue;
            }

            // 1. Try relative to including file's directory
            fs::path candidate = fs::weakly_canonical(parentDir / directive.GetRawTarget(), ec);
            if (!ec && fs::exists(candidate, ec) && fs::is_regular_file(candidate, ec))
            {
                std::wstring targetKey = MakeRelativeKey(rootDir, candidate);
                if (auto targetNode = graph.FindNode(targetKey))
                {
                    directive.SetResolved(targetNode->GetId());
                    targetNode->AddIncludedBy(nodeId);
                    continue;
                }
            }

            // 2. Try relative to project root
            candidate = fs::weakly_canonical(rootDir / directive.GetRawTarget(), ec);
            if (!ec && fs::exists(candidate, ec) && fs::is_regular_file(candidate, ec))
            {
                std::wstring targetKey = MakeRelativeKey(rootDir, candidate);
                if (auto targetNode = graph.FindNode(targetKey))
                {
                    directive.SetResolved(targetNode->GetId());
                    targetNode->AddIncludedBy(nodeId);
                    continue;
                }
            }

            // 3. Fallback: match by filename inside project
            std::wstring targetName = IncludeGraph::NormalizeKey(
                fs::path(directive.GetRawTarget()).filename().wstring());
            auto idxIt = fileNameIndex.find(targetName);
            if (idxIt != fileNameIndex.end())
            {
                if (auto targetNode = graph.FindNode(idxIt->second))
                {
                    directive.SetResolved(targetNode->GetId());
                    targetNode->AddIncludedBy(nodeId);
                    continue;
                }
            }

            directive.SetStatus(ResolveStatus::Missing);
        }
    }
}

void ProjectScanner::DetectCyclesAndDepth(IncludeGraph& graph) const
{
    enum class VisitState { Unvisited, Visiting, Visited };
    std::unordered_map<std::wstring, VisitState> state;
    std::vector<std::wstring> stack;
    std::set<std::wstring> recordedCycleSignatures;
    size_t maxDepth = 0;

    std::function<void(const std::wstring&, size_t)> dfs = [&](const std::wstring& nodeId, size_t depth) {
        if (depth > maxDepth)
        {
            maxDepth = depth;
        }

        state[nodeId] = VisitState::Visiting;
        stack.push_back(nodeId);

        auto node = graph.FindNode(nodeId);
        if (node)
        {
            for (const auto& inc : node->GetIncludes())
            {
                if (inc.GetStatus() != ResolveStatus::Resolved)
                {
                    continue;
                }

                const std::wstring& targetId = inc.GetResolvedKey();
                VisitState targetState = state[targetId];

                if (targetState == VisitState::Visiting)
                {
                    auto cycleStart = std::find(stack.begin(), stack.end(), targetId);
                    if (cycleStart != stack.end())
                    {
                        std::vector<std::wstring> cycle(cycleStart, stack.end());
                        cycle.push_back(targetId);

                        std::wstring sig;
                        for (const auto& item : cycle)
                        {
                            sig += item + L"->";
                        }

                        if (recordedCycleSignatures.insert(sig).second)
                        {
                            graph.AddCycle(cycle);
                        }

                        for (const auto& item : cycle)
                        {
                            if (auto cycleNode = graph.FindNode(item))
                            {
                                cycleNode->SetHasCycle(true);
                            }
                        }
                    }
                }
                else if (targetState == VisitState::Unvisited)
                {
                    dfs(targetId, depth + 1);
                }
            }
        }

        stack.pop_back();
        state[nodeId] = VisitState::Visited;
    };

    for (const auto& [id, node] : graph.GetNodes())
    {
        if (state[id] == VisitState::Unvisited)
        {
            dfs(id, 1);
        }
    }

    // Compute exact max include depth starting from root nodes (with cycle-safe memoization)
    std::unordered_map<std::wstring, size_t> depthMemo;
    std::unordered_set<std::wstring> activePath;

    std::function<size_t(const std::wstring&, bool&)> calcDepth =
        [&](const std::wstring& nodeId, bool& hitActiveCycle) -> size_t {
        auto memoIt = depthMemo.find(nodeId);
        if (memoIt != depthMemo.end())
        {
            return memoIt->second;
        }

        auto node = graph.FindNode(nodeId);
        if (!node)
        {
            return 0;
        }

        activePath.insert(nodeId);
        size_t maxChild = 0;
        bool subtreeHitCycle = false;

        for (const auto& inc : node->GetIncludes())
        {
            if (inc.GetStatus() != ResolveStatus::Resolved)
            {
                continue;
            }
            const std::wstring& targetId = inc.GetResolvedKey();
            if (activePath.find(targetId) != activePath.end())
            {
                subtreeHitCycle = true;
                continue;
            }

            bool childHitCycle = false;
            size_t childDepth = calcDepth(targetId, childHitCycle);
            if (childHitCycle)
            {
                subtreeHitCycle = true;
            }
            if (childDepth > maxChild)
            {
                maxChild = childDepth;
            }
        }

        activePath.erase(nodeId);

        size_t result = 1 + maxChild;
        if (!subtreeHitCycle)
        {
            depthMemo[nodeId] = result;
        }
        else
        {
            hitActiveCycle = true;
        }
        return result;
    };

    maxDepth = 0;
    for (const auto& root : graph.GetRootNodes())
    {
        bool dummyCycle = false;
        maxDepth = std::max(maxDepth, calcDepth(root->GetId(), dummyCycle));
    }
    for (const auto& [id, node] : graph.GetNodes())
    {
        if (depthMemo.find(id) == depthMemo.end())
        {
            bool dummyCycle = false;
            maxDepth = std::max(maxDepth, calcDepth(id, dummyCycle));
        }
    }

    graph.GetStatsMutable().maxDepth = maxDepth;
}

void ProjectScanner::ComputeStats(IncludeGraph& graph) const
{
    ProjectStats& stats = graph.GetStatsMutable();
    stats.totalFiles = graph.GetNodes().size();
    stats.cycleCount = graph.GetCycles().size();

    for (const auto& [id, node] : graph.GetNodes())
    {
        if (node->GetKind() == FileKind::Header)
        {
            ++stats.headerFiles;
        }
        else if (node->GetKind() == FileKind::Source)
        {
            ++stats.sourceFiles;
        }

        for (const auto& inc : node->GetIncludes())
        {
            ++stats.totalIncludes;
            if (inc.GetType() == IncludeType::System)
            {
                ++stats.systemIncludes;
            }
            else
            {
                ++stats.localIncludes;
                if (inc.GetStatus() == ResolveStatus::Missing)
                {
                    ++stats.missingIncludes;
                }
            }
        }
    }
}
