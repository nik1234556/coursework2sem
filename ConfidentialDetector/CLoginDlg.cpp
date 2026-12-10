#include "pch.h"
#include "ConfidentialDetector.h"
#include "afxdialogex.h"
#include "CLoginDlg.h"
#include "resource.h"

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
    strPass.Trim();

    if (strLogin.IsEmpty() || strPass.IsEmpty())
    {
        MessageBox(L"Введите логин и пароль!", L"Ошибка входа", MB_OK | MB_ICONWARNING);
        return;
    }

    try
    {
        CDatabase db;
        db.OpenEx(_T("DSN=ConfDB_DSN;UID=SYSDBA;PWD=123;"), CDatabase::noOdbcDialog);

        CString safeLogin = strLogin;
        CString safePass = strPass;
        safeLogin.Replace(_T("'"), _T("''"));
        safePass.Replace(_T("'"), _T("''"));

        CString sql;
        sql.Format(_T("SELECT id_user, full_name, role FROM USERS WHERE username = '%s' AND password_hash = '%s'"),
            (LPCTSTR)safeLogin, (LPCTSTR)safePass);

        CRecordset rs(&db);
        rs.Open(CRecordset::forwardOnly, sql);

        if (!rs.IsEOF())
        {
            CString strId, strName, strRole;
            rs.GetFieldValue((short)0, strId);
            rs.GetFieldValue((short)1, strName);
            rs.GetFieldValue((short)2, strRole);

            strName.Trim();
            strRole.Trim();

            m_userId = _ttoi(strId);
            m_userFullName = strName;
            m_userRole = strRole;

            rs.Close();
            db.Close();

            CDialogEx::OnOK();
        }
        else
        {
            rs.Close();
            db.Close();
            MessageBox(L"Неверный логин или пароль!", L"Доступ запрещён", MB_OK | MB_ICONERROR);
        }
    }
    catch (CDBException* e)
    {
        MessageBox(e->m_strError, L"Ошибка подключения к БД при входе", MB_OK | MB_ICONERROR);
        e->Delete();
    }
}
