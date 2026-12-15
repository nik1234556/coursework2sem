#pragma once
#include <vector>
#include <string>
#include <regex>
#include <atlstr.h>

struct MatchResult {
    CString type;
    CString value;
    int position = 0;
    int length = 0;
    int templateId = 0;
};

class CDetector {
public:
    CDetector();
    ~CDetector();

    std::vector<MatchResult> FindConfidentialData(const CString& text);

private:
    struct Pattern {
        CString name;
        std::wregex pattern;
    };

    std::vector<Pattern> m_patterns;
    void InitializePatterns();
};