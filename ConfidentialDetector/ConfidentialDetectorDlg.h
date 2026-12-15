	
// ConfidentialDetectorDlg.h: файл заголовка
//

#pragma once
#include <vector>
#include "Detector.h"

// Диалоговое окно CConfidentialDetectorDlg
	class CConfidentialDetectorDlg : public CDialogEx
{
public:
	CConfidentialDetectorDlg(CWnd* pParent = nullptr);	// стандартный конструктор

	CDatabase* m_db = nullptr;
    int m_currentUserId = 0;
	CString m_currentUserRole = L"analyst";
	CString m_currentUserName = L"Пользователь";

// Создание
public:
		// стандартный конструктор

// Данные диалогового окна
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_CONFIDENTIALDETECTOR_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	


// Реализация
protected:
	HICON m_hIcon;

	// Созданные функции схемы сообщений
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnBnClickedButton1();
	afx_msg void OnBnClickedButton2();
	afx_msg void OnBnClickedButton3();
	afx_msg void OnBnClickedButtonSave();
	afx_msg void OnBnClickedButtonHistory();
	//afx_msg void OnEnChangeEdit1();
	DECLARE_MESSAGE_MAP()

public:
	CEdit m_editText;
	CListBox m_listResults;
private:
	std::vector<MatchResult> m_lastMatches;
	CString m_currentFileName;
public:
	afx_msg void OnEnChangeEdit1();
};
