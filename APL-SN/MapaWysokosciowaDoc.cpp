#include "pch.h"
#include "MapaWysokosciowaDoc.h"
#include "KodyBledow.h"
#include "sys_def_wspolny.h"


/*
Nazwa mapy np. M-34-101-A-a-2-1 sk³ada siê z kilku pól, których znaczenie jest nastepujace:
M-34 najwiêkszy arkusz podzia³owy o skali ? Narozniki maj¹ wspó³rzêdne 52°N, 18°E - 48°N, 24°E
101 - arkusz w skali 1:100000, sk³ada siê z 12 wierszy
A - cztery s¹siednie obszary: w górnym wierszu A i B, w dolnym C i D
a - cztery s¹siednie obszary: w górnym wierszu a i b, w dolnym c i d
2 - cztery s¹siednie obszary: w górnym wierszu 1 i 2, w dolnym 3 i 4
1 - cztery s¹siednie obszary o podzia³ce 1:10000: w górnym wierszu 1 i 2, w dolnym 3 i 4
patrz: https://pl.wikipedia.org/wiki/Uk%C5%82ad_wsp%C3%B3%C5%82rz%C4%99dnych_2000
*/
IMPLEMENT_DYNCREATE(CMapaWysokosciowaDoc, CDocument)

CMapaWysokosciowaDoc::CMapaWysokosciowaDoc()
{
}

CMapaWysokosciowaDoc::~CMapaWysokosciowaDoc()
{
}

BOOL CMapaWysokosciowaDoc::OnNewDocument()
{
    if (!CDocument::OnNewDocument())
        return FALSE;

    return TRUE;
}



// Serializacja klasy CMapaWysokosciowaDoc

void CMapaWysokosciowaDoc::Serialize(CArchive& ar)
{
	CFile file;
	CHAR szBuf[ROZMIAR_BUFORA_ODCZYTU_MAPY];
	uint8_t chRead[ROZMIAR_BUFORA_ODCZYTU_MAPY];
	CString string, strNazwaPliku;
	CFileException ex;
	UINT nOdczytano;
	for (int n = 0; n < ROZMIAR_BUFORA_ODCZYTU_MAPY; n++)
		szBuf[n] = n;

	if (ar.IsStoring())
	{
		// TODO: W tym miejscu dodaj kod przechowywania
		if (file.Open(_T("CArchive__test__file.txt"), CFile::modeCreate | CFile::modeWrite))
		{
			CArchive ar(&file, CArchive::store, ROZMIAR_BUFORA_ODCZYTU_MAPY, szBuf);
			// Write a string to the archive.
			ar.WriteString(_T("My string."));
			if (ar.m_pDocument != NULL)
				ar.m_pDocument->Serialize(ar);
			// Flush all of the data to the file.
			ar.Flush();
			ar.Close();
		}
	}
	else
	{
		if (file.Open(ar.m_strFileName, CFile::modeRead | CFile::shareDenyWrite, &ex))
		{
			//obs³uga odczytu pliku mapy
			m_bAnalizaNaglowka = TRUE;
			m_bPierwszeWa¿neDane = TRUE;
			m_cIndeksZmiennej = 0;
			CArchive ar(&file, CArchive::load, ROZMIAR_BUFORA_ODCZYTU_MAPY, szBuf);
			//if (strNazwaPliku.Find(_T("asc"), 0) > 0)
			do {
				nOdczytano = ar.Read(chRead, ROZMIAR_BUFORA_ODCZYTU_MAPY);
				Analizuj(chRead, nOdczytano, &m_stNMT);
			} while (nOdczytano);
			ar.Close();
			UpdateAllViews(NULL);
		}
	}
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Analizuje otwart¹ mapê, wyciaga z niej dane i pakuje do struktury stNumerycznyModelTerenu_t
// Parametry:
//  *chBufor - wskaŸnik na mapê
//  nRozmiar - rozmiar do analizy
//  stNMT - struktura mapy
// zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CMapaWysokosciowaDoc::Analizuj(uint8_t* cBufor, UINT nRozmiar, stNumerycznyModelTerenu_t* stNMT)
{
	uint8_t cB³¹d = ERR_OK;
	float fWysokoœæ;


	for (UINT n = 0; n < nRozmiar; n++)
	{
		if (m_bAnalizaNaglowka)
		{
			if (cBufor[n] == ' ')	//czy przerwa miêdzy opisem a wartosci¹ parametru
			{
				//okreœl rodzaj parametru
				if (cBufor[n - 1] == 's')	//parametry ncols i nrows
				{
					if (cBufor[n - 4] == 'c')	//parametr ncols
						m_cTypParametru = TPAR_NCOLS;
					else
						if (cBufor[n - 4] == 'r')	//parametr nrows
							m_cTypParametru = TPAR_NROWS;
				}
				else
					if (cBufor[n - 1] == 'r')	//parametry xllcenter i yllcenter
					{
						if (cBufor[n - 9] == 'x')	//parametr xllcenter
							m_cTypParametru = TPAR_XLCEN;
						else
							if (cBufor[n - 9] == 'y')	//parametr yllcenter
								m_cTypParametru = TPAR_YLCEN;
					}
					else
						if (cBufor[n - 1] == 'e')	//parametry cellsize i nodata_value
						{
							if (cBufor[n - 2] == 'z')	//parametr cellsize
								m_cTypParametru = TPAR_CSIZE;
							else
								if (cBufor[n - 2] == 'u')	//parametr nodata_value
									m_cTypParametru = TPAR_NDATA;
						}
				m_cIndeksZmiennej = 0;
			}
			else
				if (cBufor[n] == '\n')	//czy koniec wiersza oznaczajacy koniec wartoœci parametru
				{
					//dekoduj wartoœæ parametru
					switch (m_cTypParametru)
					{
					case TPAR_NCOLS:	stNMT->nKolumn = atoi((const char*)m_cZmienna);	break;
					case TPAR_NROWS:	stNMT->nWierszy = atoi((const char*)m_cZmienna);	break;
					case TPAR_XLCEN:	stNMT->dSrodekX = atof((const char*)m_cZmienna);	break;
					case TPAR_YLCEN:	stNMT->dSrodekY = atof((const char*)m_cZmienna);	break;
					case TPAR_CSIZE:	stNMT->fRozmiar = (float)atof((const char*)m_cZmienna);	break;
					case TPAR_NDATA:	stNMT->fNodata = (float)atof((const char*)m_cZmienna);
						m_bAnalizaNaglowka = FALSE;
						m_cIndeksZmiennej = 0;
						for (int x = 0; n < ROZMIAR_BUFORA_ANALIZY; x++)	//wyczyœæ bufor
							m_cZmienna[x] = 0;
						break;	//mamy ju¿ zdekodowany ca³y nag³ówek, przechodzimy do analizy danych
					default: return ERR_ZLE_DANE;
					}
				}
				else
				{
					//pobieraj tekst do stringu sk¹d bêdzie dekodowana wartoœæ
					if (m_cIndeksZmiennej < ROZMIAR_BUFORA_ANALIZY)
					{
						m_cZmienna[m_cIndeksZmiennej] = cBufor[n];
						m_cIndeksZmiennej++;
					}
				}
		}
		else
		{
			//analiza treœci kafelka mapy
			if (((cBufor[n] == ' ') || (cBufor[n] == '\n')) && (m_cZmienna[0]))
			{
				fWysokoœæ = (float)atof((const char*)m_cZmienna);
				stNMT->vfWysokoœæ.push_back(fWysokoœæ);
				if (fWysokoœæ != stNMT->fNodata)
				{
					if (m_bPierwszeWa¿neDane)
					{
						//inicjuj ekstrema pierwszymi danymi
						stNMT->fWysMin = fWysokoœæ;
						stNMT->fWysMax = fWysokoœæ;
						m_bPierwszeWa¿neDane = FALSE;
					}
					else
					{
						//szukaj kolejnych ekstremów
						if (fWysokoœæ < stNMT->fWysMin)
							stNMT->fWysMin = fWysokoœæ;
						else
							if (fWysokoœæ > stNMT->fWysMax)
								stNMT->fWysMax = fWysokoœæ;
					}
				}
				for (int x = 0; x < m_cIndeksZmiennej; x++)	//wyczyœæ bufor
					m_cZmienna[x] = 0;
				//m_cZmienna[0] = 0;
				m_cIndeksZmiennej = 0;
			}
			else
			{
				if (m_cIndeksZmiennej < ROZMIAR_BUFORA_ANALIZY)
				{
					m_cZmienna[m_cIndeksZmiennej] = cBufor[n];
					m_cIndeksZmiennej++;
				}
			}

		}
	}
	return cB³¹d;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Funkcja znajduje nazwê s¹siedniego kafelka mapy
// Parametry:
//  *stGodlo - wskaŸnik na strukturê zawierajac¹ elementy god³a mapy
//  cdX, cdY - przesuniêcie +-1  wzglêdem bie¿¹cego kafelka mapy
//  *strNazwa - wskaŸnik na nazwê pliku mapy do pobrania
// zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CMapaWysokosciowaDoc::ZnajdŸS¹siada(stGodloNMT_t* stGod³o, int8_t cdX, int8_t cdY, std::string* strNazwa)
{
	uint8_t cB³¹d = ERR_OK;
	stGodloNMT_t stNoweGod³o;

	//Tworzenie nazwy zaczynam od koñca
	stGod³o->cArkusz6k += cdX + cdY;
	while (stGod³o->cArkusz6k > 4)
	{
		stGod³o->cArkusz6k -= 2;
	}
	stNoweGod³o.cArkusz6k;

	return cB³¹d;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Funkcja znajduje s¹siedni element liczybowy god³a odpowiadajacy skalom 6k i 12k
// Parametry:
//  cLiczba - indeks liczbowy dopowiadajacy skalom 6k i 12k god³a
//  cdX, cdY - przesuniêcie +-1  wzglêdem bie¿¹cej skali mapy
// zwraca: indeks liczbowy s¹siada
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CMapaWysokosciowaDoc::PobierzS¹siedni¹LiczbêGod³a(uint8_t cLiczba, int8_t cdX, int8_t cdY)
{
	uint8_t cS¹siedniaLiczba;

	//przesuniecie w X, czyli w osi pó³noc-po³udnie, oœ Y w normalnym uk³¹dzie kartezjañskim
	if (cdX)
	{
		switch (cLiczba)
		{
		case 1: cS¹siedniaLiczba = 3;	break;
		case 2: cS¹siedniaLiczba = 4;	break;
		case 3: cS¹siedniaLiczba = 1;	break;
		case 4: cS¹siedniaLiczba = 2;	break;
		default:	 cS¹siedniaLiczba = 0;	break;	//zwróæ zerow¹ wartoœæ jako b³¹d, gdy podano niew³aœciwy indeks
		}
	}
	else
		cS¹siedniaLiczba = cLiczba;

	//przesuniecie w Y, czyli w osi wschód-Zachód, oœ X w normalnym uk³¹dzie kartezjañskim
	if (cdY)
	{
		switch (cS¹siedniaLiczba)
		{
		case 1: cS¹siedniaLiczba = 2;	break;
		case 2: cS¹siedniaLiczba = 1;	break;
		case 3: cS¹siedniaLiczba = 4;	break;
		case 4: cS¹siedniaLiczba = 3;	break;
		default:	 cS¹siedniaLiczba = 0;	break;	//zwróæ zerow¹ wartoœæ jako b³¹d, gdy podano niew³aœciwy indeks
		}
	}
	return cS¹siedniaLiczba;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Funkcja znajduje s¹siedni element literowy god³a odpowiadajacy skalom 25k i 50k
// Parametry:
//  cLiczba - indeks literowy dopowiadajacy skalom 25k i 50k god³a
//  cdX, cdY - przesuniêcie +-1  wzglêdem bie¿¹cej skali mapy
// zwraca: indeks literowy s¹siada
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CMapaWysokosciowaDoc::PobierzS¹siedni¹LiterêGod³a(uint8_t cLitera, int8_t cdX, int8_t cdY)
{
	uint8_t cS¹siedniaLitera;

	//przesuniecie w X, czyli w osi pó³noc-po³udnie, oœ Y w normalnym uk³¹dzie kartezjañskim
	if (cdX)
	{
		switch (cLitera)
		{
		case 1: cS¹siedniaLitera = 3;	break;
		case 2: cS¹siedniaLitera = 4;	break;
		case 3: cS¹siedniaLitera = 1;	break;
		case 4: cS¹siedniaLitera = 2;	break;
		default:	 cS¹siedniaLitera = 0;	break;	//zwróæ zerow¹ wartoœæ jako b³¹d, gdy podano niew³aœciwy indeks
		}
	}
	else
		cS¹siedniaLitera = cLitera;

	//przesuniecie w Y, czyli w osi wschód-Zachód, oœ X w normalnym uk³¹dzie kartezjañskim
	if (cdY)
	{
		switch (cS¹siedniaLitera)
		{
		case 1: cS¹siedniaLitera = 2;	break;
		case 2: cS¹siedniaLitera = 1;	break;
		case 3: cS¹siedniaLitera = 4;	break;
		case 4: cS¹siedniaLitera = 3;	break;
		default:	 cS¹siedniaLitera = 0;	break;	//zwróæ zerow¹ wartoœæ jako b³¹d, gdy podano niew³aœciwy indeks
		}
	}
	return cS¹siedniaLitera;
}


///////////////////////////////////////////////////////////////////////////////////////////////////
// Konwersja zw wspó³rzêdnych elipsoidalnych GNSS na wspó³rzedne p³askie PL-2000
// Parametry:
//  dDlugoscGeo, dSzerokoscGeo - wspó³rzêdna z GNSS
//  dXPó³n, dXWsch - wspó³rzêdne PL-2000
// zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CMapaWysokosciowaDoc::ZamieñGNSSnaPL2000d(double dDlugoscGeo, double dSzerokoscGeo, double* dXPó³n, double* dYWsch)
{
	uint8_t cB³¹d = ERR_OK;
	uint8_t cNumerStrefy;	//w Polsce znajduj¹ siê 4 strefy o szerokoœci 3°: 5 dla 15°, 6 dla 18°, 7 dla 21° i 8 dla 24°
	double dRó¿nicaSzerokoœciL;	//ró¿nica szerokosci geograficznej od szerokosci strefy
	double dD³ugoœæLukuPo³udnika;
	double dPromieñKrzywiznyElipsoidyN;
	double dTanFi = tan(dDlugoscGeo);
	double dTanFi2 = pow(dTanFi, 2);
	double dTanFi4 = pow(dTanFi, 4);
	double dSinFi = sin(dDlugoscGeo);
	double dCosFi = cos(dDlugoscGeo);
	double dCosFi3 = pow(dCosFi, 3);
	double dCosFi5 = pow(dCosFi, 5);
	double dCosFi7 = pow(dCosFi, 7);
	double dEtaKwadrat = MIMOSROD_GRS80_EP2 * pow(dCosFi, 2);

	//wybierz strefê. Przelicz szerokoœæ na stopnie i podziel przez szerokoœæ strefy
	cNumerStrefy = (uint8_t)(dSzerokoscGeo * RAD2DEG / SZEROKOSC_STREFY_PL2000);
	dRó¿nicaSzerokoœciL = dSzerokoscGeo - (cNumerStrefy * SZEROKOSC_STREFY_PL2000 * DEG2RAD);	//wynik w radianach

	dD³ugoœæLukuPo³udnika = POLOS_WIELKA_ELIPSOIDY_GRS80 * (WSP_A0 * dDlugoscGeo - WSP_A2 * sin(2 * dDlugoscGeo) + WSP_A4 * sin(4 * dDlugoscGeo) - WSP_A6 * sin(6 * dDlugoscGeo) + WSP_A8 * sin(8 * dDlugoscGeo));
	dPromieñKrzywiznyElipsoidyN = POLOS_WIELKA_ELIPSOIDY_GRS80 / sqrt(1 - MIMOSROD_GRS80_E2 * pow(sin(dDlugoscGeo), 2));

	//obliczenie surowych wspó³rzêdnych X i Y
	double dX = dD³ugoœæLukuPo³udnika + (dPromieñKrzywiznyElipsoidyN * dSinFi * dCosFi / 2) * pow(dRó¿nicaSzerokoœciL, 2) + (dPromieñKrzywiznyElipsoidyN * dSinFi * dCosFi3 / 24) *
		(5.0 - dTanFi2 + 9 * dEtaKwadrat + 4 * pow(dEtaKwadrat, 2)) * pow(dRó¿nicaSzerokoœciL, 4) +
		dPromieñKrzywiznyElipsoidyN * dSinFi * dCosFi5 / 720 * (61.0 - 58 * dTanFi2 + dTanFi4 + 270 * dEtaKwadrat - 330 * dTanFi2 * dEtaKwadrat) * pow(dRó¿nicaSzerokoœciL, 6);

	double dY = dPromieñKrzywiznyElipsoidyN * dRó¿nicaSzerokoœciL * dCosFi + dPromieñKrzywiznyElipsoidyN * dCosFi3 / 6 * (1.0 - dTanFi2 + dEtaKwadrat) * pow(dRó¿nicaSzerokoœciL, 3) +
		dPromieñKrzywiznyElipsoidyN * dCosFi5 / 120 * (5.0 - 18 * dTanFi2 + dTanFi4 + 14 * dEtaKwadrat - 58 * dTanFi2 * dEtaKwadrat) * pow(dRó¿nicaSzerokoœciL, 5) +
		dPromieñKrzywiznyElipsoidyN * dCosFi7 / 5040 * (61.0 - 479 * dTanFi2 + 179 * dTanFi4 - pow(dTanFi, 6)) * pow(dRó¿nicaSzerokoœciL, 7);

	//finalne wspó³rzêdne X i Y uk³adu PL-2000
	*dXPó³n = SKALA_ODWZOROWANIA_M0 * dX;
	*dYWsch = SKALA_ODWZOROWANIA_M0 * dY;
	return cB³¹d;
}