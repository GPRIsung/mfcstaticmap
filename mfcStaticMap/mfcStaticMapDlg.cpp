// mfcStaticMapDlg.cpp: 구현 파일
//

#include "pch.h"
#include "framework.h"
#include "mfcStaticMap.h"
#include "mfcStaticMapDlg.h"
#include "afxdialogex.h"
#include <fstream>
#include <sstream>
#include <wininet.h>

#pragma comment(lib, "wininet.lib")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CImageViewerCtrl 구현
CImageViewerCtrl::CImageViewerCtrl()
	: m_pImage(nullptr)
	, m_dZoomFactor(1.0)
	, m_ptOffset(0, 0)
	, m_bDragging(false)
	, m_bPanEnabled(true)
	, m_hCursorHand(nullptr)
	, m_hCursorGrab(nullptr)
{
	// 커서 로드
	m_hCursorHand = LoadCursor(NULL, IDC_HAND);
	m_hCursorGrab = LoadCursor(NULL, IDC_SIZEALL);
}

CImageViewerCtrl::~CImageViewerCtrl()
{
}

BEGIN_MESSAGE_MAP(CImageViewerCtrl, CStatic)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SETCURSOR()
END_MESSAGE_MAP()

void CImageViewerCtrl::SetImage(CImage* pImage)
{
	m_pImage = pImage;
	ResetZoom();
	Invalidate();
}

void CImageViewerCtrl::ResetZoom()
{
	m_dZoomFactor = 1.0;
	m_ptOffset = CPoint(0, 0);
}

BOOL CImageViewerCtrl::OnEraseBkgnd(CDC* pDC)
{
	// 배경 지우기를 OnPaint에서 처리하여 깜빡임 방지
	return TRUE;
}

BOOL CImageViewerCtrl::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (m_pImage && !m_pImage->IsNull() && m_bPanEnabled)
	{
		if (m_bDragging)
		{
			::SetCursor(m_hCursorGrab);
		}
		else
		{
			::SetCursor(m_hCursorHand);
		}
		return TRUE;
	}
	
	return CStatic::OnSetCursor(pWnd, nHitTest, message);
}

void CImageViewerCtrl::OnPaint()
{
	CPaintDC dc(this);
	
	CRect rect;
	GetClientRect(&rect);
	
	// 메모리 DC 생성 (깜빡임 방지)
	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap memBitmap;
	memBitmap.CreateCompatibleBitmap(&dc, rect.Width(), rect.Height());
	CBitmap* pOldBitmap = memDC.SelectObject(&memBitmap);
	
	// 배경 채우기
	memDC.FillSolidRect(&rect, RGB(240, 240, 240));
	
	if (m_pImage && !m_pImage->IsNull())
	{
		int imageWidth = m_pImage->GetWidth();
		int imageHeight = m_pImage->GetHeight();

		// 이미지 그리기 (고품질 보간법 사용)
		int oldMode = memDC.SetStretchBltMode(HALFTONE);
		m_pImage->StretchBlt(memDC.m_hDC, 0, 0, imageWidth, imageHeight,
			0, 0, imageWidth, imageHeight, SRCCOPY);
		memDC.SetStretchBltMode(oldMode);
	}
	else
	{
		CString text = _T("이미지가 로드되지 않았습니다");
		memDC.SetBkMode(TRANSPARENT);
		memDC.SetTextColor(RGB(128, 128, 128));
		CSize textSize = memDC.GetTextExtent(text);
		memDC.TextOut((rect.Width() - textSize.cx) / 2, 
			(rect.Height() - textSize.cy) / 2, text);
	}
	
	// 메모리 DC를 화면에 복사
	dc.BitBlt(0, 0, rect.Width(), rect.Height(), &memDC, 0, 0, SRCCOPY);
	
	memDC.SelectObject(pOldBitmap);
}

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 지원입니다.

// 구현입니다.
protected:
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

// CmfcStaticMapDlg 대화 상자

CmfcStaticMapDlg::CmfcStaticMapDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_MFCSTATICMAP_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CmfcStaticMapDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_STATIC_MAP, m_staticMap);
	//DDX_Control(pDX, IDC_EDIT_API_KEY, m_editApiKey);
	//DDX_Control(pDX, IDC_EDIT_CSV_PATH, m_editCsvPath);
	//DDX_Control(pDX, IDC_LIST_COORDS, m_listCoords);
	DDX_Control(pDX, IDC_STATIC_STATUS, m_staticStatus);
	//DDX_Text(pDX, IDC_EDIT_API_KEY, m_strApiKey);
	//DDX_Text(pDX, IDC_EDIT_CSV_PATH, m_strCsvPath);
}

BEGIN_MESSAGE_MAP(CmfcStaticMapDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BTN_LOAD_CSV, &CmfcStaticMapDlg::OnBnClickedBtnLoadCsv)
	ON_BN_CLICKED(IDC_BTN_GET_MAP, &CmfcStaticMapDlg::OnBnClickedBtnGetMap)
END_MESSAGE_MAP()

// CmfcStaticMapDlg 메시지 처리기

BOOL CmfcStaticMapDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 시스템 메뉴에 "정보..." 메뉴 항목을 추가합니다.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	SetIcon(m_hIcon, TRUE);
	SetIcon(m_hIcon, FALSE);

	// 기본 API Key 설정
	m_strApiKeyID = _T("7bnfuicxjc");
	m_strApiKey = _T("60dZJe9mk0zEXCJMf4zyNcQfrMn6xn7VU6WZZAWu");
	UpdateData(FALSE);

	// 초기화
	UpdateStatus(_T("대기 중"));
	
	// 팬 기능 활성화
	m_staticMap.EnablePan(true);

	// OnInitDialog에서 테스트
	TRACE("API Key ID: %s\n", CStringA(m_strApiKeyID).GetString());
	TRACE("API Key: %s\n", CStringA(m_strApiKey).GetString());

	return TRUE;
}

void CmfcStaticMapDlg::OnSysCommand(UINT nID, LPARAM lParam)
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

void CmfcStaticMapDlg::OnPaint()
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

HCURSOR CmfcStaticMapDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

// CSV 파일 불러오기 버튼
void CmfcStaticMapDlg::OnBnClickedBtnLoadCsv()
{
	CFileDialog dlg(TRUE, _T("csv"), NULL, 
		OFN_HIDEREADONLY | OFN_FILEMUSTEXIST,
		_T("CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"));

	if (dlg.DoModal() == IDOK)
	{
		m_strCsvPath = dlg.GetPathName();
		UpdateData(FALSE);

		if (LoadCSVFile(m_strCsvPath))
		{
			UpdateStatus(_T("CSV 파일 로드 완료"));
		}
		else
		{
			UpdateStatus(_T("CSV 파일 로드 실패"));
			AfxMessageBox(_T("CSV 파일을 읽는 중 오류가 발생했습니다."));
		}
	}
}

// CSV 파일 로드
bool CmfcStaticMapDlg::LoadCSVFile(const CString& filePath)
{
	m_coordinates.clear();
	//m_listCoords.ResetContent();

	std::ifstream file(filePath);
	if (!file.is_open())
		return false;

	std::string line;
	int pointNum = 0;

	while (std::getline(file, line))
	{
		// 빈 줄 건너뛰기
		if (line.empty())
			continue;

		// 쉼표로 분리: distance, lat, lng, altitude, time1, time2, timestamp
		std::stringstream ss(line);
		std::string distStr, latStr, lonStr;
		
		// distance, lat, lng 순서로 읽기
		if (std::getline(ss, distStr, ',') && 
			std::getline(ss, latStr, ',') && 
			std::getline(ss, lonStr, ','))
		{
			try
			{
				// 공백 제거
				distStr.erase(0, distStr.find_first_not_of(" \t\r\n"));
				latStr.erase(0, latStr.find_first_not_of(" \t\r\n"));
				latStr.erase(latStr.find_last_not_of(" \t\r\n") + 1);
				lonStr.erase(0, lonStr.find_first_not_of(" \t\r\n"));
				lonStr.erase(lonStr.find_last_not_of(" \t\r\n") + 1);

				double lat = std::stod(latStr);
				double lon = std::stod(lonStr);
				int distance = std::stoi(distStr);
				
				m_coordinates.push_back(Coordinate(lat, lon));
				pointNum++;
				
			}
			catch (const std::exception& e)
			{
				// 변환 실패 시 로그 (디버깅용)
				CString errorMsg;
				errorMsg.Format(_T("Line parsing failed: %S"), e.what());
				TRACE(errorMsg);
			}
			catch (...)
			{
				// 기타 예외 무시
			}
		}
	}

	file.close();

	CString msg;
	msg.Format(_T("총 %d개의 좌표 로드됨"), static_cast<int>(m_coordinates.size()));
	UpdateStatus(msg);

	return m_coordinates.size() > 0;
}

// 지도 가져오기 버튼
void CmfcStaticMapDlg::OnBnClickedBtnGetMap()
{
	UpdateData(TRUE);

	if (m_strApiKey.IsEmpty())
	{
		AfxMessageBox(_T("네이버 API Client ID를 입력하세요."));
		return;
	}

	if (m_coordinates.empty())
	{
		AfxMessageBox(_T("먼저 CSV 파일을 로드하세요."));
		return;
	}

	UpdateStatus(_T("지도 다운로드 중..."));

	if (DownloadNaverMap())
	{
		UpdateStatus(_T("지도 표시 완료 (드래그로 이동, 마우스 휠로 확대/축소)"));
	}
	else
	{
		UpdateStatus(_T("지도 다운로드 실패"));
		AfxMessageBox(_T("지도를 가져오는 중 오류가 발생했습니다."));
	}
}

// 네이버 지도 URL 생성
CString CmfcStaticMapDlg::BuildNaverMapURL()
{
	CString url = _T("https://maps.apigw.ntruss.com/map-static/v2/raster?");
		
	// m_coordinates[0]의 위도, 경도 사용
	double centerLat = m_coordinates[0].latitude;
	double centerLon = m_coordinates[0].longitude;

	CString center;
	center.Format(_T("&center=%.6f,%.6f"), centerLon, centerLat);
	url += center;

	// 지도 크기 및 줌 레벨
	url += _T("&w=2048&h=2048&level=16");

	return url;
}

// 파일 다운로드
bool CmfcStaticMapDlg::DownloadFile(const CString& url, const CString& outputPath)
{
	// URL 파싱
	CStringA urlA(url);
	
	// URL을 구성요소로 분리
	URL_COMPONENTSA urlComponents;
	ZeroMemory(&urlComponents, sizeof(urlComponents));
	urlComponents.dwStructSize = sizeof(urlComponents);
	
	char szHostName[256] = {0};
	char szUrlPath[2048] = {0};
	
	urlComponents.lpszHostName = szHostName;
	urlComponents.dwHostNameLength = sizeof(szHostName);
	urlComponents.lpszUrlPath = szUrlPath;
	urlComponents.dwUrlPathLength = sizeof(szUrlPath);
	
	if (!InternetCrackUrlA(urlA, 0, 0, &urlComponents))
	{
		TRACE("URL 파싱 실패\n");
		return false;
	}

	TRACE("Host: %s\n", szHostName);
	TRACE("Path: %s\n", szUrlPath);

	// 인터넷 연결 초기화
	HINTERNET hInternet = InternetOpenA("MFC Static Map/1.0",
		INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
	if (!hInternet)
	{
		DWORD error = GetLastError();
		CString msg;
		msg.Format(_T("InternetOpen 실패: %d"), error);
		TRACE(msg);
		return false;
	}

	// 서버 연결
	HINTERNET hConnect = InternetConnectA(hInternet,
		szHostName,
		urlComponents.nPort,
		NULL, NULL,
		INTERNET_SERVICE_HTTP,
		0, 0);
	
	if (!hConnect)
	{
		DWORD error = GetLastError();
		CString msg;
		msg.Format(_T("InternetConnect 실패: %d"), error);
		TRACE(msg);
		InternetCloseHandle(hInternet);
		return false;
	}

	// HTTP 요청 생성
	DWORD dwFlags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE;
	if (urlComponents.nScheme == INTERNET_SCHEME_HTTPS)
	{
		dwFlags |= INTERNET_FLAG_SECURE;
	}

	HINTERNET hRequest = HttpOpenRequestA(hConnect,
		"GET",
		szUrlPath,
		NULL, NULL, NULL,
		dwFlags,
		0);
	
	if (!hRequest)
	{
		DWORD error = GetLastError();
		CString msg;
		msg.Format(_T("HttpOpenRequest 실패: %d"), error);
		TRACE(msg);
		InternetCloseHandle(hConnect);
		InternetCloseHandle(hInternet);
		return false;
	}

	// 헤더 설정
	CStringA apiKeyIDA(m_strApiKeyID);
	CStringA apiKeyA(m_strApiKey);
	
	CStringA headers;
	headers.Format("x-ncp-apigw-api-key-id:%s\r\nx-ncp-apigw-api-key:%s\r\n",
		apiKeyIDA.GetString(),
		apiKeyA.GetString());

	TRACE("Request Headers:\n%s\n", headers.GetString());

	// HTTP 요청 전송
	BOOL bSent = HttpSendRequestA(hRequest,
		headers,
		headers.GetLength(),
		NULL, 0);

	if (!bSent)
	{
		DWORD error = GetLastError();
		CString msg;
		msg.Format(_T("HttpSendRequest 실패: %d"), error);
		TRACE(msg);
		InternetCloseHandle(hRequest);
		InternetCloseHandle(hConnect);
		InternetCloseHandle(hInternet);
		return false;
	}

	// HTTP 상태 코드 확인
	DWORD statusCode = 0;
	DWORD statusCodeSize = sizeof(statusCode);
	HttpQueryInfoA(hRequest, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER,
		&statusCode, &statusCodeSize, NULL);

	TRACE("HTTP Status Code: %d\n", statusCode);

	if (statusCode != 200)
	{
		// 에러 응답 읽기
		char errorBuffer[2048] = {0};
		DWORD bytesRead = 0;
		InternetReadFile(hRequest, errorBuffer, sizeof(errorBuffer) - 1, &bytesRead);
		
		TRACE("Error Response (%d bytes):\n%s\n", bytesRead, errorBuffer);
		
		// 사용자에게 에러 메시지 표시
		CString userMsg;
		if (bytesRead > 0)
		{
			userMsg.Format(_T("HTTP 오류 %d:\n%S"), statusCode, errorBuffer);
		}
		else
		{
			userMsg.Format(_T("HTTP 오류 %d\n인증 정보를 확인하세요."), statusCode);
		}
		AfxMessageBox(userMsg);
		
		InternetCloseHandle(hRequest);
		InternetCloseHandle(hConnect);
		InternetCloseHandle(hInternet);
		return false;
	}

	// 파일 저장
	CFile file;
	if (!file.Open(outputPath, CFile::modeCreate | CFile::modeWrite))
	{
		TRACE(_T("파일 생성 실패: %s\n"), outputPath);
		InternetCloseHandle(hRequest);
		InternetCloseHandle(hConnect);
		InternetCloseHandle(hInternet);
		return false;
	}

	// 데이터 읽기 및 저장
	BYTE buffer[4096];
	DWORD bytesRead;
	DWORD totalBytes = 0;
	
	while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0)
	{
		file.Write(buffer, bytesRead);
		totalBytes += bytesRead;
	}

	file.Close();
	InternetCloseHandle(hRequest);
	InternetCloseHandle(hConnect);
	InternetCloseHandle(hInternet);

	CString msg;
	msg.Format(_T("다운로드 완료: %d bytes\n"), totalBytes);
	TRACE(msg);

	return totalBytes > 0;
}

// 지도 이미지 표시
void CmfcStaticMapDlg::DisplayMapImage(const CString& imagePath)
{
	// 기존 이미지 해제
	if (!m_imageMap.IsNull())
		m_imageMap.Destroy();

	// 이미지 로드
	HRESULT hr = m_imageMap.Load(imagePath);
	if (FAILED(hr))
	{
		CString msg;
		msg.Format(_T("이미지 로드 실패: 0x%08X"), hr);
		TRACE(msg);
		return;
	}

	TRACE(_T("이미지 로드 성공: %d x %d\n"), m_imageMap.GetWidth(), m_imageMap.GetHeight());

	// 커스텀 컨트롤에 이미지 설정
	m_staticMap.SetImage(&m_imageMap);
}

// 상태 업데이트
void CmfcStaticMapDlg::UpdateStatus(const CString& status)
{
	CString msg;
	msg.Format(_T("상태: %s"), status);
	m_staticStatus.SetWindowText(msg);
}

// URL 인코딩
CString CmfcStaticMapDlg::URLEncode(const CString& str)
{
	CString result;
	for (int i = 0; i < str.GetLength(); i++)
	{
		TCHAR ch = str[i];
		if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || 
			(ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' || ch == '~')
		{
			result += ch;
		}
		else
		{
			CString encoded;
			encoded.Format(_T("%%%02X"), (BYTE)ch);
			result += encoded;
		}
	}
	return result;
}

// 네이버 지도 다운로드
bool CmfcStaticMapDlg::DownloadNaverMap()
{
	CString url = BuildNaverMapURL();
	
	// URL 로깅
	TRACE(_T("Request URL: %s\n"), url);
	
	// 임시 파일 경로
	//TCHAR tempPath[MAX_PATH];
	//GetTempPath(MAX_PATH, tempPath);
	CString imagePath;
	imagePath=_T(".\\navermap.png");

	TRACE(_T("Output Path: %s\n"), imagePath);

	if (DownloadFile(url, imagePath))
	{
		DisplayMapImage(imagePath);
		return true;
	}

	return false;
}

