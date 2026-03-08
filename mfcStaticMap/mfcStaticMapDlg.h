// mfcStaticMapDlg.h: 헤더 파일
//

#pragma once
#include <vector>
#include <string>

// 좌표 구조체
struct Coordinate
{
	double latitude;
	double longitude;
	
	Coordinate() : latitude(0.0), longitude(0.0) {}
	Coordinate(double lat, double lon) : latitude(lat), longitude(lon) {}
};

// 이미지 뷰어 컨트롤 (스크롤 및 확대/축소 지원)
class CImageViewerCtrl : public CStatic
{
public:
	CImageViewerCtrl();
	virtual ~CImageViewerCtrl();	

	void SetImage(CImage* pImage);
	void ResetZoom();
	void EnablePan(bool bEnable) { m_bPanEnabled = bEnable; }

protected:
	DECLARE_MESSAGE_MAP()
	afx_msg void OnPaint();
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);

private:
	CImage* m_pImage;
	double m_dZoomFactor;
	CPoint m_ptOffset;
	bool m_bDragging;
	bool m_bPanEnabled;
	CPoint m_ptDragStart;
	CPoint m_ptOffsetStart;
	HCURSOR m_hCursorHand;
	HCURSOR m_hCursorGrab;
};

// CmfcStaticMapDlg 대화 상자
class CmfcStaticMapDlg : public CDialogEx
{
// 생성입니다.
public:
	CmfcStaticMapDlg(CWnd* pParent = nullptr);	// 표준 생성자입니다.

// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_MFCSTATICMAP_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 지원입니다.

// 구현입니다.
protected:
	HICON m_hIcon;

	// 생성된 메시지 맵 함수
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

private:
	// 멤버 변수
	CString m_strApiKeyID;   // Client ID
	CString m_strApiKey;     // Client Secret
	CString m_strCsvPath;
	std::vector<Coordinate> m_coordinates;
	CImageViewerCtrl m_staticMap;
	CEdit m_editApiKey;
	CEdit m_editCsvPath;
	CListBox m_listCoords;
	CStatic m_staticStatus;
	CImage m_imageMap;

	// 멤버 함수
	bool LoadCSVFile(const CString& filePath);
	bool DownloadNaverMap();
	CString BuildNaverMapURL();
	bool DownloadFile(const CString& url, const CString& outputPath);
	void DisplayMapImage(const CString& imagePath);
	void UpdateStatus(const CString& status);
	CString URLEncode(const CString& str);

public:
	afx_msg void OnBnClickedBtnLoadCsv();
	afx_msg void OnBnClickedBtnGetMap();
};
