#include "pch.h"
#include "hierarchy_exporter.h"

std::string IHierarchyExporter::WideToUtf8(const std::wstring& wide)
{
    if (wide.empty())
    {
        return {};
    }
    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    if (sizeNeeded <= 0)
    {
        return {};
    }
    std::string result(sizeNeeded, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), result.data(), sizeNeeded, nullptr, nullptr);
    return result;
}

bool IHierarchyExporter::WriteUtf8File(const std::filesystem::path& outputPath, const std::string& content)
{
    std::ofstream out(outputPath, std::ios::binary);
    if (!out.is_open())
    {
        return false;
    }
    // UTF-8 BOM for clean display in Windows Notepad / editors
    const unsigned char bom[] = { 0xEF, 0xBB, 0xBF };
    out.write(reinterpret_cast<const char*>(bom), sizeof(bom));
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    return out.good();
}

bool TextTreeExporter::Export(const IncludeGraph& graph, const std::filesystem::path& outputPath, bool includeSystem) const
{
    std::ostringstream out;
    const ProjectStats& st = graph.GetStats();

    out << "============================================================\n";
    out << "  #include Hierarchy Report\n";
    out << "  Project: " << WideToUtf8(graph.GetRootDirectory().wstring()) << "\n";
    out << "============================================================\n";
    out << "Files: " << st.totalFiles
        << " (Headers: " << st.headerFiles << ", Sources: " << st.sourceFiles << ")\n";
    out << "Includes: " << st.totalIncludes
        << " (Local: " << st.localIncludes << ", System: " << st.systemIncludes
        << ", Missing: " << st.missingIncludes << ")\n";
    out << "Max Depth: " << st.maxDepth << " | Cycles: " << st.cycleCount << "\n";
    out << "============================================================\n\n";

    auto roots = graph.GetRootNodes();
    for (size_t i = 0; i < roots.size(); ++i)
    {
        std::set<std::wstring> activePath;
        AppendNodeTree(graph, roots[i]->GetId(), "", i + 1 == roots.size(), includeSystem, activePath, out);
    }

    if (!graph.GetCycles().empty())
    {
        out << "\n--- Detected Cycles ---\n";
        for (const auto& cycle : graph.GetCycles())
        {
            for (size_t i = 0; i < cycle.size(); ++i)
            {
                if (i > 0) out << " -> ";
                out << WideToUtf8(cycle[i]);
            }
            out << "\n";
        }
    }

    return WriteUtf8File(outputPath, out.str());
}

void TextTreeExporter::AppendNodeTree(
    const IncludeGraph& graph,
    const std::wstring& nodeId,
    const std::string& prefix,
    bool isLast,
    bool includeSystem,
    std::set<std::wstring>& activePath,
    std::ostringstream& out)
{
    auto node = graph.FindNode(nodeId);
    if (!node)
    {
        return;
    }

    out << prefix << (isLast ? "+-- " : "|-- ") << WideToUtf8(node->GetId());
    if (node->HasCycle())
    {
        out << " [CYCLE]";
    }
    out << "\n";

    if (!activePath.insert(nodeId).second)
    {
        return;
    }

    std::vector<IncludeDirective> filtered;
    for (const auto& inc : node->GetIncludes())
    {
        if (inc.GetType() == IncludeType::System && !includeSystem)
        {
            continue;
        }
        filtered.push_back(inc);
    }

    std::string childPrefix = prefix + (isLast ? "    " : "|   ");
    for (size_t i = 0; i < filtered.size(); ++i)
    {
        const auto& inc = filtered[i];
        bool childLast = (i + 1 == filtered.size());

        if (inc.GetStatus() == ResolveStatus::Resolved)
        {
            if (activePath.find(inc.GetResolvedKey()) != activePath.end())
            {
                out << childPrefix << (childLast ? "+-- " : "|-- ")
                    << WideToUtf8(inc.GetResolvedKey()) << " [CYCLE REF]\n";
            }
            else
            {
                AppendNodeTree(graph, inc.GetResolvedKey(), childPrefix, childLast, includeSystem, activePath, out);
            }
        }
        else if (inc.GetStatus() == ResolveStatus::ExternalSystem)
        {
            out << childPrefix << (childLast ? "+-- " : "|-- ")
                << "<" << WideToUtf8(inc.GetRawTarget()) << "> [SYSTEM]\n";
        }
        else
        {
            out << childPrefix << (childLast ? "+-- " : "|-- ")
                << "\"" << WideToUtf8(inc.GetRawTarget()) << "\" [MISSING]\n";
        }
    }

    activePath.erase(nodeId);
}

bool DotExporter::Export(const IncludeGraph& graph, const std::filesystem::path& outputPath, bool includeSystem) const
{
    std::ostringstream out;
    out << "digraph IncludeHierarchy {\n";
    out << "  rankdir=LR;\n";
    out << "  node [shape=box, style=filled, fontname=\"Segoe UI\", fontsize=10];\n";

    for (const auto& [id, node] : graph.GetNodes())
    {
        std::string idUtf8 = EscapeDot(WideToUtf8(id));
        std::string fillColor = "#E3F2FD";
        if (node->HasCycle())
        {
            fillColor = "#FFCDD2";
        }
        else if (node->GetKind() == FileKind::Source)
        {
            fillColor = "#E8F5E9";
        }

        out << "  \"" << idUtf8 << "\" [fillcolor=\"" << fillColor << "\"];\n";

        for (const auto& inc : node->GetIncludes())
        {
            if (inc.GetType() == IncludeType::System && !includeSystem)
            {
                continue;
            }

            if (inc.GetStatus() == ResolveStatus::Resolved)
            {
                out << "  \"" << idUtf8 << "\" -> \"" << EscapeDot(WideToUtf8(inc.GetResolvedKey())) << "\";\n";
            }
            else if (inc.GetStatus() == ResolveStatus::ExternalSystem)
            {
                std::string sysNode = "<" + WideToUtf8(inc.GetRawTarget()) + ">";
                out << "  \"" << EscapeDot(sysNode) << "\" [shape=ellipse, fillcolor=\"#F5F5F5\"];\n";
                out << "  \"" << idUtf8 << "\" -> \"" << EscapeDot(sysNode) << "\" [style=dashed, color=\"#757575\"];\n";
            }
            else
            {
                std::string missNode = WideToUtf8(inc.GetRawTarget()) + " (missing)";
                out << "  \"" << EscapeDot(missNode) << "\" [fillcolor=\"#FFF9C4\"];\n";
                out << "  \"" << idUtf8 << "\" -> \"" << EscapeDot(missNode) << "\" [style=dotted, color=\"#E65100\"];\n";
            }
        }
    }

    out << "}\n";
    return WriteUtf8File(outputPath, out.str());
}

std::string DotExporter::EscapeDot(const std::string& text)
{
    std::string res;
    res.reserve(text.size());
    for (char ch : text)
    {
        if (ch == '"' || ch == '\\')
        {
            res.push_back('\\');
        }
        res.push_back(ch);
    }
    return res;
}

bool HtmlReportExporter::Export(const IncludeGraph& graph, const std::filesystem::path& outputPath, bool includeSystem) const
{
    const ProjectStats& st = graph.GetStats();
    std::ostringstream out;

    out << "<!DOCTYPE html>\n<html lang=\"uk\">\n<head>\n<meta charset=\"UTF-8\">\n";
    out << "<title>#include Hierarchy Report</title>\n<style>\n";
    out << "body{font-family:'Segoe UI',sans-serif;background:#0f172a;color:#e2e8f0;margin:0;padding:24px;}\n";
    out << "h1{margin:0 0 8px;font-size:24px;color:#38bdf8;}\n";
    out << ".sub{color:#94a3b8;margin-bottom:20px;font-size:14px;}\n";
    out << ".cards{display:flex;gap:12px;flex-wrap:wrap;margin-bottom:24px;}\n";
    out << ".card{background:#1e293b;border:1px solid #334155;border-radius:10px;padding:12px 18px;min-width:120px;}\n";
    out << ".card b{display:block;font-size:22px;color:#f8fafc;}\n";
    out << ".card span{font-size:12px;color:#94a3b8;}\n";
    out << ".panel{background:#1e293b;border:1px solid #334155;border-radius:10px;padding:18px;margin-bottom:20px;overflow:auto;}\n";
    out << ".badge{display:inline-block;padding:2px 8px;border-radius:12px;font-size:11px;margin-left:6px;}\n";
    out << ".cpp{background:#065f46;color:#a7f3d0;}\n";
    out << ".hdr{background:#1e40af;color:#bfdbfe;}\n";
    out << ".sys{background:#334155;color:#cbd5e1;}\n";
    out << ".miss{background:#92400e;color:#fde68a;}\n";
    out << ".cyc{background:#991b1b;color:#fecaca;}\n";
    out << "ul{list-style:none;padding-left:20px;border-left:1px dashed #475569;margin:4px 0;}\n";
    out << "li{margin:4px 0;}\n";
    out << "</style>\n</head>\n<body>\n";

    out << "<h1>#include Ієрархія файлів C++</h1>\n";
    out << "<div class=\"sub\">Проєкт: " << EscapeHtml(WideToUtf8(graph.GetRootDirectory().wstring())) << "</div>\n";

    out << "<div class=\"cards\">\n";
    out << "<div class=\"card\"><b>" << st.totalFiles << "</b><span>Усього файлів</span></div>\n";
    out << "<div class=\"card\"><b>" << st.headerFiles << "</b><span>Заголовків (.h/.hpp)</span></div>\n";
    out << "<div class=\"card\"><b>" << st.sourceFiles << "</b><span>Модулів (.cpp/.c)</span></div>\n";
    out << "<div class=\"card\"><b>" << st.localIncludes << "</b><span>Локальних #include</span></div>\n";
    out << "<div class=\"card\"><b>" << st.systemIncludes << "</b><span>Системних &lt;...&gt;</span></div>\n";
    out << "<div class=\"card\"><b>" << st.maxDepth << "</b><span>Макс. глибина</span></div>\n";
    out << "<div class=\"card\"><b>" << st.cycleCount << "</b><span>Циклів</span></div>\n";
    out << "</div>\n";

    // Build simple layered SVG graph
    std::vector<std::shared_ptr<SourceFileNode>> orderedNodes;
    std::unordered_map<std::wstring, int> nodeIndex;
    for (const auto& [id, node] : graph.GetNodes())
    {
        nodeIndex[id] = static_cast<int>(orderedNodes.size());
        orderedNodes.push_back(node);
    }

    const int cols = 3;
    const int boxW = 240;
    const int boxH = 38;
    const int gapX = 90;
    const int gapY = 26;
    const int pad = 30;
    int rows = (static_cast<int>(orderedNodes.size()) + cols - 1) / cols;
    if (rows < 1) rows = 1;
    int svgW = pad * 2 + cols * boxW + (cols - 1) * gapX;
    int svgH = pad * 2 + rows * boxH + (rows - 1) * gapY;

    out << "<div class=\"panel\">\n<h2>Граф залежностей (SVG)</h2>\n";
    out << "<svg width=\"" << svgW << "\" height=\"" << svgH << "\" xmlns=\"http://www.w3.org/2000/svg\">\n";
    out << "<defs><marker id=\"arrow\" markerWidth=\"8\" markerHeight=\"8\" refX=\"7\" refY=\"3\" orient=\"auto\">"
        << "<path d=\"M0,0 L0,6 L8,3 z\" fill=\"#64748b\"/></marker></defs>\n";

    auto getPos = [&](int idx) -> std::pair<int, int> {
        int col = idx % cols;
        int row = idx / cols;
        return { pad + col * (boxW + gapX), pad + row * (boxH + gapY) };
    };

    // Draw edges first, terminating arrows at the target box border
    for (size_t i = 0; i < orderedNodes.size(); ++i)
    {
        auto [x1, y1] = getPos(static_cast<int>(i));
        for (const auto& inc : orderedNodes[i]->GetIncludes())
        {
            if (inc.GetStatus() != ResolveStatus::Resolved)
            {
                continue;
            }
            auto it = nodeIndex.find(inc.GetResolvedKey());
            if (it == nodeIndex.end() || it->second == static_cast<int>(i))
            {
                continue;
            }
            auto [x2, y2] = getPos(it->second);
            double sx = x1 + boxW / 2.0;
            double sy = y1 + boxH / 2.0;
            double ex = x2 + boxW / 2.0;
            double ey = y2 + boxH / 2.0;

            double dx = ex - sx;
            double dy = ey - sy;
            double absDx = (dx < 0.0) ? -dx : dx;
            double absDy = (dy < 0.0) ? -dy : dy;
            double hw = boxW / 2.0 + 3.0;
            double hh = boxH / 2.0 + 3.0;
            double tx = (absDx > 0.001) ? (hw / absDx) : 1e9;
            double ty = (absDy > 0.001) ? (hh / absDy) : 1e9;
            double t = std::min(tx, ty);

            int arrowX = static_cast<int>(ex - dx * t);
            int arrowY = static_cast<int>(ey - dy * t);

            out << "<line x1=\"" << static_cast<int>(sx) << "\" y1=\"" << static_cast<int>(sy)
                << "\" x2=\"" << arrowX << "\" y2=\"" << arrowY
                << "\" stroke=\"#64748b\" stroke-width=\"1.5\" marker-end=\"url(#arrow)\" opacity=\"0.85\"/>\n";
        }
    }

    // Draw nodes
    for (size_t i = 0; i < orderedNodes.size(); ++i)
    {
        const auto& node = orderedNodes[i];
        auto [x, y] = getPos(static_cast<int>(i));
        std::string fill = (node->GetKind() == FileKind::Source) ? "#064e3b" : "#1e3a8a";
        std::string stroke = node->HasCycle() ? "#ef4444" : "#38bdf8";
        std::string fullLabel = WideToUtf8(node->GetId());
        std::string shortLabel = (fullLabel.size() > 30)
            ? ("..." + fullLabel.substr(fullLabel.size() - 27))
            : fullLabel;

        out << "<g><title>" << EscapeHtml(fullLabel) << "</title>\n";
        out << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << boxW << "\" height=\"" << boxH
            << "\" rx=\"6\" fill=\"" << fill << "\" stroke=\"" << stroke << "\" stroke-width=\"1.5\"/>\n";
        out << "<text x=\"" << (x + 12) << "\" y=\"" << (y + 23)
            << "\" fill=\"#f8fafc\" font-family=\"Segoe UI\" font-size=\"12\">"
            << EscapeHtml(shortLabel) << "</text></g>\n";
    }
    out << "</svg>\n</div>\n";

    // Recursive HTML tree
    out << "<div class=\"panel\">\n<h2>Дерево #include-ієрархії</h2>\n<ul>\n";
    std::function<void(const std::wstring&, std::set<std::wstring>&)> writeHtmlTree =
        [&](const std::wstring& nodeId, std::set<std::wstring>& active) {
            auto node = graph.FindNode(nodeId);
            if (!node) return;

            out << "<li><b>" << EscapeHtml(WideToUtf8(node->GetId())) << "</b>";
            if (node->GetKind() == FileKind::Source)
                out << "<span class=\"badge cpp\">source</span>";
            else
                out << "<span class=\"badge hdr\">header</span>";
            if (node->HasCycle())
                out << "<span class=\"badge cyc\">CYCLE</span>";

            if (!active.insert(nodeId).second)
            {
                out << "</li>\n";
                return;
            }

            std::vector<IncludeDirective> children;
            for (const auto& inc : node->GetIncludes())
            {
                if (inc.GetType() == IncludeType::System && !includeSystem) continue;
                children.push_back(inc);
            }

            if (!children.empty())
            {
                out << "\n<ul>\n";
                for (const auto& inc : children)
                {
                    if (inc.GetStatus() == ResolveStatus::Resolved)
                    {
                        if (active.find(inc.GetResolvedKey()) != active.end())
                        {
                            out << "<li>" << EscapeHtml(WideToUtf8(inc.GetResolvedKey()))
                                << "<span class=\"badge cyc\">CYCLE REF</span></li>\n";
                        }
                        else
                        {
                            writeHtmlTree(inc.GetResolvedKey(), active);
                        }
                    }
                    else if (inc.GetStatus() == ResolveStatus::ExternalSystem)
                    {
                        out << "<li>&lt;" << EscapeHtml(WideToUtf8(inc.GetRawTarget()))
                            << "&gt;<span class=\"badge sys\">system</span></li>\n";
                    }
                    else
                    {
                        out << "<li>\"" << EscapeHtml(WideToUtf8(inc.GetRawTarget()))
                            << "\"<span class=\"badge miss\">missing</span></li>\n";
                    }
                }
                out << "</ul>\n";
            }
            out << "</li>\n";
            active.erase(nodeId);
        };

    for (const auto& root : graph.GetRootNodes())
    {
        std::set<std::wstring> active;
        writeHtmlTree(root->GetId(), active);
    }
    out << "</ul>\n</div>\n</body>\n</html>\n";

    return WriteUtf8File(outputPath, out.str());
}

std::string HtmlReportExporter::EscapeHtml(const std::string& text)
{
    std::string res;
    res.reserve(text.size());
    for (char ch : text)
    {
        switch (ch)
        {
        case '&': res += "&amp;"; break;
        case '<': res += "&lt;"; break;
        case '>': res += "&gt;"; break;
        case '"': res += "&quot;"; break;
        default: res.push_back(ch); break;
        }
    }
    return res;
}
