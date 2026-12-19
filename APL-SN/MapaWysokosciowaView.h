#pragma once
#include <afxwin.h>
#include "MapaWysokosciowaDoc.h"
#include "KodyBledow.h"

class CMapaWysokosciowaView :    public CView
{
    DECLARE_DYNCREATE(CMapaWysokosciowaView)

protected:
    CMapaWysokosciowaView();
    virtual ~CMapaWysokosciowaView();
    void UstawScrollOdWidoku();
    DECLARE_MESSAGE_MAP()

public:
    virtual void OnDraw(CDC* pDC);
    void RysujMapeNumeryczn¹RGB512(CMapaWysokosciowaDoc::stNumerycznyModelTerenu_t* stNMT, CHwndRenderTarget* pRenderTarget, CD2DSolidColorBrush* pBrush);
    const int SCROLL_KROK = 50;
    const int SCROLL_STRONA = 200;

protected:
    afx_msg LRESULT OnDraw2d(WPARAM wParam, LPARAM lParam);
    float m_fZoom;
    UINT m_nVscroll;
    UINT m_nHscroll;
    UINT m_nSzerokoscOkna;
    UINT m_nWysokoscOkna;
    CD2DSolidColorBrush* m_pBrushMapyNMT;
    CD2DSolidColorBrush* m_pBrushSiatki;
    CD2DTextFormat* m_pTextFormat;
    CD2DLinearGradientBrush* m_pLinearGradientBrush;

public:
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg void OnSize(UINT nType, int cx, int cy);
};

