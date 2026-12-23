
// APL-SNDoc.h: interfejs klasy CAPLSNDoc
#include "AnalizatorLogu.h"
#include "sys_def_wspolny.h"
#include "MapaWysokosciowaDoc.h"
//

#pragma once
#define ROZMIAR_BUFORA_ODCZYTU_LOGU		1024

class CAPLSNDoc : public CDocument
{
protected: // utwórz tylko na podstawie serializacji
	CAPLSNDoc() noexcept;
	DECLARE_DYNCREATE(CAPLSNDoc)

// Atrybuty
public:

// Operacje
public:
	uint16_t m_sZdjecieRGB565[480 * 320];
	BOOL m_bZdjecieGotowe;
	BOOL m_bFFTGotowe;
	BOOL m_bOdczytanaMapaNMT;
	float m_fWynikFFT[LICZBA_TESTOW_FFT][LICZBA_ZMIENNYCH_FFT][FFT_MAX_ROZMIAR / 2];	//wartość sygnału wyjściowego	

// Przesłania
public:
	virtual BOOL OnNewDocument();
	virtual void Serialize(CArchive& ar);
	CAnalizatorLogu m_cAnalizatorLogu;
	CMapaWysokosciowaDoc m_cMapaWysokosciowa;
	CMapaWysokosciowaDoc::stNumerycznyModelTerenu_t m_stNMT;
	std::vector <CAnalizatorLogu::stZmiennaLogu_t> m_vLog;		//zmienna przechowująca odczytany log
	CString m_strNazwyZmiennychTele[LICZBA_ZMIENNYCH_TELEMETRYCZNYCH];
	BOOL m_bOdczytanoLog;
	//virtual BOOL OnZapiszDokument(LPCTSTR lpszPathName);
	virtual BOOL OnSaveDocument(LPCTSTR lpszPathName);

	//virtual BOOL OnCzytajDokument(LPCTSTR lpszPathName);
	virtual BOOL OnOpenDocument(LPCTSTR lpszPathName);

#ifdef SHARED_HANDLERS
	virtual void InitializeSearchContent();
	virtual void OnDrawThumbnail(CDC& dc, LPRECT lprcBounds);
#endif // SHARED_HANDLERS

// Implementacja
public:
	virtual ~CAPLSNDoc();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:
	static void WriteANSI(CFile& file, const CString& str);
	
// Wygenerowano funkcje mapy komunikatów
protected:
	DECLARE_MESSAGE_MAP()

#ifdef SHARED_HANDLERS
	// Funkcja pomocnicza, która ustawia zawartość wyszukiwania dla procedury obsługi wyszukiwania
	void SetSearchContent(const CString& value);
#endif // SHARED_HANDLERS
public:
};
