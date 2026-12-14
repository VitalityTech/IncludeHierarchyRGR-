#include "pch.h"
#include "include_parser.h"

std::vector<IncludeDirective> IncludeParser::ParseFile(const std::filesystem::path& filePath) const
{
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open())
    {
        return {};
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();
    return ParseContent(buffer.str());
}

std::vector<IncludeDirective> IncludeParser::ParseContent(const std::string& content) const
{
    std::vector<IncludeDirective> directives;

    bool inBlockComment = false;
    bool inString = false;
    bool inChar = false;
    std::string currentLine;
    int lineNumber = 1;

    auto flushLine = [&]() {
        IncludeDirective directive(L"", IncludeType::Local, lineNumber);
        if (TryExtractDirective(currentLine, lineNumber, directive))
        {
            directives.push_back(std::move(directive));
        }
        currentLine.clear();
        inString = false;
        inChar = false;
        ++lineNumber;
    };

    const size_t n = content.size();
    for (size_t i = 0; i < n; ++i)
    {
        char ch = content[i];
        char next = (i + 1 < n) ? content[i + 1] : '\0';

        if (inBlockComment)
        {
            if (ch == '*' && next == '/')
            {
                inBlockComment = false;
                ++i;
            }
            else if (ch == '\n')
            {
                flushLine();
            }
            continue;
        }

        if (ch == '\r')
        {
            continue;
        }

        if (ch == '\n')
        {
            flushLine();
            continue;
        }

        if (inString || inChar)
        {
            currentLine.push_back(ch);
            if (ch == '\\' && i + 1 < n && next != '\n' && next != '\r')
            {
                currentLine.push_back(next);
                ++i;
            }
            else if (inString && ch == '"')
            {
                inString = false;
            }
            else if (inChar && ch == '\'')
            {
                inChar = false;
            }
            continue;
        }

        if (ch == '"')
        {
            inString = true;
            currentLine.push_back(ch);
            continue;
        }

        if (ch == '\'')
        {
            inChar = true;
            currentLine.push_back(ch);
            continue;
        }

        if (ch == '/' && next == '*')
        {
            inBlockComment = true;
            ++i;
            continue;
        }

        if (ch == '/' && next == '/')
        {
            // Skip until end of line
            while (i < n && content[i] != '\n')
            {
                ++i;
            }
            if (i < n && content[i] == '\n')
            {
                flushLine();
            }
            continue;
        }

        currentLine.push_back(ch);
    }

    if (!currentLine.empty())
    {
        flushLine();
    }

    return directives;
}

bool IncludeParser::TryExtractDirective(const std::string& line, int lineNumber, IncludeDirective& outDirective)
{
    size_t i = 0;
    const size_t len = line.size();

    while (i < len && (line[i] == ' ' || line[i] == '\t'))
    {
        ++i;
    }

    if (i >= len || line[i] != '#')
    {
        return false;
    }
    ++i;

    while (i < len && (line[i] == ' ' || line[i] == '\t'))
    {
        ++i;
    }

    const std::string keyword = "include";
    if (i + keyword.size() > len || line.compare(i, keyword.size(), keyword) != 0)
    {
        return false;
    }
    i += keyword.size();

    while (i < len && (line[i] == ' ' || line[i] == '\t'))
    {
        ++i;
    }

    if (i >= len)
    {
        return false;
    }

    char openDelim = line[i];
    char closeDelim = '\0';
    IncludeType type = IncludeType::Local;

    if (openDelim == '"')
    {
        closeDelim = '"';
        type = IncludeType::Local;
    }
    else if (openDelim == '<')
    {
        closeDelim = '>';
        type = IncludeType::System;
    }
    else
    {
        return false;
    }

    ++i;
    size_t start = i;
    while (i < len && line[i] != closeDelim)
    {
        ++i;
    }

    if (i >= len || i == start)
    {
        return false;
    }

    std::string target = line.substr(start, i - start);
    outDirective = IncludeDirective(Utf8ToWide(target), type, lineNumber);
    return true;
}

std::wstring IncludeParser::Utf8ToWide(const std::string& utf8)
{
    if (utf8.empty())
    {
        return {};
    }
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0);
    if (sizeNeeded <= 0)
    {
        return std::wstring(utf8.begin(), utf8.end());
    }
    std::wstring result(sizeNeeded, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), result.data(), sizeNeeded);
    return result;
}
