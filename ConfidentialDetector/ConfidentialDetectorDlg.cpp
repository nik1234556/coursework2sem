// ConfidentialDetectorDlg.cpp : файл реализации
//

#include "pch.h"
#include "framework.h"
#include "ConfidentialDetector.h"
#include "ConfidentialDetectorDlg.h"
#include "afxdialogex.h"
#include <fstream>
#include <sstream>
#include <regex>
#include "Detector.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

class CAboutDlg : public CDialogEx
{
public:
    CAboutDlg();
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_ABOUTBOX };
#endif
protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()

CConfidentialDetectorDlg::CConfidentialDetectorDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_CONFIDENTIALDETECTOR_DIALOG, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CConfidentialDetectorDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT1, m_editText);
    DDX_Control(pDX, IDC_LIST1, m_listResults);
}

BEGIN_MESSAGE_MAP(CConfidentialDetectorDlg, CDialogEx)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_BN_CLICKED(IDC_BUTTON1, &CConfidentialDetectorDlg::OnBnClickedButton1)
    ON_BN_CLICKED(IDC_BUTTON2, &CConfidentialDetectorDlg::OnBnClickedButton2)
    ON_BN_CLICKED(IDC_BUTTON3, &CConfidentialDetectorDlg::OnBnClickedButton3)
    ON_BN_CLICKED(IDC_BUTTON_SAVE, &CConfidentialDetectorDlg::OnBnClickedButtonSave)
    ON_BN_CLICKED(IDC_BUTTON_HISTORY, &CConfidentialDetectorDlg::OnBnClickedButtonHistory)
END_MESSAGE_MAP()

BOOL CConfidentialDetectorDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    CMenu* pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != nullptr)
    {
        CString strAboutMenu;
        if (strAboutMenu.LoadString(IDS_ABOUTBOX) && !strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }
    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);

    // Отображение текущего пользователя и его роли в заголовке окна
    bool isAdmin = (m_currentUserRole == L"admin");
    CString winTitle;
    winTitle.Format(L"ConfidentialDetector — %s [%s]",
        (LPCTSTR)m_currentUserName,
        isAdmin ? L"АДМИНИСТРАТОР" : L"ПОЛЬЗОВАТЕЛЬ");
    SetWindowText(winTitle);

    // Фиксация входа пользователя в журнале аудита БД
    try {
        CDatabase db;
        db.OpenEx(_T("DSN=ConfDB_DSN;UID=SYSDBA;PWD=123;"), CDatabase::noOdbcDialog);
        CString sqlAudit;
        sqlAudit.Format(_T("INSERT INTO audit_log (user_id, action_type, action_date, details) VALUES (%d, 'USER_LOGIN', CURRENT_TIMESTAMP, 'Вход в систему с ролью: %s')"),
            m_currentUserId, (LPCTSTR)m_currentUserRole);
        db.ExecuteSQL(sqlAudit);
        db.Close();
    }
    catch (CDBException* e) {
        e->Delete();
    }

    return TRUE;
}

void CConfidentialDetectorDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }
    else
    {
        CDialogEx::OnSysCommand(nID, lParam);
    }
}

void CConfidentialDetectorDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}

HCURSOR CConfidentialDetectorDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}
// Кнопка «Проверить»
void CConfidentialDetectorDlg::OnBnClickedButton1()
{
    CString strText;
    m_editText.GetWindowText(strText);

    if (strText.IsEmpty())
    {
        MessageBox(L"Введите текст для анализа!", L"Предупреждение", MB_OK | MB_ICONWARNING);
        return;
    }

    m_listResults.ResetContent();

    // 1. Поиск по встроенным регулярным выражениям (CDetector)
    CDetector detector;
    m_lastMatches = detector.FindConfidentialData(strText);

    // 2. Поиск по регулярным выражениям из таблицы TEMPLATES в РЕД БД
    int dbTemplateCount = 0;
    try {
        CDatabase db;
        db.OpenEx(_T("DSN=ConfDB_DSN;UID=SYSDBA;PWD=123;"), CDatabase::noOdbcDialog);

        CRecordset rs(&db);
        rs.Open(CRecordset::forwardOnly,
            _T("SELECT id_template, name, CAST(content AS VARCHAR(500)) FROM TEMPLATES"));

        std::wstring wText(strText.GetString());

        while (!rs.IsEOF()) {
            CString strId, strName, strContent;
            rs.GetFieldValue((short)0, strId);
            rs.GetFieldValue((short)1, strName);
            rs.GetFieldValue((short)2, strContent);

            strName.Trim();
            strContent.Trim();

            if (!strContent.IsEmpty()) {
                try {
                    std::wregex dbRegex(strContent.GetString(), std::regex_constants::icase);
                    auto words_begin = std::wsregex_iterator(wText.begin(), wText.end(), dbRegex);
                    auto words_end = std::wsregex_iterator();

                    for (std::wsregex_iterator i = words_begin; i != words_end; ++i) {
                        std::wsmatch match = *i;
                        MatchResult dbMatch;
                        dbMatch.type = L"Шаблон БД: " + strName;
                        dbMatch.value = match.str().c_str();
                        dbMatch.position = static_cast<int>(match.position());
                        dbMatch.length = static_cast<int>(match.length());

                        m_lastMatches.push_back(dbMatch);
                        dbTemplateCount++;
                    }
                }
                catch (const std::regex_error&) {
                }
            }
            rs.MoveNext();
        }
        rs.Close();
        db.Close();
    }
    catch (CDBException* e) {
        e->Delete();
    }

    // 3. Отображение результатов
    if (m_lastMatches.empty())
    {
        m_listResults.AddString(L"Конфиденциальные данные не найдены.");
        MessageBox(L"Конфиденциальные данные не найдены.", L"Результат", MB_OK | MB_ICONINFORMATION);
    }
    else
    {
        int cardCount = 0, passportCount = 0, contractCount = 0;

        for (const auto& m : m_lastMatches)
        {
            if (m.type == L"Банковская карта") cardCount++;
            else if (m.type == L"Паспортные данные") passportCount++;
            else if (m.type == L"Номер договора") contractCount++;
        }

        m_listResults.AddString(L"========== ДЕТАЛЬНЫЙ АНАЛИЗ ==========");

        CString stats;
        stats.Format(L"Всего найдено: %d совпадений", (int)m_lastMatches.size());
        m_listResults.AddString(stats);

        stats.Format(L"Банковские карты: %d", cardCount);
        m_listResults.AddString(stats);
        stats.Format(L"Паспортные данные: %d", passportCount);
        m_listResults.AddString(stats);
        stats.Format(L"Номера договоров: %d", contractCount);
        m_listResults.AddString(stats);
        stats.Format(L"Совпадений с шаблонами БД: %d", dbTemplateCount);
        m_listResults.AddString(stats);

        m_listResults.AddString(L"");
        m_listResults.AddString(L"----------------------------------------");
        m_listResults.AddString(L"");

        if (cardCount > 0) {
            m_listResults.AddString(L"【 БАНКОВСКИЕ КАРТЫ 】");
            int num = 1;
            for (const auto& m : m_lastMatches) {
                if (m.type == L"Банковская карта") {
                    CString item;
                    item.Format(L"  %d. %s (позиция: %d, длина: %d)",
                        num++, (LPCTSTR)m.value, m.position, m.length);
                    m_listResults.AddString(item);
                }
            }
            m_listResults.AddString(L"");
        }

        if (passportCount > 0) {
            m_listResults.AddString(L"【 ПАСПОРТНЫЕ ДАННЫЕ 】");
            int num = 1;
            for (const auto& m : m_lastMatches) {
                if (m.type == L"Паспортные данные") {
                    CString item;
                    item.Format(L"  %d. %s (позиция: %d, длина: %d)",
                        num++, (LPCTSTR)m.value, m.position, m.length);
                    m_listResults.AddString(item);
                }
            }
            m_listResults.AddString(L"");
        }

        if (contractCount > 0) {
            m_listResults.AddString(L"【 НОМЕРА ДОГОВОРОВ 】");
            int num = 1;
            for (const auto& m : m_lastMatches) {
                if (m.type == L"Номер договора") {
                    CString item;
                    item.Format(L"  %d. %s (позиция: %d, длина: %d)",
                        num++, (LPCTSTR)m.value, m.position, m.length);
                    m_listResults.AddString(item);
                }
            }
            m_listResults.AddString(L"");
        }

        if (dbTemplateCount > 0) {
            m_listResults.AddString(L"【 ШАБЛОНЫ ИЗ БД (TEMPLATES) 】");
            int num = 1;
            for (const auto& m : m_lastMatches) {
                if (m.type.Find(L"Шаблон БД:") == 0) {
                    CString item;
                    item.Format(L"  %d. [%s] %s (позиция: %d, длина: %d)",
                        num++, (LPCTSTR)m.type, (LPCTSTR)m.value, m.position, m.length);
                    m_listResults.AddString(item);
                }
            }
            m_listResults.AddString(L"");
        }

        CString message;
        message.Format(L"Обнаружено %d конфиденциальных фрагментов!\n\n"
            L"Карты: %d, Паспорта: %d, Договоры: %d, Шаблоны БД: %d",
            (int)m_lastMatches.size(), cardCount, passportCount, contractCount, dbTemplateCount);
        MessageBox(message, L"ВНИМАНИЕ!", MB_OK | MB_ICONWARNING);
    }
}

// Кнопка «Загрузить из файла»
void CConfidentialDetectorDlg::OnBnClickedButton2()
{
    CFileDialog dlg(TRUE, L"txt", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
        L"Текстовые файлы (*.txt)|*.txt|Все файлы (*.*)|*.*||");
    if (dlg.DoModal() == IDOK) {
        CString filePath = dlg.GetPathName();
        m_currentFileName = dlg.GetFileName();

        std::ifstream file(CW2A(filePath), std::ios::binary);
        if (file.is_open()) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string content = buffer.str();
            file.close();

            CString wContent = CA2W(content.c_str(), CP_UTF8);
            wContent.Replace(L"\r\n", L"\n");
            wContent.Replace(L"\n", L"\r\n");

            m_editText.SetWindowTextW(wContent);

            int nLength = m_editText.GetWindowTextLengthW();
            m_editText.SetSel(nLength, nLength);
        }
        else {
            MessageBox(L"Не удалось открыть файл.", L"Ошибка", MB_OK | MB_ICONERROR);
        }
    }
}

// Кнопка «Очистить»
void CConfidentialDetectorDlg::OnBnClickedButton3()
{
    m_editText.SetWindowTextW(L"");
    m_listResults.ResetContent();
    m_lastMatches.clear();
    m_currentFileName.Empty();
}
// Кнопка «Сохранить результат»
void CConfidentialDetectorDlg::OnBnClickedButtonSave()
{
    if (m_lastMatches.empty()) {
        MessageBox(L"Нет данных для сохранения. Сначала выполните проверку.",
            L"Информация", MB_OK | MB_ICONINFORMATION);
        return;
    }

    CFileDialog dlg(FALSE, L"txt", L"Результаты_проверки.txt",
        OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
        L"Текстовые файлы (*.txt)|*.txt|Все файлы (*.*)|*.*||");

    if (dlg.DoModal() == IDOK) {
        CString filePath = dlg.GetPathName();

        FILE* file = nullptr;
        _wfopen_s(&file, filePath, L"w, ccs=UTF-8");

        CString strText;
        m_editText.GetWindowText(strText);

        if (file != nullptr) {
            fwprintf(file, L"=== РЕЗУЛЬТАТЫ ПРОВЕРКИ КОНФИДЕНЦИАЛЬНЫХ ДАННЫХ ===\n");

            CTime now = CTime::GetCurrentTime();
            fwprintf(file, L"Дата и время: %s\n", now.Format(L"%d.%m.%Y %H:%M:%S").GetString());
            fwprintf(file, L"Автор проверки: %s\n", (LPCTSTR)m_currentUserName);
            fwprintf(file, L"Всего найдено совпадений: %d\n", (int)m_lastMatches.size());
            fwprintf(file, L"===================================================\n\n");

            for (size_t i = 0; i < m_lastMatches.size(); ++i) {
                const auto& m = m_lastMatches[i];
                fwprintf(file, L"%d. %s\n   Значение: %s\n   Позиция: %d, длина: %d\n----------------------------------------\n",
                    (int)(i + 1), (LPCTSTR)m.type, (LPCTSTR)m.value, m.position, m.length);
            }

            fwprintf(file, L"\n=== ИСХОДНЫЙ ТЕКСТ (начало) ===\n");
            CString previewText = (strText.GetLength() > 500) ? (strText.Left(500) + L"...") : strText;
            fwprintf(file, L"%s\n", (LPCTSTR)previewText);
            fclose(file);
        }
        else {
            MessageBox(L"Не удалось создать файл!", L"Ошибка", MB_OK | MB_ICONERROR);
            return;
        }

        // Запись в РЕД Базу Данных с привязкой к текущему пользователю
        bool dbSuccess = false;
        CString dbErrorText;

        try {
            CDatabase db;
            db.OpenEx(_T("DSN=ConfDB_DSN;UID=SYSDBA;PWD=123;"), CDatabase::noOdbcDialog);

            CString safeContent = strText;
            safeContent.Replace(_T("'"), _T("''"));
            if (safeContent.GetLength() > 2000) safeContent = safeContent.Left(2000);

            CString docTitle = m_currentFileName.IsEmpty() ? _T("Ручной ввод текста") : m_currentFileName;
            docTitle.Replace(_T("'"), _T("''"));
            if (docTitle.GetLength() > 95) docTitle = docTitle.Left(95);

            CString sqlDoc;
            sqlDoc.Format(_T("INSERT INTO documents (title, content, source, author_id) VALUES ('%s', '%s', '%s', %d)"),
                (LPCTSTR)docTitle, (LPCTSTR)safeContent, m_currentFileName.IsEmpty() ? _T("manual") : _T("file"), m_currentUserId);
            db.ExecuteSQL(sqlDoc);

            int docId = 1;
            {
                CRecordset rsDoc(&db);
                rsDoc.Open(CRecordset::forwardOnly, _T("SELECT MAX(id_document) AS MAX_ID FROM documents"));
                if (!rsDoc.IsEOF()) {
                    CString strDocId;
                    rsDoc.GetFieldValue((short)0, strDocId);
                    docId = _ttoi(strDocId);
                }
                rsDoc.Close();
            }

            int checkId = 1;
            {
                CString sqlProc;
                sqlProc.Format(_T("SELECT NEW_CHECK_ID FROM SP_REGISTER_CHECK(%d, %d, 1.0, 'found')"), docId, m_currentUserId);
                CRecordset rsCheck(&db);
                rsCheck.Open(CRecordset::forwardOnly, sqlProc);
                if (!rsCheck.IsEOF()) {
                    CString strCheckId;
                    rsCheck.GetFieldValue((short)0, strCheckId);
                    checkId = _ttoi(strCheckId);
                }
                rsCheck.Close();
            }

            for (const auto& m : m_lastMatches) {
                CString safeType = m.type;
                CString safeValue = m.value;
                safeType.Replace(_T("'"), _T("''"));
                safeValue.Replace(_T("'"), _T("''"));
                if (safeType.GetLength() > 28) safeType = safeType.Left(28);
                if (safeValue.GetLength() > 95) safeValue = safeValue.Left(95);

                CString strTemplateId = _T("NULL");
                if (m.type.Find(L"Банковская карта") != -1) strTemplateId = _T("1");
                else if (m.type.Find(L"Паспорт") != -1) strTemplateId = _T("2");
                else if (m.type.Find(L"договор") != -1) strTemplateId = _T("3");

                CString sqlFrag;
                sqlFrag.Format(_T("INSERT INTO detected_fragments (check_id, fragment_type, frag_value, frag_position, frag_length, matched_template_id) VALUES (%d, '%s', '%s', %d, %d, %s)"),
                    checkId, (LPCTSTR)safeType, (LPCTSTR)safeValue, m.position, m.length, (LPCTSTR)strTemplateId);
                db.ExecuteSQL(sqlFrag);
            }

            db.Close();
            dbSuccess = true;
        }
        catch (CDBException* e) {
            dbErrorText = e->m_strError;
            e->Delete();
        }

        CString msg;
        if (dbSuccess) {
            msg.Format(L"Результаты сохранены в файл:\n%s\n\nЗаписано в РЕД БД от имени: %s (%d фрагментов).",
                (LPCTSTR)filePath, (LPCTSTR)m_currentUserName, (int)m_lastMatches.size());
            MessageBox(msg, L"Сохранение выполнено", MB_OK | MB_ICONINFORMATION);
        }
        else {
            msg.Format(L"Файл сохранён:\n%s\n\nОшибка при записи в БД:\n%s",
                (LPCTSTR)filePath, (LPCTSTR)dbErrorText);
            MessageBox(msg, L"Частичное сохранение", MB_OK | MB_ICONWARNING);
        }
    }
}

// Кнопка «История проверок» (с разграничением прав доступа)
void CConfidentialDetectorDlg::OnBnClickedButtonHistory()
{
    m_listResults.ResetContent();
    m_lastMatches.clear();

    bool isAdmin = (m_currentUserRole == L"admin");

    try {
        CDatabase db;
        db.OpenEx(_T("DSN=ConfDB_DSN;UID=SYSDBA;PWD=123;"), CDatabase::noOdbcDialog);

        m_listResults.AddString(isAdmin
            ? L"=== ЖУРНАЛ ПРОВЕРОК (АДМИНИСТРАТОР: ВСЕ ПОЛЬЗОВАТЕЛИ) ==="
            : L"=== ИСТОРИЯ ПРОВЕРОК (ПОЛЬЗОВАТЕЛЬ: ТОЛЬКО СВОИ ЗАПИСИ) ===");
        m_listResults.AddString(L"");

        {
            CRecordset rsStats(&db);
            if (isAdmin) {
                rsStats.Open(CRecordset::forwardOnly, _T("SELECT COUNT(*), COALESCE(SUM(fragments_count), 0) FROM checks"));
            }
            else {
                CString sqlUserStats;
                sqlUserStats.Format(_T("SELECT TOTAL_CHECKS, TOTAL_FRAGMENTS FROM SP_GET_USER_STATS(%d)"), m_currentUserId);
                rsStats.Open(CRecordset::forwardOnly, sqlUserStats);
            }

            if (!rsStats.IsEOF()) {
                CString strTotalChecks, strTotalFrags;
                rsStats.GetFieldValue((short)0, strTotalChecks);
                rsStats.GetFieldValue((short)1, strTotalFrags);

                CString line;
                line.Format(L"  Всего проверок: %s  |  Всего найдено фрагментов: %s", (LPCTSTR)strTotalChecks, (LPCTSTR)strTotalFrags);
                m_listResults.AddString(line);
            }
            rsStats.Close();
        }

        if (isAdmin) {
            m_listResults.AddString(L"");
            m_listResults.AddString(L"Зарегистрированные пользователи системы:");
            CRecordset rsUsers(&db);
            rsUsers.Open(CRecordset::forwardOnly, _T("SELECT id_user, username, full_name, role FROM users ORDER BY id_user"));
            while (!rsUsers.IsEOF()) {
                CString uId, uLogin, uName, uRole;
                rsUsers.GetFieldValue((short)0, uId);
                rsUsers.GetFieldValue((short)1, uLogin);
                rsUsers.GetFieldValue((short)2, uName);
                rsUsers.GetFieldValue((short)3, uRole);
                uLogin.Trim(); uName.Trim(); uRole.Trim();

                CString uLine;
                uLine.Format(L"  • [ID=%s] %s (логин: %s, роль: %s)", (LPCTSTR)uId, (LPCTSTR)uName, (LPCTSTR)uLogin, (LPCTSTR)uRole);
                m_listResults.AddString(uLine);
                rsUsers.MoveNext();
            }
            rsUsers.Close();
        }

        m_listResults.AddString(L"");
        m_listResults.AddString(L"----------------------------------------------------------------");
        m_listResults.AddString(L"");

        CString sqlHist;
        if (isAdmin) {
            sqlHist = _T("SELECT FIRST 30 c.id_check, c.check_date, c.fragments_count, c.verdict, d.title, u.full_name ")
                _T("FROM checks c LEFT JOIN documents d ON c.document_id = d.id_document ")
                _T("LEFT JOIN users u ON c.user_id = u.id_user ORDER BY c.id_check DESC");
        }
        else {
            sqlHist.Format(_T("SELECT FIRST 30 c.id_check, c.check_date, c.fragments_count, c.verdict, d.title, u.full_name ")
                _T("FROM checks c LEFT JOIN documents d ON c.document_id = d.id_document ")
                _T("LEFT JOIN users u ON c.user_id = u.id_user WHERE c.user_id = %d ORDER BY c.id_check DESC"), m_currentUserId);
        }

        CRecordset rsHist(&db);
        rsHist.Open(CRecordset::forwardOnly, sqlHist);

        int rowNum = 1;
        while (!rsHist.IsEOF()) {
            CString strId, strDate, strCount, strVerdict, strTitle, strAuthor;
            rsHist.GetFieldValue((short)0, strId);
            rsHist.GetFieldValue((short)1, strDate);
            rsHist.GetFieldValue((short)2, strCount);
            rsHist.GetFieldValue((short)3, strVerdict);
            rsHist.GetFieldValue((short)4, strTitle);
            rsHist.GetFieldValue((short)5, strAuthor);

            strVerdict.Trim(); strTitle.Trim(); strAuthor.Trim();
            if (strDate.GetLength() >= 16) strDate = strDate.Left(16);

            CString line1, line2;
            line1.Format(L"%d. Проверка #%s (%s) — Файл: %s", rowNum++, (LPCTSTR)strId, (LPCTSTR)strDate, (LPCTSTR)strTitle);
            line2.Format(L"    Автор: %s  |  Фрагментов: %s  |  Статус: %s", (LPCTSTR)strAuthor, (LPCTSTR)strCount, (LPCTSTR)strVerdict);

            m_listResults.AddString(line1);
            m_listResults.AddString(line2);
            m_listResults.AddString(L"");
            rsHist.MoveNext();
        }
        rsHist.Close();

        if (rowNum == 1) {
            m_listResults.AddString(L"Для текущего пользователя сохранённых проверок пока нет.");
        }
        db.Close();
    }
    catch (CDBException* e) {
        MessageBox(e->m_strError, L"Ошибка при загрузке истории из БД", MB_OK | MB_ICONERROR);
        e->Delete();
    }
}
