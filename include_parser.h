#pragma once

#include "include_model.h"
#include <filesystem>
#include <string>
#include <vector>

class IncludeParser
{
public:
    std::vector<IncludeDirective> ParseFile(const std::filesystem::path& filePath) const;
    std::vector<IncludeDirective> ParseContent(const std::string& content) const;

private:
    static std::wstring Utf8ToWide(const std::string& utf8);
    static bool TryExtractDirective(const std::string& line, int lineNumber, IncludeDirective& outDirective);
};
