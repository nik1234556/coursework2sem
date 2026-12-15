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
    ON_EN_CHANGE(IDC_EDIT1, &CConfidentialDetectorDlg::OnEnChangeEdit1)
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

    m_lastMatches.clear();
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
        CDatabase& db = *m_db;

        CRecordset rs(&db);
        rs.Open(CRecordset::forwardOnly,
            _T("SELECT id_template, name, CAST(content AS VARCHAR(500)) FROM V_CONF_TEMPLATES"));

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
                        if (!match.length()) continue;
                        dbMatch.templateId = _ttoi(strId);
                        dbMatch.type = L"Шаблон БД: " + strName;
                        dbMatch.value = match.str().c_str();
                        dbMatch.position = static_cast<int>(match.position());
                        dbMatch.length = static_cast<int>(match.length());

                        m_lastMatches.push_back(dbMatch);
                        dbTemplateCount++;
                    }
                }
                catch (const std::regex_error&) {
                    m_listResults.AddString(L"Пропущен некорректный шаблон БД: " + strName);
                }
            }
            rs.MoveNext();
        }
        rs.Close();

    }
    catch (CDBException* e) {
        e->Delete();
        m_listResults.AddString(L"Не удалось загрузить шаблоны БД. Проверка неполная.");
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

        for (const auto& m : m_lastMatches) {
            if (m.templateId || m.type == L"Банковская карта" || m.type == L"Паспортные данные" || m.type == L"Номер договора") continue;
            CString line;
            line.Format(L"%s: %s (позиция: %d, длина: %d)", m.type.GetString(), m.value.GetString(), m.position, m.length);
            m_listResults.AddString(line);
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


        std::ifstream file(filePath.GetString(), std::ios::binary);
        if (file.is_open()) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string content = buffer.str();
            file.close();

            if (content.compare(0, 3, "\xEF\xBB\xBF") == 0) content.erase(0, 3);
            CString wContent = CA2W(content.c_str(), CP_UTF8);
            wContent.Replace(L"\r\n", L"\n");
            wContent.Replace(L"\n", L"\r\n");

            OnEnChangeEdit1();
            m_editText.SetWindowTextW(wContent);
            m_currentFileName = dlg.GetFileName();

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

// Bind the entire document as text. The database derives the author and
// returns the check created by this transaction.
static int SaveDocument(CDatabase& db, const CString& title, const CString& text, bool manual)
{
    struct Statement {
        SQLHSTMT handle = SQL_NULL_HSTMT;
        ~Statement() { if (handle) SQLFreeHandle(SQL_HANDLE_STMT, handle); }
    } stmt;
    auto check = [&](SQLRETURN rc) {
        if (!SQL_SUCCEEDED(rc)) AfxThrowDBException(rc, &db, stmt.handle);
    };
    check(SQLAllocHandle(SQL_HANDLE_STMT, db.m_hdbc, &stmt.handle));
    SQLWCHAR sql[] = L"SELECT new_check_id FROM CONF_SAVE(?, ?, ?)";
    check(SQLPrepareW(stmt.handle, sql, SQL_NTS));
    CString source = manual ? L"manual" : L"file";
    SQLLEN sizes[3] = {};
    auto bind = [&](int index, const CString& value, SQLSMALLINT type, SQLULEN width) {
        SQLLEN& size = sizes[index-1];
        size = SQLLEN(value.GetLength()) * sizeof(wchar_t);
        check(SQLBindParameter(stmt.handle, index, SQL_PARAM_INPUT, SQL_C_WCHAR, type,
            width, 0, const_cast<wchar_t*>(value.GetString()), size + sizeof(wchar_t), &size));
    };
    bind(1, title, SQL_WVARCHAR, 200);
    bind(2, text, SQL_WLONGVARCHAR, text.GetLength());
    bind(3, source, SQL_WVARCHAR, 20);
    check(SQLExecute(stmt.handle));
    check(SQLFetch(stmt.handle));
    SQLINTEGER id = 0;
    SQLLEN size = 0;
    check(SQLGetData(stmt.handle, 1, SQL_C_SLONG, &id, sizeof(id), &size));
    if (size == SQL_NULL_DATA || id <= 0) AfxThrowDBException(SQL_ERROR, &db, stmt.handle);
    return id;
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
            const bool writeFailed = ferror(file) != 0;
            if (fclose(file) != 0 || writeFailed) {
                MessageBox(L"Не удалось полностью записать отчёт.", L"Ошибка", MB_ICONERROR);
                return;
            }
        }
        else {
            MessageBox(L"Не удалось создать файл!", L"Ошибка", MB_OK | MB_ICONERROR);
            return;
        }

        // Запись в РЕД Базу Данных с привязкой к текущему пользователю
        bool dbSuccess = false;
        CString dbErrorText;

        try {
            CDatabase& db = *m_db;

            if (!db.BeginTrans()) AfxThrowDBException(SQL_ERROR, &db, SQL_NULL_HSTMT);
            CString title = m_currentFileName.IsEmpty() ? CString(L"Ручной ввод текста") : m_currentFileName.Left(200);
            const int checkId = SaveDocument(db, title, strText, m_currentFileName.IsEmpty());
            for (const auto& m : m_lastMatches) {
                CString safeType = m.type.Left(30), safeValue = m.value.Left(100);
                safeType.Replace(L"'", L"''");
                safeValue.Replace(L"'", L"''");
                CString templateId(L"NULL");
                if (m.templateId > 0) templateId.Format(L"%d", m.templateId);
                CString sqlFrag;
                sqlFrag.Format(L"EXECUTE PROCEDURE CONF_FRAGMENT(%d,'%s','%s',%d,%d,%s)",
                    checkId, safeType.GetString(), safeValue.GetString(), m.position, m.length, templateId.GetString());
                db.ExecuteSQL(sqlFrag);
            }
            if (!db.CommitTrans()) AfxThrowDBException(SQL_ERROR, &db, SQL_NULL_HSTMT);
            dbSuccess = true;
        }
        catch (CDBException* e) {
            try { m_db->Rollback(); } catch (CDBException* rollbackError) { rollbackError->Delete(); }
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
        CDatabase& db = *m_db;

        m_listResults.AddString(isAdmin
            ? L"=== ЖУРНАЛ ПРОВЕРОК (АДМИНИСТРАТОР: ВСЕ ПОЛЬЗОВАТЕЛИ) ==="
            : L"=== ИСТОРИЯ ПРОВЕРОК (ПОЛЬЗОВАТЕЛЬ: ТОЛЬКО СВОИ ЗАПИСИ) ===");
        m_listResults.AddString(L"");

        {
            CRecordset rsStats(&db);
            rsStats.Open(CRecordset::forwardOnly, L"SELECT COUNT(*), COALESCE(SUM(fragments_count), 0) FROM V_CONF_HISTORY");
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
            rsUsers.Open(CRecordset::forwardOnly, _T("SELECT id_user, username, full_name, role FROM V_CONF_ACCOUNTS ORDER BY id_user"));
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

        CString sqlHist = L"SELECT FIRST 30 id_check, check_date, fragments_count, verdict, title, full_name "
                          L"FROM V_CONF_HISTORY ORDER BY id_check DESC";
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

    }
    catch (CDBException* e) {
        MessageBox(e->m_strError, L"Ошибка при загрузке истории из БД", MB_OK | MB_ICONERROR);
        e->Delete();
    }
}

void CConfidentialDetectorDlg::OnEnChangeEdit1()
{
    m_lastMatches.clear();
    if (m_listResults.GetSafeHwnd()) m_listResults.ResetContent();
    m_currentFileName.Empty();
}
