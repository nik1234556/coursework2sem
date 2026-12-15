#include "pch.h"
#include "ConfidentialDetector.h"
#include "afxdialogex.h"
#include "CLoginDlg.h"
#include "resource.h"
#include <wincrypt.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#pragma comment(lib, "Crypt32.lib")
#pragma comment(lib, "odbc32.lib")

// The local ODBC configuration is encrypted for the Windows user.
// On another machine the administrator can configure the ConfDB_DSN DSN.
static CString ConfConnection()
{
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    auto dir = std::filesystem::path(exe).parent_path();
    for (int level = 0; level < 4; ++level, dir = dir.parent_path()) {
        std::ifstream file(dir / L"database" / L"connection.dpapi", std::ios::binary);
        if (!file) continue;
        std::vector<BYTE> bytes((std::istreambuf_iterator<char>(file)), {});
        DATA_BLOB input = { static_cast<DWORD>(bytes.size()), bytes.data() }, output{};
        if (!CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output))
            return CString();
        CString result(reinterpret_cast<const wchar_t*>(output.pbData), output.cbData / sizeof(wchar_t));
        SecureZeroMemory(output.pbData, output.cbData);
        LocalFree(output.pbData);
        return result;
    }
    return L"DSN=ConfDB_DSN;";
}

static void LoginProfile(CDatabase& db, CString& login, CString& password)
{
    struct Handle {
        SQLHSTMT stmt = SQL_NULL_HSTMT;
        ~Handle() { if (stmt) SQLFreeHandle(SQL_HANDLE_STMT, stmt); }
    } h;
    auto check = [&](SQLRETURN rc) {
        if (!SQL_SUCCEEDED(rc)) AfxThrowDBException(rc, &db, h.stmt);
    };
    check(SQLAllocHandle(SQL_HANDLE_STMT, db.m_hdbc, &h.stmt));
    SQLWCHAR sql[] = L"EXECUTE PROCEDURE CONF_LOGIN(?,?)";
    check(SQLPrepareW(h.stmt, sql, SQL_NTS));
    SQLLEN a = SQL_NTS, b = SQL_NTS;
    check(SQLBindParameter(h.stmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0,
        const_cast<wchar_t*>(login.GetString()), (login.GetLength()+1)*sizeof(wchar_t), &a));
    check(SQLBindParameter(h.stmt, 2, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 255, 0,
        const_cast<wchar_t*>(password.GetString()), (password.GetLength()+1)*sizeof(wchar_t), &b));
    check(SQLExecute(h.stmt));
}


IMPLEMENT_DYNAMIC(CLoginDlg, CDialogEx)

CLoginDlg::CLoginDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_LOGIN_DIALOG, pParent)
{
}

CLoginDlg::~CLoginDlg()
{
}

void CLoginDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CLoginDlg, CDialogEx)
    ON_BN_CLICKED(IDOK, &CLoginDlg::OnBnClickedOk)
END_MESSAGE_MAP()

void CLoginDlg::OnBnClickedOk()
{
    CString strLogin, strPass;
    GetDlgItemText(IDC_EDIT_LOGIN, strLogin);
    GetDlgItemText(IDC_EDIT_PASS, strPass);

    strLogin.Trim();

    strLogin.MakeLower();
    if (strLogin.IsEmpty() || strPass.IsEmpty() || strLogin.GetLength()>50 || strPass.GetLength()>255) {
        MessageBox(L"Проверьте логин и пароль.", L"Вход", MB_ICONWARNING);
        return;
    }
    try {
        if (m_db.IsOpen()) m_db.Close();
        CString connection = ConfConnection();
        if (connection.IsEmpty()) {
            MessageBox(L"Не удалось прочитать локальные настройки подключения.", L"Вход", MB_ICONERROR);
            return;
        }
        m_db.OpenEx(connection, CDatabase::noOdbcDialog);
        SecureZeroMemory(connection.GetBuffer(), connection.GetLength() * sizeof(wchar_t));
        connection.ReleaseBuffer(0);
        LoginProfile(m_db, strLogin, strPass);
        SetDlgItemText(IDC_EDIT_PASS, L"");
        CRecordset rs(&m_db);
        rs.Open(CRecordset::forwardOnly, L"SELECT id_user, full_name, role FROM V_CONF_PROFILE", CRecordset::readOnly);
        if (!rs.IsEOF()) {
            CString id;
            rs.GetFieldValue((short)0, id);
            rs.GetFieldValue((short)1, m_userFullName);
            rs.GetFieldValue((short)2, m_userRole);
            m_userId = _ttoi(id);
            m_userRole.Trim();
            m_userFullName.Trim();
            rs.MoveNext();
            if (!rs.IsEOF()) m_userId = 0;
        } else m_userId = 0;
        rs.Close();
        if (m_userId <= 0 || (m_userRole != L"admin" && m_userRole != L"analyst")) {
            m_db.Close();
            MessageBox(L"Неверный логин или пароль, либо профиль отключён.", L"Вход", MB_ICONERROR);
            return;
        }
        CDialogEx::OnOK();
    } catch (CDBException* e) {
        if (m_db.IsOpen()) m_db.Close();
        e->Delete();
        MessageBox(L"Не удалось войти. Проверьте подключение к РЕД БД и наличие процедур CONF_LOGIN и CONF_SAVE.", L"Вход", MB_ICONERROR);
    }
}
