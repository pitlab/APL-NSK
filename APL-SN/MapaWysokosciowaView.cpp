#include "pch.h"
#include "MapaWysokosciowaView.h"
#include "MapaWysokosciowaDoc.h"

IMPLEMENT_DYNCREATE(CMapaWysokosciowaView, CView)

BEGIN_MESSAGE_MAP(CMapaWysokosciowaView, CView)
    ON_REGISTERED_MESSAGE(AFX_WM_DRAW2D, &CMapaWysokosciowaView::OnDraw2d)
	ON_WM_MOUSEWHEEL()
	ON_WM_VSCROLL()
	ON_WM_HSCROLL()
	ON_WM_SIZE()
END_MESSAGE_MAP()


CMapaWysokosciowaView::CMapaWysokosciowaView()
: m_fZoom(1.0f)
{
    // Enable D2D support for this window:
    EnableD2DSupport();
	m_pTextFormat = new CD2DTextFormat(GetRenderTarget(), _T("Verdana"), 14);
	m_pBrushMapyNMT = new CD2DSolidColorBrush(GetRenderTarget(), D2D1::ColorF(D2D1::ColorF::Gray));
	m_pBrushSiatki = new CD2DSolidColorBrush(GetRenderTarget(), D2D1::ColorF(D2D1::ColorF::Gray));

	D2D1_GRADIENT_STOP gradientStopsT³a[2] = {
	{0.0f, D2D1::ColorF(D2D1::ColorF::White)},
	{1.0f, D2D1::ColorF(D2D1::ColorF::Cornsilk)} };
	m_pLinearGradientBrush = new CD2DLinearGradientBrush(GetRenderTarget(), gradientStopsT³a, ARRAYSIZE(gradientStopsT³a), D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 0)));
}

CMapaWysokosciowaView::~CMapaWysokosciowaView()
{
}

void CMapaWysokosciowaView::OnDraw(CDC* pDC)
{
    
}



LRESULT CMapaWysokosciowaView::OnDraw2d(WPARAM wParam, LPARAM lParam)
{
    CHwndRenderTarget* pRenderTarget = reinterpret_cast<CHwndRenderTarget*>(lParam);
    ASSERT_VALID(pRenderTarget);
    if (pRenderTarget == nullptr)
        return FALSE;

	CD2DPointF pktfPoczatek, pktfKoniec;

	// Rzutowanie wskaŸnika dokumentu
	CMapaWysokosciowaDoc* pDoc = dynamic_cast<CMapaWysokosciowaDoc*>(GetDocument());
	ASSERT_VALID(pDoc);
	//pDoc->SetTitle(_T("Numeryczny Model Terenu"));
	
    ID2D1RenderTarget* pRT = pRenderTarget->GetRenderTarget();
    if (pRT == nullptr)
        return FALSE;

	CRect rOkno, rObiekt;
	GetClientRect(&rOkno);

	pRenderTarget->FillRectangle(rOkno, m_pLinearGradientBrush);
	
	//rysuj siatkê w której bêd¹ umieszczane kafelki mapy
	int //nLiniiPionowo = m_nSzerokoscOkna / roundf(m_fZoom * pDoc->m_stNMT.nKolumn);
	    nLiniiPionowo = (int)roundf(m_nSzerokoscOkna / (m_fZoom * pDoc->m_stNMT.nKolumn));
	for (int n = 0; n < nLiniiPionowo; n++)
	{
		pktfPoczatek.x = pktfKoniec.x = m_nHscroll + n * roundf(m_fZoom * pDoc->m_stNMT.nKolumn);
		pktfPoczatek.y = 0.0f;
		pktfKoniec.y = (float)m_nWysokoscOkna;
		pRenderTarget->DrawLine(pktfPoczatek, pktfKoniec, m_pBrushSiatki, 0.5f);
	}
	int //nLiniiPoziomo = m_nWysokoscOkna / roundf(m_fZoom * pDoc->m_stNMT.nWierszy);
	nLiniiPoziomo = (int)roundf(m_nWysokoscOkna / (m_fZoom * pDoc->m_stNMT.nWierszy));
	for (int n = 0; n < nLiniiPionowo; n++)
	{
		pktfPoczatek.y = pktfKoniec.y = m_nVscroll + n * roundf(m_fZoom * pDoc->m_stNMT.nWierszy);
		pktfPoczatek.x = 0.0f;
		pktfKoniec.x = (float)m_nSzerokoscOkna;
		pRenderTarget->DrawLine(pktfPoczatek, pktfKoniec, m_pBrushSiatki, 0.5f);
	}
	
	RysujMapeNumeryczn¹RGB512(&pDoc->m_stNMT, pRenderTarget, m_pBrushMapyNMT);
    return TRUE;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Rysuje mapê Numerycznego Modelu Terenu. Kolory rozkladaja siê 8 odcinkach po 64 stopnie jasnoœci nastêpuj¹co:
// RRRR = 8..5 x 64
//   GGGG = 6..3 x 64
//     BBBB = 4..1 x 64
// Parametry: 
//  *stNMT - wskaŸnik na mapê
//  pRenderTarget - narzêdzie rysuj¹ce
//  pBrush - parametry pêdzla 
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void CMapaWysokosciowaView::RysujMapeNumeryczn¹RGB512(CMapaWysokosciowaDoc::stNumerycznyModelTerenu_t* stNMT, CHwndRenderTarget* pRenderTarget, CD2DSolidColorBrush* pBrush)
{
	size_t Indeks;
	int16_t sPodstawaKoloru, sKolorR, sKolorG, sKolorB;
	CComPtr<ID2D1Bitmap> m_spBitmapaMapyNMT;
	size_t bufferSize = stNMT->vfWysokoœæ.size() * sizeof(float);
	std::vector<uint8_t> bgraBuffer(bufferSize);
	float fSkalaKoloru = (8 * 64) / (stNMT->fWysMax - stNMT->fWysMin);

	//for (int n = 0; n < stNMT->vfWysokoœæ.size(); n++)
	for (int n = 0; n < stNMT->nKolumn * stNMT->nWierszy; n++)
	{
		Indeks = n * sizeof(float);
		if (stNMT->vfWysokoœæ[n] != stNMT->fNodata)
		{
			//rysuj skalê kolorów przechodz¹c¹ z czerwonej przez zielon¹ w niebiesk¹ z czêœci¹ wspóln¹ 128 miedzy s¹siadujacymu kolorami
			sPodstawaKoloru = (int16_t)((stNMT->vfWysokoœæ[n] - stNMT->fWysMin) * fSkalaKoloru);
			if (sPodstawaKoloru > (6 * 64))	//tylko czerwony
			{
				sKolorB = 0;
				sKolorG = 0;
				sKolorR = sPodstawaKoloru - (4 * 64);
			}
			else
				if (sPodstawaKoloru > (4 * 64))	//czerwono-zielony
				{
					sKolorB = 0;
					sKolorG = (6 * 64) - sPodstawaKoloru;
					sKolorR = sPodstawaKoloru - (4 * 64);
				}
				else
					if (sPodstawaKoloru > (2 * 64))	//zielono-niebieski
					{
						sKolorR = 0;
						sKolorB = (4 * 64) - sPodstawaKoloru;
						sKolorG = sPodstawaKoloru - (6 * 64);
					}
					else   //tylko niebieski
					{
						sKolorB = (4 * 64) - sPodstawaKoloru;
						sKolorG = 0;
						sKolorR = 0;
					}

			bgraBuffer[Indeks + 0] = (uint8_t)sKolorB;	//B
			bgraBuffer[Indeks + 1] = (uint8_t)sKolorG;	//G
			bgraBuffer[Indeks + 2] = (uint8_t)sKolorR;	//R
		}
		else     //No Data
		{
			bgraBuffer[Indeks + 0] = 250;	//B
			bgraBuffer[Indeks + 1] = 0;		//G
			bgraBuffer[Indeks + 2] = 250;	//R
		}
		bgraBuffer[Indeks + 3] = 0xFF;			//Alfa		
	}

	D2D1_SIZE_U size = D2D1::SizeU(stNMT->nKolumn, stNMT->nWierszy);
	D2D1_BITMAP_PROPERTIES props = D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
	m_spBitmapaMapyNMT.Release();
	ID2D1RenderTarget* pRT = GetRenderTarget()->GetRenderTarget();
	HRESULT hr = pRT->CreateBitmap(size, bgraBuffer.data(), stNMT->nKolumn * 4, &props, &m_spBitmapaMapyNMT);

	if (m_spBitmapaMapyNMT)
		pRT->DrawBitmap(m_spBitmapaMapyNMT, D2D1::RectF((float)m_nHscroll, (float)m_nVscroll, (FLOAT)stNMT->nKolumn * m_fZoom + m_nHscroll, (FLOAT)stNMT->nWierszy * m_fZoom + m_nVscroll));
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na krêcenie kólkiem myszy, zmienia powiêkszenie mapy
// Parametry: 
//  nFlags - ?
//  zDelta - wzglêdny obrót kólka myszy
//  pt - wspó³rzêdne myszy
// zwraca: komunkat systemowy
///////////////////////////////////////////////////////////////////////////////////////////////////
BOOL CMapaWysokosciowaView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	if (zDelta > 0)
		m_fZoom *= 1.1f;
	else
		m_fZoom /= 1.1f;
	UstawScrollOdWidoku();
	Invalidate(FALSE);	
	return CView::OnMouseWheel(nFlags, zDelta, pt);
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na zmianê po³o¿enia scrolla poziomego
// Parametry: 
//  nSBCode - komunikat okreslaj¹cy sposobów zmiany po³o¿enia paska przewijania
//  nPos - liczbowa wartoœæ paska przewijania gdy by³ przeciagany w konkretne miejsce
//  pScrollBar* - wskaxŸnik na pasek przewijania
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void CMapaWysokosciowaView::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	switch (nSBCode)
	{
	case SB_BOTTOM:	// Scroll to bottom.
	case SB_ENDSCROLL:	break;		//End scroll.
	case SB_LINEDOWN:	 m_nVscroll += SCROLL_KROK;	break;	//Scroll one line down.
	case SB_LINEUP:	 if (m_nVscroll > (UINT)SCROLL_KROK)	m_nVscroll -= SCROLL_KROK;	break;//Scroll one line up.
	case SB_PAGEDOWN: m_nVscroll += SCROLL_STRONA;	break;	//Scroll one page down.
	case SB_PAGEUP:	if (m_nVscroll > (UINT)SCROLL_STRONA) m_nVscroll -= SCROLL_STRONA;	break;  //Scroll one page up.
	case SB_THUMBPOSITION:	m_nVscroll = nPos;	break;	 //Scroll to the absolute position.The current position is provided in nPos.
	case SB_THUMBTRACK:		m_nVscroll = nPos;	break;	//Drag scroll box to specified position.The current position is provided in nPos.
	case SB_TOP: m_nVscroll = 0;	break;		//Scroll to top.
	};
	Invalidate();
	CView::OnVScroll(nSBCode, m_nVscroll, pScrollBar);
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na zmianê po³o¿enia scrolla pionowego
// Parametry: 
//  nSBCode - komunikat okreslaj¹cy sposobów zmiany po³o¿enia paska przewijania
//  nPos - liczbowa wartoœæ paska przewijania gdy by³ przeciagany w konkretne miejsce
//  pScrollBar* - wskaxŸnik na pasek przewijania
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void CMapaWysokosciowaView::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	switch (nSBCode)
	{
	case SB_LEFT:			m_nHscroll = 0;	break;	// Scroll to far left.
	case SB_ENDSCROLL:		break;	//End scroll.
	case SB_LINELEFT:		if (m_nHscroll > (UINT)SCROLL_KROK)	m_nHscroll -= SCROLL_KROK;	break;// Scroll left.
	case SB_LINERIGHT:		m_nHscroll += SCROLL_KROK;	break;	//Scroll right.
	case SB_PAGELEFT:		if (m_nHscroll > (UINT)SCROLL_STRONA)	m_nHscroll -= SCROLL_STRONA;	break;	//Scroll one page left.
	case SB_PAGERIGHT:		m_nHscroll += SCROLL_STRONA;	break;	//Scroll one page right.
	case SB_RIGHT:			break;	//Scroll to far right
	case SB_THUMBPOSITION:		//Scroll to absolute position.The current position is specified by the nPos parameter.
	case SB_THUMBTRACK:		m_nHscroll = nPos;		break;	//Drag scroll
	}
	Invalidate();
	CView::OnHScroll(nSBCode, m_nHscroll, pScrollBar);
}


///////////////////////////////////////////////////////////////////////////////////////////////////
// Funkcja uaktualnia po³o¿enie obu pasków przewijania. Uruchamiane po zmianie stanu okna 
// Parametry: brak
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void CMapaWysokosciowaView::UstawScrollOdWidoku()
{
	SCROLLINFO scrollInfo = {};

	if (!GetScrollInfo(SB_HORZ, &scrollInfo))
	{
		TRACE("Can't get scroll info");
		return;
	}


	scrollInfo.cbSize = sizeof(scrollInfo);
	scrollInfo.nMin = 0;
	scrollInfo.nMax = (int)round(10 * SCROLL_STRONA * m_fZoom) - 1;
	scrollInfo.nPos = m_nHscroll;
	scrollInfo.nPage = SCROLL_STRONA;
	scrollInfo.fMask = SIF_ALL;
	VERIFY(SetScrollInfo(SB_HORZ, &scrollInfo));
	//TRACE("Bie¿Scroll=%d, MaxScroll=%d, Wykres=%d, zoom=%.3f\n", m_nBiezacyScrollPoziomo, m_nMaxScrollPoziomo, m_nSzerokoscWykresu, m_fZoomPoziomo);

	if (!GetScrollInfo(SB_VERT, &scrollInfo))
	{
		TRACE("Can't get scroll info");
		return;
	}
	scrollInfo.cbSize = sizeof(scrollInfo);
	scrollInfo.nMin = 0;
	scrollInfo.nMax = (int)round(10 * SCROLL_STRONA * m_fZoom) - 1;
	scrollInfo.nPos = m_nVscroll;
	scrollInfo.nPage = SCROLL_STRONA;
	scrollInfo.fMask = SIF_ALL;
	VERIFY(SetScrollInfo(SB_VERT, &scrollInfo));
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na zmiane rozmiaru okna. 
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void CMapaWysokosciowaView::OnSize(UINT nType, int cx, int cy)
{
	CView::OnSize(nType, cx, cy);

	m_nSzerokoscOkna = cx;
	m_nWysokoscOkna = cy;
	m_pLinearGradientBrush->SetEndPoint(CPoint(cx, cy));
	UstawScrollOdWidoku();
}
