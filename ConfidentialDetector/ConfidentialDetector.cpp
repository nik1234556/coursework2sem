// ConfidentialDetector.cpp: определяет поведение классов для приложения.
//

#include "pch.h"
#include "framework.h"
#include "ConfidentialDetector.h"
#include "ConfidentialDetectorDlg.h"
#include "CLoginDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CConfidentialDetectorApp, CWinApp)
	ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
END_MESSAGE_MAP()

CConfidentialDetectorApp::CConfidentialDetectorApp()
{
	m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_RESTART;
}

CConfidentialDetectorApp theApp;

BOOL CConfidentialDetectorApp::InitInstance()
{
	INITCOMMONCONTROLSEX InitCtrls;
	InitCtrls.dwSize = sizeof(InitCtrls);
	InitCtrls.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&InitCtrls);

	CWinApp::InitInstance();
	AfxEnableControlContainer();

	CShellManager* pShellManager = new CShellManager;
	CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerWindows));

	SetRegistryKey(_T("Локальные приложения, созданные с помощью мастера приложений"));

	CLoginDlg loginDlg;
	if (loginDlg.DoModal() != IDOK)
	{
		if (pShellManager != nullptr)
			delete pShellManager;
		return FALSE;
	}

	CConfidentialDetectorDlg dlg;
	dlg.m_db = &loginDlg.m_db;
	dlg.m_currentUserId = loginDlg.m_userId;
	dlg.m_currentUserRole = loginDlg.m_userRole;
	dlg.m_currentUserName = loginDlg.m_userFullName;

	m_pMainWnd = &dlg;
	INT_PTR nResponse = dlg.DoModal();

	if (pShellManager != nullptr)
	{
		delete pShellManager;
	}

#if !defined(_AFXDLL) && !defined(_AFX_NO_MFC_CONTROLS_IN_DIALOGS)
	ControlBarCleanUp();
#endif

	return FALSE;
}
	