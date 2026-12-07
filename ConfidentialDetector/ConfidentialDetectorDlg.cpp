// ConfidentialDetectorDlg.cpp : файл реализации
//

#include "pch.h"
#include "framework.h"
#include "ConfidentialDetector.h"
#include "ConfidentialDetectorDlg.h"
#include "afxdialogex.h"
#include <fstream>
#include <sstream>
#include "Detector.h"        


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// Диалоговое окно CAboutDlg используется для описания сведений о приложении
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

// Диалоговое окно CConfidentialDetectorDlg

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
END_MESSAGE_MAP()

BOOL CConfidentialDetectorDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    CMenu* pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != nullptr)
    {
        CString strAboutMenu;
        strAboutMenu.LoadString(IDS_ABOUTBOX);
        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }
    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);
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

void CConfidentialDetectorDlg::OnBnClickedButton1()
{
    // Получаем текст из поля ввода
    CString strText;
    m_editText.GetWindowText(strText);

    // Проверяем, что текст не пустой
    if (strText.IsEmpty())
    {
        MessageBox(L"Введите текст для анализа!", L"Предупреждение", MB_OK | MB_ICONWARNING);
        return;
    }

    // Очищаем список результатов
    m_listResults.ResetContent();

    // Создаем детектор и ищем данные
    CDetector detector;

    // ГЛАВНОЕ ИСПРАВЛЕНИЕ: сохраняем в m_lastMatches, а не в matches
    m_lastMatches = detector.FindConfidentialData(strText);

    if (m_lastMatches.empty())
    {
        m_listResults.AddString(L"Конфиденциальные данные не найдены.");
        MessageBox(L"Конфиденциальные данные не найдены.", L"Результат", MB_OK | MB_ICONINFORMATION);
    }
    else
    {
        // Подсчет по типам
        int cardCount = 0, passportCount = 0, contractCount = 0;

        for (const auto& m : m_lastMatches)
        {
            if (m.type == L"Банковская карта") cardCount++;
            else if (m.type == L"Паспортные данные") passportCount++;
            else if (m.type == L"Номер договора") contractCount++;
        }

        // Заголовок
        CString header;
        header.Format(L"========== ДЕТАЛЬНЫЙ АНАЛИЗ ==========");
        m_listResults.AddString(header);

        CString stats;
        stats.Format(L"Всего найдено: %d совпадений", m_lastMatches.size());
        m_listResults.AddString(stats);

        stats.Format(L"Банковские карты: %d", cardCount);
        m_listResults.AddString(stats);
        stats.Format(L"Паспортные данные: %d", passportCount);
        m_listResults.AddString(stats);
        stats.Format(L"Номера договоров: %d", contractCount);
        m_listResults.AddString(stats);

        m_listResults.AddString(L"");
        m_listResults.AddString(L"----------------------------------------");
        m_listResults.AddString(L"");
        m_listResults.AddString(L"Найденные данные:");
        m_listResults.AddString(L"");

        // Выводим банковские карты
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

        // Выводим паспортные данные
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

        // Выводим номера договоров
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

        // Показываем предупреждение
        CString message;
        message.Format(L"Обнаружено %d конфиденциальных данных!\n\n"
            L"Карты: %d, Паспорта: %d, Договоры: %d",
            m_lastMatches.size(), cardCount, passportCount, contractCount);
        MessageBox(message, L"ВНИМАНИЕ!", MB_OK | MB_ICONWARNING);
    }
}

void CConfidentialDetectorDlg::OnBnClickedButton2()
{
    CFileDialog dlg(TRUE, L"txt", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
        L"Текстовые файлы (*.txt)|*.txt|Все файлы (*.*)|*.*||");
    if (dlg.DoModal() == IDOK) {
        CString filePath = dlg.GetPathName();
        std::ifstream file(CW2A(filePath), std::ios::binary);
        if (file.is_open()) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string content = buffer.str();
            m_editText.SetWindowTextW(CA2W(content.c_str(), CP_UTF8));
            file.close();

            // Прокрутка в конец текста
            int nLength = m_editText.GetWindowTextLengthW();
            m_editText.SetSel(nLength, nLength);
        }
        else {
            MessageBox(L"Не удалось открыть файл.", L"Ошибка", MB_OK | MB_ICONERROR);
        }
    }
}

void CConfidentialDetectorDlg::OnBnClickedButton3()
{
    m_editText.SetWindowTextW(L"");
    m_listResults.ResetContent();
    m_lastMatches.clear();
}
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

        // 1. Сохранение в текстовый файл
        FILE* file = nullptr;
        _wfopen_s(&file, filePath, L"w, ccs=UTF-8");

        CString strText;
        m_editText.GetWindowText(strText);

        if (file != nullptr) {

            fwprintf(file, L"=== РЕЗУЛЬТАТЫ ПРОВЕРКИ КОНФИДЕНЦИАЛЬНЫХ ДАННЫХ ===\n");

            CTime now = CTime::GetCurrentTime();
            fwprintf(file, L"Дата и время: %s\n", now.Format(L"%d.%m.%Y %H:%M:%S").GetString());

            fwprintf(file, L"Всего найдено совпадений: %d\n", (int)m_lastMatches.size());
            fwprintf(file, L"===================================================\n\n");

            for (size_t i = 0; i < m_lastMatches.size(); ++i) {
                const auto& m = m_lastMatches[i];

                fwprintf(file, L"%d. %s\n", (int)(i + 1), (LPCTSTR)m.type);
                fwprintf(file, L"   Значение: %s\n", (LPCTSTR)m.value);
                fwprintf(file, L"   Позиция: %d, длина: %d\n", m.position, m.length);
                fwprintf(file, L"----------------------------------------\n");
            }

            fwprintf(file, L"\n===================================================\n");
            fwprintf(file, L"ИСХОДНЫЙ ТЕКСТ (начало):\n");
            fwprintf(file, L"===================================================\n");

            CString previewText = strText;
            if (previewText.GetLength() > 500) {
                previewText = previewText.Left(500) + L"...";
            }
            fwprintf(file, L"%s\n", (LPCTSTR)previewText);

            fclose(file);
        }
        else {
            MessageBox(L"Не удалось создать файл!", L"Ошибка", MB_OK | MB_ICONERROR);
            return;
        }

        // 2. Запись во все 6 таблиц РЕД Базы Данных с вызовом хранимой процедуры
        bool dbSuccess = false;
        CString dbErrorText;

        try {
            CDatabase db;
            db.OpenEx(_T("DSN=ConfDB_DSN;UID=SYSDBA;PWD=123;"), CDatabase::noOdbcDialog);

            // А. Сохраняем проверяемый текст в таблицу documents
            CString safeContent = strText;
            safeContent.Replace(_T("'"), _T("''"));
            if (safeContent.GetLength() > 2000) safeContent = safeContent.Left(2000);

            CString sqlDoc;
            sqlDoc.Format(_T("INSERT INTO documents (title, content, source, author_id) VALUES ('Проверка текста', '%s', 'manual', 1)"),
                (LPCTSTR)safeContent);
            db.ExecuteSQL(sqlDoc);

            // Получаем ID только что добавленного документа
            int docId = 1;
            {
                CRecordset rsDoc(&db);
                rsDoc.Open(CRecordset::forwardOnly, _T("SELECT MAX(id_document) AS MAX_ID FROM documents"));
                if (!rsDoc.IsEOF()) {
                    CString strDocId;
                    rsDoc.GetFieldValue(_T("MAX_ID"), strDocId);
                    docId = _ttoi(strDocId);
                }
                rsDoc.Close();
            }

            // Б. Вызываем хранимую процедуру SP_REGISTER_CHECK (создаёт запись в checks и запускает триггер TRG_CHECKS_AUDIT)
            int checkId = 1;
            {
                CString sqlProc;
                sqlProc.Format(_T("SELECT NEW_CHECK_ID FROM SP_REGISTER_CHECK(%d, 1, 1.0, 'found')"), docId);
                CRecordset rsCheck(&db);
                rsCheck.Open(CRecordset::forwardOnly, sqlProc);
                if (!rsCheck.IsEOF()) {
                    CString strCheckId;
                    rsCheck.GetFieldValue(_T("NEW_CHECK_ID"), strCheckId);
                    checkId = _ttoi(strCheckId);
                }
                rsCheck.Close();
            }

            // В. Сохраняем каждый найденный фрагмент в detected_fragments с привязкой к шаблону (templates)
            for (const auto& m : m_lastMatches) {
                CString safeType = m.type;
                CString safeValue = m.value;
                safeType.Replace(_T("'"), _T("''"));
                safeValue.Replace(_T("'"), _T("''"));
                if (safeType.GetLength() > 28) safeType = safeType.Left(28);
                if (safeValue.GetLength() > 95) safeValue = safeValue.Left(95);

                // Определяем ID эталонного шаблона из таблицы templates
                CString strTemplateId = _T("NULL");
                if (m.type == L"Банковская карта") strTemplateId = _T("1");
                else if (m.type == L"Паспортные данные") strTemplateId = _T("2");
                else if (m.type == L"Номер договора") strTemplateId = _T("3");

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

        // 3. Итоговое уведомление
        CString msg;
        if (dbSuccess) {
            msg.Format(L"Результаты сохранены в файл:\n%s\n\nА также записаны в РЕД Базу Данных (%d фрагментов, журнал аудита обновлён триггером)!",
                (LPCTSTR)filePath, (int)m_lastMatches.size());
            MessageBox(msg, L"Сохранение выполнено", MB_OK | MB_ICONINFORMATION);
        }
        else {
            msg.Format(L"Файл сохранён:\n%s\n\nНо при записи в БД возникла ошибка:\n%s",
                (LPCTSTR)filePath, (LPCTSTR)dbErrorText);
            MessageBox(msg, L"Частичное сохранение", MB_OK | MB_ICONWARNING);
        }
    }
}



