///////////////////////////////////////////////////////////////////////////////////////////////////
// Okno dialogowe konfiguracji wykresów telemetri
// 
// Fajny przykład drag&drop jest tutaj: https://www.codeproject.com/Articles/886711/Drag-Drop-Images-and-Drop-Descriptions-for-MFC-App
///////////////////////////////////////////////////////////////////////////////////////////////////


#include "pch.h"
#include "APL-SN.h"
#include "KonfiguracjaWyresow.h"
#include "afxdialogex.h"
#include "nlohmann/json.hpp"
#include "JsonWykresu.h"
#include <string>
#include "nlohmann/json.hpp"
#include <fstream>
#include <vector>
#include "KodyBledow.h"
#include "APL-SNDoc.h"

// Okno dialogowe KonfiguracjaWyresow

IMPLEMENT_DYNAMIC(KonfiguracjaWyresow, CDialogEx)

KonfiguracjaWyresow::KonfiguracjaWyresow(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_KONFIG_WYKRESOW, pParent)
	, m_bZawieraLog(FALSE)
	, m_strZakresMinWykresu(_T(""))
	, m_strZakresMaxWykresu(_T(""))
	, m_fZakresMinWykresu(0)
	, m_fZakresMaxWykresu(0)
{
#ifndef _WIN32_WCE
	EnableActiveAccessibility();
	m_pDoc = nullptr;
#endif
}

KonfiguracjaWyresow::~KonfiguracjaWyresow()
{
	if (m_ObrazkiDrzewa)
		m_ObrazkiDrzewa.DeleteImageList();
	
	if (m_cDrzewoWykresow)
		m_cDrzewoWykresow.DeleteAllItems();
}

void KonfiguracjaWyresow::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LISTA_DANYCH, m_cListaDanych);
	DDX_Control(pDX, IDC_TREE_WYKRESOW, m_cDrzewoWykresow);
	DDX_Control(pDX, IDC_MFCCOLOR, m_ctrlKolor);
	DDX_Text(pDX, IDC_EDIT_WYKRES_MIN, m_strZakresMinWykresu);
	DDX_Text(pDX, IDC_EDIT_WYKRES_MAX, m_strZakresMaxWykresu);
}


BEGIN_MESSAGE_MAP(KonfiguracjaWyresow, CDialogEx)
	ON_NOTIFY(LVN_BEGINDRAG, IDC_LISTA_DANYCH, &KonfiguracjaWyresow::OnLvnBegindragListaDanych)
	ON_BN_CLICKED(IDOK, &KonfiguracjaWyresow::OnBnClickedOk)
	ON_NOTIFY(BCN_DROPDOWN, IDOK, &KonfiguracjaWyresow::OnDropdownIdok)
//obsługa komunikatu
	ON_WM_DROPFILES()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_SETCURSOR()
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LISTA_DANYCH, &KonfiguracjaWyresow::OnLvnItemchangedListaDanych)
	ON_WM_CTLCOLOR()
	ON_BN_CLICKED(IDC_MFCCOLOR, &KonfiguracjaWyresow::OnBnClickedMfccolor)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_WYKRESOW, &KonfiguracjaWyresow::OnTvnSelchangedTreeWykresow)
	ON_NOTIFY(TVN_SELCHANGING, IDC_TREE_WYKRESOW, &KonfiguracjaWyresow::OnTvnSelchangingTreeWykresow)
	ON_NOTIFY(NM_CLICK, IDC_TREE_WYKRESOW, &KonfiguracjaWyresow::OnNMClickTreeWykresow)
	ON_EN_CHANGE(IDC_EDIT_WYKRES_MIN, &KonfiguracjaWyresow::OnEnChangeEditWykresMin)
	ON_EN_CHANGE(IDC_EDIT_WYKRES_MAX, &KonfiguracjaWyresow::OnEnChangeEditWykresMax)
	ON_BN_CLICKED(IDC_BUT_ZAPISZ_KONF, &KonfiguracjaWyresow::OnBnClickedButZapiszKonf)
	ON_BN_CLICKED(IDC_BUT_CZYTAJ_KONF, &KonfiguracjaWyresow::OnBnClickedButCzytajKonf)
END_MESSAGE_MAP()


// Procedury obsługi komunikatów KonfiguracjaWyresow

/// <summary>
/// Rozpocząto przeciaganie zmiennej z listy dostepnych danych
/// </summary>
/// <param name="pNMHDR"></param>
/// <param name="pResult"></param>
void KonfiguracjaWyresow::OnLvnBegindragListaDanych(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	DrzewoWykresow::stZmienna_t stZmienna;
	UpdateData(TRUE);
	int nIndeksZmiennej = m_cListaDanych.GetSelectionMark();
	stZmienna.strNazwa = m_cListaDanych.GetItemText(nIndeksZmiennej, LD_NAZWA);
	stZmienna.sIdZmiennej = (uint16_t)_ttoi(m_cListaDanych.GetItemText(nIndeksZmiennej, LD_ID));
	CString str = m_cListaDanych.GetItemText(nIndeksZmiennej, LD_ZRODLO);
	if (str == "Tele")
		stZmienna.chZrodloZmiennej = 0;
	else
	if (str.GetAt(0) == 'L')	//czy pierwszy znak wskazuje na "Log"
	{
		str.Delete(0, 3);	//skasuj 3 pierwsze znaki po to aby została sama cyfra
		stZmienna.chZrodloZmiennej = (uint8_t)_ttoi(str);
		m_bZawieraLog = TRUE;
	}
		
	stZmienna.fMin = (float)_ttof(m_cListaDanych.GetItemText(nIndeksZmiennej, LD_MIN));
	stZmienna.fMax = (float)_ttof(m_cListaDanych.GetItemText(nIndeksZmiennej, LD_MAX));
	COLORREF cKolor = m_ctrlKolor.GetColor();
	stZmienna.cKolorD2D1 = (D2D1::ColorF((float)GetRValue(cKolor), (float)GetGValue(cKolor), (float)GetBValue(cKolor), 1.0f));
	
	if ((stZmienna.strNazwa) && (stZmienna.sIdZmiennej < LICZBA_ZMIENNYCH_TELEMETRYCZNYCH))
	{
		m_cDrzewoWykresow.UstawDaneNowegoWykresu(stZmienna);
		m_bKursorPrzeciaganie = TRUE;
	}
	*pResult = 0;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Inicjalizacja zawartości okna dialogowego
// Zwraca: TRUE
///////////////////////////////////////////////////////////////////////////////////////////////////
BOOL KonfiguracjaWyresow::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	CString strNapis;
	int nRozmiarZmiennej;
	int nLiczbaDanych;
	int nLicznikZmiennych = 0;
	int nLiczbaZmiannychLogu;
	float fZmienna, fMin, fMax;

	m_cListaDanych.InsertColumn(LD_NAZWA, _T("Nazwa zmiennej"), LVCFMT_CENTER, 130);
	m_cListaDanych.InsertColumn(LD_ID, _T("ID"), LVCFMT_CENTER, 30);
	m_cListaDanych.InsertColumn(LD_ZRODLO, _T("Źrodlo"), LVCFMT_CENTER, 45);
	m_cListaDanych.InsertColumn(LD_LPOMIAR, _T("Pomiarów"), LVCFMT_CENTER, 60);
	m_cListaDanych.InsertColumn(LD_MIN, _T("Min"), LVCFMT_CENTER, 60);
	m_cListaDanych.InsertColumn(LD_MAX, _T("Max"), LVCFMT_CENTER, 60);

	//czy są jakieś dane?
	nLiczbaDanych = (int)getProtokol().m_vDaneTelemetryczne.size();
	if (nLiczbaDanych)
	{
		for (int n = 0; n < LICZBA_ZMIENNYCH_TELEMETRYCZNYCH; n++)
		{
			//policz niezerowe dane dla tej zmiennej
			nRozmiarZmiennej = 0;
			fMin = WARTOSC_MAX;
			fMax = WARTOSC_MIN;
			for (int x = 0; x < nLiczbaDanych; x++)
			{
				fZmienna = getProtokol().m_vDaneTelemetryczne[x].fDane[n];
				if (fZmienna)
				{
					nRozmiarZmiennej++;
					if (fZmienna < fMin)
						fMin = fZmienna;
					if (fZmienna > fMax)
						fMax = fZmienna;
				}
			}
			
			//na listę wstaw tylko istniejace dane
			if (nRozmiarZmiennej)
			{
				m_cListaDanych.InsertItem(nLicznikZmiennych, m_pDoc->m_strNazwyZmiennychTele[n]);
				
				strNapis.Format(_T("%d"), n);
				m_cListaDanych.SetItemText(nLicznikZmiennych, LD_ID, strNapis);			//ID
				m_cListaDanych.SetItemText(nLicznikZmiennych, LD_ZRODLO, _T("Telem"));	//Źródło
				strNapis.Format(_T("%d"), nRozmiarZmiennej);
				m_cListaDanych.SetItemText(nLicznikZmiennych, LD_LPOMIAR, strNapis);	//liczba pomiarów

				if (fMin > 1000)
					strNapis.Format(_T("%.0f"), fMin);
				else if (fMin > 100)
					strNapis.Format(_T("%.1f"), fMin);
				else if (fMin > 10)
					strNapis.Format(_T("%.2f"), fMin);
				else
					strNapis.Format(_T("%.3f"), fMin);
				m_cListaDanych.SetItemText(nLicznikZmiennych, 4, strNapis);	//min

				if (fMax > 1000)
					strNapis.Format(_T("%.0f"), fMax);
				else if (fMax > 100)
					strNapis.Format(_T("%.1f"), fMax);
				else if (fMax > 10)
					strNapis.Format(_T("%.2f"), fMax);
				else
					strNapis.Format(_T("%.3f"), fMax);
				m_cListaDanych.SetItemText(nLicznikZmiennych, 5, strNapis);	//max
				nLicznikZmiennych++;
			}
		}
	}
	
	//do listy dodaj zmiene z logu jeżeli jakiś jest otwarty
	//https://www.codeproject.com/Tips/5349107/Activate-Document-Window-in-MDI-Application
	POSITION Pos = AfxGetApp()->GetFirstDocTemplatePosition();
	CDocTemplate* pDocTmpl = AfxGetApp()->GetNextDocTemplate(Pos);
	POSITION PosDoc = pDocTmpl->GetFirstDocPosition();	
	uint8_t chNumerLogu = 1;	//0 = telemetria, log zaczyna się od 1

	while (PosDoc != NULL)		//analizuj wszystkie otwarte dokumenty
	{
		m_pDoc = (CAPLSNDoc*)pDocTmpl->GetNextDoc(PosDoc);
		nLiczbaZmiannychLogu = (int)m_pDoc->m_vLog.size();
		

		for (int n = 0; n < nLiczbaZmiannychLogu; n++)
		{
			//policz niezerowe dane dla tej zmiennej
			nRozmiarZmiennej = 0;
			fMin = WARTOSC_MAX;
			fMax = WARTOSC_MIN;
			nLiczbaDanych = (int)m_pDoc->m_vLog[n].vfWartosci.size();
			for (int x = 0; x < nLiczbaDanych; x++)
			{
				fZmienna = m_pDoc->m_vLog[n].vfWartosci[x];
				//if (fZmienna)
				{
					nRozmiarZmiennej++;
					if (fZmienna < fMin)
						fMin = fZmienna;
					if (fZmienna > fMax)
						fMax = fZmienna;
				}
			}

			if (nRozmiarZmiennej)
			{
				m_cListaDanych.InsertItem(nLicznikZmiennych, m_pDoc->m_vLog[n].strNazwaZmiennej);
				strNapis.Format(_T("%d"), nLicznikZmiennych);		
				m_cListaDanych.SetItemText(nLicznikZmiennych, 1, strNapis);	//ID
				strNapis.Format(_T("Log%d"), chNumerLogu);
				m_cListaDanych.SetItemText(nLicznikZmiennych, 2, strNapis);	//źródło
				strNapis.Format(_T("%d"), nRozmiarZmiennej);
				m_cListaDanych.SetItemText(nLicznikZmiennych, 3, strNapis);	//liczba pomiarów

				if (fMin > 1000)
					strNapis.Format(_T("%.0f"), fMin);
				else if (fMin > 100)
					strNapis.Format(_T("%.1f"), fMin);
				else if (fMin > 10)
					strNapis.Format(_T("%.2f"), fMin);
				else 
					strNapis.Format(_T("%.3f"), fMin);
				m_cListaDanych.SetItemText(nLicznikZmiennych, 4, strNapis);	//min

				if (fMax > 1000)
					strNapis.Format(_T("%.0f"), fMax);
				else if (fMax > 100)
					strNapis.Format(_T("%.1f"), fMax);
				else if (fMax > 10)
					strNapis.Format(_T("%.2f"), fMax);
				else
					strNapis.Format(_T("%.3f"), fMax);
				m_cListaDanych.SetItemText(nLicznikZmiennych, 5, strNapis);	//max
				nLicznikZmiennych++;
			}
		}
		chNumerLogu++;
	}

	//wstaw do kontrolki obiekty wcześniej zdefinioane w statycznym wektorze
	WstawGrupeWykresow(&m_cDrzewoWykresow);

	m_DropTarget.Register(this);
	//m_cDrzewoWykresow.DragAcceptFiles();	//drzewo akceptuje przeciagane do niego wykresy
	//CMFCColorPickerCtrl();

	m_ctrlKolor.SetColor(RGB(0, 0, 255));	//ustaw niebieski, bo taki kolor domyślnie mają wykresy
	//m_ctrlKolor.SetType(CMFCColorPickerCtrl::COLORTYPE::HEX_GREYSCALE);	// LUMINANCE, PICKER, HEX and HEX_GREYSCALE.
	//CPalette paleta;
	//paleta.CreateHalftonePalette(this->GetDC());
	/*LOGPALETTE logpalete;
	paleta.CreatePalette(&logpalete);
	m_ctrlKolor.SetPalette(&paleta);
	m_ctrlKolor.SetColor(0x000000FF);*/


	//obsługa obrazków w drzewie
	UINT uiBmpId = theApp.m_bHiColorIcons ? IDB_CLASS_VIEW_24 : IDB_CLASS_VIEW;
	CBitmap bmp;
	if (!bmp.LoadBitmap(uiBmpId))
	{
		TRACE(_T("Nie można załadować mapy bitowej: %x\n"), uiBmpId);
		ASSERT(FALSE);
		return FALSE;
	}

	BITMAP bmpObj;
	bmp.GetBitmap(&bmpObj);

	UINT nFlags = ILC_MASK;

	nFlags |= (theApp.m_bHiColorIcons) ? ILC_COLOR24 : ILC_COLOR4;
	if (m_ObrazkiDrzewa == NULL)
		m_ObrazkiDrzewa.Create(16, bmpObj.bmHeight, nFlags, 0, 0);
	m_ObrazkiDrzewa.Add(&bmp, RGB(255, 0, 0));
	m_cDrzewoWykresow.SetImageList(&m_ObrazkiDrzewa, TVSIL_NORMAL);
	return TRUE;  // return TRUE unless you set the focus to a control
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Funkcja wstawia wykresy do okna z wektora
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::WstawGrupeWykresow(DrzewoWykresow *dDrzewo)
{
	HTREEITEM hDrzewa;
	CString strNazwaGalezi;
	CString strNazwaWykresu;
	int nLiczbaGrupWykresow = (int)dDrzewo->vGrupaWykresow.size();

	dDrzewo->DeleteAllItems();
	const DWORD dwViewStyle = WS_CHILD | WS_VISIBLE | TVS_HASLINES | TVS_LINESATROOT | TVS_HASBUTTONS | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | TVS_SHOWSELALWAYS;
	dDrzewo->SetExtendedStyle(dwViewStyle, dwViewStyle);

	dDrzewo->m_hGlownyWezel = dDrzewo->InsertItem(_T("Wykresy"), 0, 0, TVI_ROOT, TVI_FIRST);
	dDrzewo->SetItemState(dDrzewo->m_hGlownyWezel, TVIS_BOLD, TVIS_BOLD);	//pogrub 

	if (!nLiczbaGrupWykresow)
	{
		//Jezeli nie ma żadnej grupy wykresów to dodaj pierwszą
		DrzewoWykresow::stGrupaWykresow_t stGrupa;
		stGrupa.chTypWykresu = WYKRES_WSPOLNA_SKALA;
		dDrzewo->vGrupaWykresow.push_back(stGrupa);
		nLiczbaGrupWykresow = 1;
	}

	for (int g = 0; g < nLiczbaGrupWykresow; g++)
	{
		if (dDrzewo->vGrupaWykresow[g].chTypWykresu == WYKRES_WSPOLNA_SKALA)
			strNazwaGalezi.Format(_T("Wspólna skala %d"), g + 1);
		else
			strNazwaGalezi.Format(_T("Osobne skale %d"), g + 1);

		hDrzewa = dDrzewo->InsertItem(strNazwaGalezi, 1, 1, dDrzewo->m_hGlownyWezel);
		dDrzewo->vGrupaWykresow[g].hGalazWykresow = hDrzewa;

		//jeżeli istnieją wykresy utworzone wcześniej to wstaw nowe uchwyty do nich
		int nLiczbaWykresow = (int)dDrzewo->vGrupaWykresow[g].vZmienne.size();
		for (int w = 0; w < nLiczbaWykresow; w++)
		{
			strNazwaWykresu = dDrzewo->vGrupaWykresow[g].vZmienne[w].strNazwa;
			if (dDrzewo->vGrupaWykresow[g].chTypWykresu == WYKRES_OSOBNA_SKALA)
				hDrzewa = dDrzewo->InsertItem(strNazwaWykresu, 3, 4, dDrzewo->vGrupaWykresow[g].hGalazWykresow);
			else
				hDrzewa = dDrzewo->InsertItem(strNazwaWykresu, 5, 6, dDrzewo->vGrupaWykresow[g].hGalazWykresow);
			dDrzewo->vGrupaWykresow[g].vZmienne[w].hWykres = hDrzewa;
		}
		dDrzewo->Expand(dDrzewo->vGrupaWykresow[g].hGalazWykresow, TVE_EXPAND);
	}
	dDrzewo->Expand(dDrzewo->m_hGlownyWezel, TVE_EXPAND);		//rozwiń gałęzie w głównym węźle drzewa
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Zamknięcie okna przyciskiem OK
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::OnBnClickedOk()
{
	CDialogEx::OnOK();
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na upuszczenie w obrębie okna
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::OnDropdownIdok(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMBCDROPDOWN pDropDown = reinterpret_cast<LPNMBCDROPDOWN>(pNMHDR);
	*pResult = 0;
}



void KonfiguracjaWyresow::OnMouseMove(UINT nFlags, CPoint point)
{
	if (m_bPrzeciaganieMysza)
	{
		m_cpPozycjaMyszy = point;
		Invalidate();
		UpdateWindow();
	}
	CDialogEx::OnMouseMove(nFlags, point);
}



void KonfiguracjaWyresow::OnLButtonDown(UINT nFlags, CPoint point)
{
	m_bPrzeciaganieMysza = TRUE;
	CDialogEx::OnLButtonDown(nFlags, point);
}



void KonfiguracjaWyresow::OnLButtonUp(UINT nFlags, CPoint point)
{
	m_bPrzeciaganieMysza = FALSE;
	m_bKursorPrzeciaganie = FALSE;
	CDialogEx::OnLButtonUp(nFlags, point);
}



//przesłania zmianę kursora
BOOL KonfiguracjaWyresow::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (m_bKursorPrzeciaganie)
	{
		::SetCursor(AfxGetApp()->LoadStandardCursor(IDC_CROSS));
		return TRUE;
	}
	else
	{
		::SetCursor(AfxGetApp()->LoadStandardCursor(IDC_ARROW));
		return TRUE;
	}


	return CDialogEx::OnSetCursor(pWnd, nHitTest, message);
}



void KonfiguracjaWyresow::OnLvnItemchangedListaDanych(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	*pResult = 0;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na zmianę koloru: ustawia kolor w klasie drzewa skąd umieszczany jest w wektorze konfiguracji wykresów
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::OnBnClickedMfccolor()
{
	int nGrupa = 0;
	int nWykres = 0;
	COLORREF cKolor = m_ctrlKolor.GetColor();


	/*CMFCColorDialog dlg(RGB(0, 0, 255), 0, this);

	if (dlg.DoModal() == IDOK)
	{
		cKolor = m_ctrlKolor.GetColor();
		//m_colorButton.SetColor(cKolor, cKolor);
	}*/



	m_cDrzewoWykresow.UstawKolorWykresu(cKolor);
	

	HTREEITEM hWykres = m_cDrzewoWykresow.GetSelectedItem();
	if (m_cDrzewoWykresow.ZnajdzWykres(hWykres, &nGrupa, &nWykres))
	{
		m_cDrzewoWykresow.vGrupaWykresow[nGrupa].vZmienne[nWykres].cKolorD2D1 = m_cDrzewoWykresow.ZmienCOLORREFnaKolorF(cKolor);
	}
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na zmianę wyboru elementu w drzewie
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::OnTvnSelchangedTreeWykresow(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	//D2D1::ColorF cKolorD2D1;

	//pNMTreeView->itemNew;

	
	*pResult = 0;
}


void KonfiguracjaWyresow::OnTvnSelchangingTreeWykresow(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);

	*pResult = 0;
}


void KonfiguracjaWyresow::OnNMClickTreeWykresow(NMHDR* pNMHDR, LRESULT* pResult)
{
	COLORREF cKolor;

	HTREEITEM hDrzewa = m_cDrzewoWykresow.GetSelectedItem();
	int nLiczbaGrupWykresow = (int)m_cDrzewoWykresow.vGrupaWykresow.size();
	for (int g = 0; g < nLiczbaGrupWykresow; g++)
	{
		int nLiczbaWykresow = (int)m_cDrzewoWykresow.vGrupaWykresow[g].vZmienne.size();
		for (int w = 0; w < nLiczbaWykresow; w++)
		{
			if (m_cDrzewoWykresow.vGrupaWykresow[g].vZmienne[w].hWykres == hDrzewa)
			{
				D2D1::ColorF cKolorD2D1 = m_cDrzewoWykresow.vGrupaWykresow[g].vZmienne[w].cKolorD2D1;
				cKolor = m_cDrzewoWykresow.ZmienKolorFNaCOLORREF(cKolorD2D1);
				m_ctrlKolor.SetColor(cKolor);
			}
		}
	}
	UpdateData(FALSE);
	*pResult = 0;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Ręczne wprowadzenie dolnego zakresu wykresu
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::OnEnChangeEditWykresMin()
{
	UpdateData(TRUE);
	m_strZakresMinWykresu.Replace(_T(','), _T('.'));
	m_fZakresMinWykresu = (float)_wtof(m_strZakresMinWykresu);

}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Ręczne wprowadzenie górnego zakresu wykresu
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::OnEnChangeEditWykresMax()
{
	UpdateData(TRUE);
	m_strZakresMaxWykresu.Replace(_T(','), _T('.'));
	m_fZakresMaxWykresu = (float)_wtof(m_strZakresMaxWykresu);
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Obsługa przycisku zapisu konfiguracji wykresów
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::OnBnClickedButZapiszKonf()
{
	JsonWykresu JsonWykr;
	OPENFILENAME ofn;
	wchar_t wcNazwaPliku[_MAX_PATH];

	wcNazwaPliku[0] = '\0';
	ZeroMemory(&ofn, sizeof(OPENFILENAME));
	ofn.lStructSize = sizeof(OPENFILENAME);
	//ofn.hwndOwner = this->m_hWnd;
	ofn.hwndOwner = this->GetSafeHwnd();
	ofn.lpstrFile = wcNazwaPliku;
	ofn.nMaxFile = _countof(wcNazwaPliku);
	ofn.lpstrFilter = _T("Konfiguracja Wykresów\0*.json\0");
	ofn.nFilterIndex = 1;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = _T("../KonfigWykr");
	ofn.Flags = OFN_PATHMUSTEXIST;
	ofn.lpstrDefExt = _T("json");
	ofn.lpstrTitle = _T("Nazwij plik z konfiguracją wykresów");

	//otwórz dialog i wskaż plik
	if (GetSaveFileName(&ofn) != TRUE)
		return;

	
	//int nLiczbaGrup = (int)m_cDrzewoWykresow.vGrupaWykresow.size();
	//int nLiczbaWykresow = (int)m_cDrzewoWykresow.vGrupaWykresow[0].vZmienne.size();
	int nIndeksGrupy = 0;

	for (const auto& vGrupa : m_cDrzewoWykresow.vGrupaWykresow)
	{
		JsonWykresu::stKonfGrupy_t stKonfGrupy;

		stKonfGrupy.nTypWykresu = vGrupa.chTypWykresu;
		stKonfGrupy.strNazwaGrupy.Format(_T("Grupay %d"), nIndeksGrupy+1);
		for (const auto& vWykres : m_cDrzewoWykresow.vGrupaWykresow[nIndeksGrupy].vZmienne)
		{
			JsonWykresu::stKonfWykr_t stKonfWykr;

			stKonfWykr.nIndeksZmiennej = vWykres.sIdZmiennej;
			stKonfWykr.fKolor = vWykres.cKolorD2D1;
			stKonfWykr.strNazwaWykresu = vWykres.strNazwa;
			stKonfWykr.fMin = vWykres.fMin;
			stKonfWykr.fMax = vWykres.fMax;
			stKonfGrupy.vKonfWykresow.push_back(stKonfWykr);
		}
		JsonWykr.vKonfGrupy.push_back(stKonfGrupy);
		nIndeksGrupy++;
	}

	if (JsonWykr.Zapisz(wcNazwaPliku) != ERR_OK)
	{
		MessageBoxExW(this->m_hWnd, _T("Nie mogę zapisać konfiguracji."), _T("Ojojojoj!"), MB_ICONWARNING, 0);
	}
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Obsługa przycisku odczytu konfiguracji wykresów
// Zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void KonfiguracjaWyresow::OnBnClickedButCzytajKonf()
{
	JsonWykresu JsonWykr;
	OPENFILENAME ofn = {};
	wchar_t wcNazwaPliku[_MAX_PATH] = {};
	int nIndeksGrupy = 0;
	DrzewoWykresow::stGrupaWykresow_t stGrupa;
	DrzewoWykresow::stZmienna_t stZmienna;

	wcNazwaPliku[0] = '\0';
	ZeroMemory(&ofn, sizeof(OPENFILENAME));
	ofn.lStructSize = sizeof(OPENFILENAME);
//	ofn.hwndOwner = this->m_hWnd;
	ofn.hwndOwner = this->GetSafeHwnd();
	ofn.lpstrFile = wcNazwaPliku;
	ofn.nMaxFile = _countof(wcNazwaPliku);
	ofn.lpstrFilter = _T("Konfiguracja Wykresów\0*.json\0");
	ofn.nFilterIndex = 1;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = _T("../KonfigWykr");
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_EXPLORER;
	ofn.lpstrDefExt = _T("json");
	ofn.lpstrTitle = _T("Wskaż plik z konfiguracją wykresów");

	//otwórz dialog i wskaż plik
	if (GetOpenFileName(&ofn) != TRUE)		//tutaj pojawia się wyjątek
		return;

	std::ifstream file(wcNazwaPliku);

	if (!file.is_open())
		return;

	JsonWykr.Czytaj(wcNazwaPliku);
	m_cDrzewoWykresow.vGrupaWykresow.clear();
	for (const auto& vGrupa : JsonWykr.vKonfGrupy)
	{
		stGrupa.chTypWykresu = vGrupa.nTypWykresu;
		m_cDrzewoWykresow.vGrupaWykresow.push_back(stGrupa);

		for (const auto& vWykres : JsonWykr.vKonfGrupy[nIndeksGrupy].vKonfWykresow)
		{
			stZmienna.sIdZmiennej = vWykres.nIndeksZmiennej;
			stZmienna.cKolorD2D1 = vWykres.fKolor;
			stZmienna.strNazwa = vWykres.strNazwaWykresu;
			stZmienna.fMin = vWykres.fMin;
			stZmienna.fMax = vWykres.fMax;
			m_cDrzewoWykresow.vGrupaWykresow[nIndeksGrupy].vZmienne.push_back(stZmienna);	//dodaj wykresy do istniejącej grupy
		}		
		nIndeksGrupy++;
	}
	WstawGrupeWykresow(&m_cDrzewoWykresow);
}
