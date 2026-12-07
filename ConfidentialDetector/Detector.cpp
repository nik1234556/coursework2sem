#include "pch.h"
#include "Detector.h"
#include <algorithm>
#include <locale>

CDetector::CDetector() {
    InitializePatterns();
}

CDetector::~CDetector() {
}

void CDetector::InitializePatterns() {
    Pattern p;

    // Устанавливаем локаль для корректной работы icase с кириллицей
    std::locale rusLocale("");

    auto makeRegex = [&rusLocale](const wchar_t* expr) {
        std::wregex rx;
        rx.imbue(rusLocale);
        rx.assign(expr, std::regex_constants::icase);
        return rx;
        };

    // 1. Номера банковских карт (16 цифр, с пробелами/дефисами или без)
    p.name = L"Банковская карта";
    p.pattern = makeRegex(LR"(\b(?:\d{4}[\s\-]?){3}\d{4}\b)");
    m_patterns.push_back(p);

    // 2. Номер телефона (+7 или 8; используем просмотр назад вместо \b перед +)
    p.name = L"Номер телефона";
    p.pattern = makeRegex(LR"((?:^|[^\d\w])(?:\+7|8)[\s\-]?\(?\d{3}\)?[\s\-]?\d{3}[\s\-]?\d{2}[\s\-]?\d{2}\b)");
    m_patterns.push_back(p);

    // 3. СНИЛС (строго 3-3-3 2 с разделителями, чтобы не путать с 11-значными числами)
    p.name = L"СНИЛС";
    p.pattern = makeRegex(LR"(\b\d{3}[\s\-]\d{3}[\s\-]\d{3}[\s\-]\d{2}\b)");
    m_patterns.push_back(p);

    // 4. Паспорт РФ (серия и номер с обязательным пробелом или дефисом: 12 34 567890 или 1234 567890)
    p.name = L"Паспортные данные";
    p.pattern = makeRegex(LR"(\b\d{2}[\s\-]\d{2}[\s\-]\d{6}\b|\b\d{4}[\s\-]\d{6}\b)");
    m_patterns.push_back(p);

    // 5. ИНН (10 цифр для юрлиц или 12 цифр для физлиц)
    p.name = L"ИНН";
    p.pattern = makeRegex(LR"(\b(?:\d{10}|\d{12})\b)");
    m_patterns.push_back(p);

    // 6. Номера договоров
    p.name = L"Номер договора";
    p.pattern = makeRegex(LR"((?:ДОГОВОР|ДОГ\.?|CONTRACT)[\s\-]*(?:№|N|#)?[\s\-]*[0-9A-Za-zА-Яа-я\-/]{3,20}\b)");
    m_patterns.push_back(p);

    // 7. Email адрес
    p.name = L"Email адрес";
    p.pattern = makeRegex(LR"(\b[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}\b)");
    m_patterns.push_back(p);
}

std::vector<MatchResult> CDetector::FindConfidentialData(const CString& text) {
    std::vector<MatchResult> matches;
    std::wstring wtext = (LPCWSTR)text;

    for (const auto& pattern : m_patterns) {
        std::wsregex_iterator it(wtext.begin(), wtext.end(), pattern.pattern);
        std::wsregex_iterator end;

        while (it != end) {
            std::wsmatch match = *it;

            std::wstring matchedStr = match.str();
            int pos = static_cast<int>(match.position());
            int len = static_cast<int>(match.length());

            // Убираем возможный пробел/знак препинания в начале у номера телефона
            if (pattern.name == L"Номер телефона" && !matchedStr.empty() &&
                matchedStr[0] != L'+' && matchedStr[0] != L'8') {
                matchedStr.erase(0, 1);
                pos += 1;
                len -= 1;
            }

            // Проверяем перекрытие диапазонов с уже найденными сущностями
            bool overlaps = false;
            int newEnd = pos + len;
            for (const auto& existing : matches) {
                int exEnd = existing.position + existing.length;
                if (pos < exEnd && newEnd > existing.position) {
                    overlaps = true;
                    break;
                }
            }

            if (!overlaps) {
                MatchResult result;
                result.type = pattern.name;
                result.value = matchedStr.c_str();
                result.position = pos;
                result.length = len;
                matches.push_back(result);
            }

            ++it;
        }
    }

    // Сортируем по позиции в тексте
    std::sort(matches.begin(), matches.end(),
        [](const MatchResult& a, const MatchResult& b) {
            return a.position < b.position;
        });

    return matches;
}