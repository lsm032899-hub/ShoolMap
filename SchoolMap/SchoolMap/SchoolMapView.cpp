#include "pch.h"
#include "framework.h"
#ifndef SHARED_HANDLERS
#include "SchoolMap.h"
#endif

#include "SchoolMapDoc.h"
#include "SchoolMapView.h"
#include <cmath>
#include <queue>
#include <vector>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// [[성능 튜닝]] 
// 1이면 모든 픽셀 검사(느림/정밀), 4~5면 듬성듬성 검사(빠름)
// 지도가 크다면 4 정도가 적당합니다.
#define STEP_SIZE 4 

IMPLEMENT_DYNCREATE(CSchoolMapView, CView)

BEGIN_MESSAGE_MAP(CSchoolMapView, CView)
    ON_COMMAND(ID_FILE_PRINT, &CView::OnFilePrint)
    ON_COMMAND(ID_FILE_PRINT_DIRECT, &CView::OnFilePrint)
    ON_COMMAND(ID_FILE_PRINT_PREVIEW, &CView::OnFilePrintPreview)
    ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

CSchoolMapView::CSchoolMapView() noexcept
{
    m_ptStart = CPoint(-1, -1);
    m_ptEnd = CPoint(-1, -1);
    m_nMode = 0; // 0:대기, 1:직선, 2:도로
}

CSchoolMapView::~CSchoolMapView()
{
}

BOOL CSchoolMapView::PreCreateWindow(CREATESTRUCT& cs)
{
    return CView::PreCreateWindow(cs);
}

void CSchoolMapView::OnInitialUpdate()
{
    CView::OnInitialUpdate();
    HRESULT hr = m_mapImage.Load(_T("C:\\MapData\\map.png"));
    if (FAILED(hr)) {
        AfxMessageBox(_T("이미지 로드 실패! C:\\MapData\\map.png 확인하세요."));
    }
}

// ==========================================================
// 1. 화면 그리기 (OnDraw)
// ==========================================================
void CSchoolMapView::OnDraw(CDC* pDC)
{
    CSchoolMapDoc* pDoc = GetDocument();
    ASSERT_VALID(pDoc);
    if (!pDoc) return;

    if (!m_mapImage.IsNull()) {
        m_mapImage.Draw(pDC->m_hDC, 0, 0);
    }

    // 마킹된 점들
    for (const auto& pt : m_nodes) {
        pDC->FillSolidRect(pt.x - 2, pt.y - 2, 5, 5, RGB(0, 0, 255));
    }

    // 경로 그리기
    if (m_ptStart.x != -1 && m_ptEnd.x != -1 && !m_pathPoints.empty()) {

        CPen pen;
        // Alt(직선)면 파란색, Ctrl+Shift(도로)면 빨간색
        if (m_nMode == 1) pen.CreatePen(PS_SOLID, 3, RGB(0, 0, 255));
        else pen.CreatePen(PS_SOLID, 3, RGB(255, 0, 0));

        CPen* pOldPen = pDC->SelectObject(&pen);

        pDC->MoveTo(m_pathPoints[0]);
        for (size_t i = 1; i < m_pathPoints.size(); i++) {
            pDC->LineTo(m_pathPoints[i]);
        }

        // 시작점/끝점 표시
        pDC->SelectObject(pOldPen);
        pDC->FillSolidRect(m_ptStart.x - 5, m_ptStart.y - 5, 10, 10, RGB(0, 255, 0)); // 시작(녹색)
        pDC->FillSolidRect(m_ptEnd.x - 5, m_ptEnd.y - 5, 10, 10, RGB(255, 0, 0));     // 끝(빨강)
    }
}

// ==========================================================
// 2. 마우스 클릭 처리
// ==========================================================
void CSchoolMapView::OnLButtonDown(UINT nFlags, CPoint point)
{
    bool bCtrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    bool bShift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    bool bAlt = (GetKeyState(VK_MENU) & 0x8000) != 0; // Alt 키

    // 1. [Alt + 클릭] : 직선 거리 (장애물 무시)
    if (bAlt) {
        if (m_ptStart.x == -1 || m_nMode != 1) { // 모드가 바뀌거나 처음 찍을 때
            m_ptStart = point;
            m_ptEnd = CPoint(-1, -1);
            m_nMode = 1; // 직선 모드
            m_pathPoints.clear();
            AfxMessageBox(_T("[직선] 시작점! 도착점을 클릭하세요 (Alt 누른채로)"));
        }
        else {
            m_ptEnd = point;
            CalculateStraightDistance(m_ptStart, m_ptEnd);
        }
        Invalidate();
    }
    // 2. [Ctrl + Shift + 클릭] : 도로 따라가기 (장애물 회피)
    else if (bCtrl && bShift) {
        if (m_ptStart.x == -1 || m_nMode != 2) {
            m_ptStart = point;
            m_ptEnd = CPoint(-1, -1);
            m_nMode = 2; // 도로 모드
            m_pathPoints.clear();
            AfxMessageBox(_T("[도로 탐색] 시작점! 도착점을 클릭하세요. (계산에 시간이 걸릴 수 있습니다)"));
        }
        else {
            m_ptEnd = point;
            FindRoadPath(m_ptStart, m_ptEnd);
        }
        Invalidate();
    }
    // 3. [Ctrl + 클릭] : 단순 점찍기
    else if (bCtrl) {
        m_nodes.push_back(point);
        Invalidate();
    }
    // 4. 그냥 클릭 : 초기화
    else {
        m_ptStart = CPoint(-1, -1);
        m_ptEnd = CPoint(-1, -1);
        m_pathPoints.clear();
        m_nMode = 0;
        Invalidate();
    }

    CView::OnLButtonDown(nFlags, point);
}

// ==========================================================
// 3. 직선 거리 계산 (Alt)
// ==========================================================
void CSchoolMapView::CalculateStraightDistance(CPoint start, CPoint end)
{
    m_pathPoints.clear();
    m_pathPoints.push_back(start);
    m_pathPoints.push_back(end); // 점 두개만 있으면 직선

    double dist = sqrt(pow(start.x - end.x, 2) + pow(start.y - end.y, 2));
    CString msg;
    msg.Format(_T("직선 거리: %.2f px\n(장애물 무시)"), dist);
    AfxMessageBox(msg);
}

// ==========================================================
// 4. 도로인지 판단하는 함수 (핵심!)
// ==========================================================
bool CSchoolMapView::IsWalkable(int x, int y)
{
    // 이미지 범위를 벗어나면 못 감
    if (x < 0 || y < 0 || x >= m_mapImage.GetWidth() || y >= m_mapImage.GetHeight())
        return false;

    // 픽셀 색상 가져오기
    COLORREF color = m_mapImage.GetPixel(x, y);
    int r = GetRValue(color);
    int g = GetGValue(color);
    int b = GetBValue(color);

    // [판별 로직]
    // 1. 도로: 보통 밝은 색 (흰색, 회색) -> RGB 평균이 높음
    // 2. 숲: 초록색이 유독 높음 (G > R+20 && G > B+20) 등
    // 여기서는 간단하게 "밝으면 도로"라고 가정합니다.
    // 어두운 건물이나 진한 초록 숲은 평균 밝기가 낮습니다.

    int brightness = (r + g + b) / 3;

    // 밝기 180 이상이면 도로라고 인정 (이 값을 조절하여 민감도 변경 가능)
    if (brightness > 180) return true;

    return false;
}

// ==========================================================
// 5. 도로 따라 최단 경로 찾기 (BFS 알고리즘)
// ==========================================================
void CSchoolMapView::FindRoadPath(CPoint start, CPoint end)
{
    // 시작점이나 끝점이 숲(어두운 곳)이면 경고
    if (!IsWalkable(start.x, start.y) || !IsWalkable(end.x, end.y)) {
        AfxMessageBox(_T("시작점이나 도착점이 도로 위가 아닙니다!\n흰색/밝은색 도로 위를 클릭해주세요."));
        return;
    }

    // BFS(너비 우선 탐색) 준비
    int width = m_mapImage.GetWidth();
    int height = m_mapImage.GetHeight();

    // 방문 여부 및 부모 노드 기록 (메모리 절약을 위해 map 사용 고려 가능하나 여기선 2차원 배열 느낌으로 처리)
    // 화면 전체를 1px 단위로 하면 너무 느리므로 STEP_SIZE 단위로 격자 처리
    int gridW = width / STEP_SIZE + 1;
    int gridH = height / STEP_SIZE + 1;

    // parent[y][x] : 현재 좌표로 오기 직전의 좌표 (역추적용)
    // 방문 안했으면 (-1, -1)
    std::vector<std::vector<CPoint>> parent(gridH, std::vector<CPoint>(gridW, CPoint(-1, -1)));

    std::queue<CPoint> q;

    // 그리드 좌표로 변환
    CPoint gridStart(start.x / STEP_SIZE, start.y / STEP_SIZE);
    CPoint gridEnd(end.x / STEP_SIZE, end.y / STEP_SIZE);

    q.push(gridStart);
    parent[gridStart.y][gridStart.x] = gridStart; // 시작점 방문 표시

    // 상하좌우 이동 방향
    int dx[] = { 0, 0, -1, 1 };
    int dy[] = { -1, 1, 0, 0 };

    bool found = false;
    CPoint current;

    // 탐색 시작
    while (!q.empty()) {
        current = q.front();
        q.pop();

        // 도착? (근처에 오면 도착으로 인정)
        if (abs(current.x - gridEnd.x) <= 1 && abs(current.y - gridEnd.y) <= 1) {
            found = true;
            break;
        }

        // 4방향 탐색
        for (int i = 0; i < 4; i++) {
            int nx = current.x + dx[i];
            int ny = current.y + dy[i];

            // 배열 범위 체크
            if (nx < 0 || nx >= gridW || ny < 0 || ny >= gridH) continue;

            // 이미 방문했으면 패스
            if (parent[ny][nx].x != -1) continue;

            // 실제 이미지 좌표로 도로인지 확인
            int realX = nx * STEP_SIZE;
            int realY = ny * STEP_SIZE;

            if (IsWalkable(realX, realY)) {
                parent[ny][nx] = current; // 족보 기록 (어디서 왔는지)
                q.push(CPoint(nx, ny));
            }
        }
    }

    // 경로 역추적 (Backtracking)
    m_pathPoints.clear();
    if (found) {
        CPoint trace = current;
        while (trace != gridStart) {
            m_pathPoints.push_back(CPoint(trace.x * STEP_SIZE, trace.y * STEP_SIZE));
            trace = parent[trace.y][trace.x];
        }
        m_pathPoints.push_back(start); // 시작점 추가

        // 경로 그릴 때 화면 갱신
        Invalidate();
    }
    else {
        AfxMessageBox(_T("길을 찾을 수 없습니다.\n중간에 끊겨있거나 숲으로 막혀있습니다."));
    }
}

// ... 나머지 함수들 ...
BOOL CSchoolMapView::OnPreparePrinting(CPrintInfo* pInfo) { return DoPreparePrinting(pInfo); }
void CSchoolMapView::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/) {}
void CSchoolMapView::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/) {}
void CSchoolMapView::AssertValid() const { CView::AssertValid(); }
void CSchoolMapView::Dump(CDumpContext& dc) const { CView::Dump(dc); }
CSchoolMapDoc* CSchoolMapView::GetDocument() const {
    ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CSchoolMapDoc)));
    return (CSchoolMapDoc*)m_pDocument;
}