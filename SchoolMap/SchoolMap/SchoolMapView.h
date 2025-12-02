#pragma once
#include <vector>
#include <atlimage.h> 

class CSchoolMapView : public CView
{
protected:
    CSchoolMapView() noexcept;
    DECLARE_DYNCREATE(CSchoolMapView)

public:
    CSchoolMapDoc* GetDocument() const;

    // [[ 변수 선언 ]]
    CImage m_mapImage;
    std::vector<CPoint> m_nodes;   // 단순 점 찍기용

    CPoint m_ptStart;              // 시작점
    CPoint m_ptEnd;                // 도착점

    // 경로 저장용 (직선이 아니라 구불구불한 길)
    std::vector<CPoint> m_pathPoints;

    // 모드 확인 (1: 직선거리, 2: 도로따라 길찾기)
    int m_nMode;

    // 작업 함수
public:
    void CalculateStraightDistance(CPoint start, CPoint end); // Alt 기능
    void FindRoadPath(CPoint start, CPoint end);              // Ctrl+Shift 기능
    bool IsWalkable(int x, int y);                            // 도로인지 숲인지 판별

    // MFC 재정의
public:
    virtual void OnDraw(CDC* pDC);
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
    virtual void OnInitialUpdate();

protected:
    virtual BOOL OnPreparePrinting(CPrintInfo* pInfo);
    virtual void OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo);
    virtual void OnEndPrinting(CDC* pDC, CPrintInfo* pInfo);

public:
    virtual ~CSchoolMapView();
#ifdef _DEBUG
    virtual void AssertValid() const;
    virtual void Dump(CDumpContext& dc) const;
#endif

protected:
    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
};

#ifndef _DEBUG
inline CSchoolMapDoc* CSchoolMapView::GetDocument() const
{
    return reinterpret_cast<CSchoolMapDoc*>(m_pDocument);
}
#endif