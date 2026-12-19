#pragma once
#include <afxwin.h>
#include <vector>
#include <string>


#define fff								(1 / 298.257222101)
#define POLOS_WIELKA_ELIPSOIDY_GRS80	6378137.0	//we wzorach to a [m]

#define MIMOSROD_GRS80_E2	0.00669438002290	//kwadrat mimoœrodu elipsy GRS80
#define MIMOSROD_GRS80_E4	0.00004481472389	//mimoœród elipsy GRS80 do potêgi 4
#define MIMOSROD_GRS80_E6	0.00000030000679	//mimoœród elipsy GRS80 do potêgi 6
#define MIMOSROD_GRS80_E8	0.00000000200836	//mimoœród elipsy GRS80 do potêgi 8
#define MIMOSROD_GRS80_EP2	(MIMOSROD_GRS80_E2 / (1.0 - MIMOSROD_GRS80_E2))	//kwadrat drugiego mimoœrodu elipsy GRS80

//wspó³czynniki do obliczenia d³ugoœci ³uku po³udnika
#define WSP_A0 	(1.0 - (MIMOSROD_GRS80_E2 / 4) - (3 * MIMOSROD_GRS80_E4 / 64) - (5*  MIMOSROD_GRS80_E6 / 256) - (175 * MIMOSROD_GRS80_E8 / 16384))
#define WSP_A2	(3.0 / 8.0 * (MIMOSROD_GRS80_E2 + MIMOSROD_GRS80_E4 / 4 + 15 * MIMOSROD_GRS80_E6 / 128 - 455 * MIMOSROD_GRS80_E8 / 4096))
#define WSP_A4	(15.0 / 256.0 * (MIMOSROD_GRS80_E4 + 3 * MIMOSROD_GRS80_E6 / 4 + 35 * MIMOSROD_GRS80_E8 / 64))
#define WSP_A6	(35.0 / 3072.0 * (MIMOSROD_GRS80_E6 - 5 * MIMOSROD_GRS80_E8 / 4))
#define WSP_A8	(315 * MIMOSROD_GRS80_E8 / 131072)

#define SZEROKOSC_STREFY_PL2000	3.0f
#define SKALA_ODWZOROWANIA_M0	0.999923

#define ROZMIAR_BUFORA_ANALIZY	10
#define ROZMIAR_BUFORA_ODCZYTU_MAPY		1024

//typy parametrów
#define TPAR_NCOLS	1
#define TPAR_NROWS	2
#define TPAR_XLCEN	3
#define TPAR_YLCEN	4
#define TPAR_CSIZE	5
#define TPAR_NDATA	6

class CMapaWysokosciowaDoc :     public CDocument
{
    DECLARE_DYNCREATE(CMapaWysokosciowaDoc)

public:
	//struktura zawartosci mapy numerycznej
	struct stNumerycznyModelTerenu_t
	{
		int nWierszy;
		int nKolumn;
		double dSrodekX;
		double dSrodekY;
		float fRozmiar;
		float fNodata;			//wartoœæ oznaczajaca niewa¿ne dane
		float fWysMin;			//minimum potrzebne do znalezienia skali kolorowania
		float fWysMax;			//maksimum
		std::vector <float> vfWysokoœæ;
	};

	//struktura do dekodowania nazwy mapy
	struct stGodloNMT_t
	{
		uint8_t cPasLit;		//najstarsza czêœæ nazwy: M
		uint8_t cPasNum;		//najstarsza czêœæ nazwy: 34
		uint16_t sArkusz100k;	//arkusz w podzia³ce 1:100000
		uint8_t cArkusz50k;		//wielka litera ABCD oznaczaj¹ca æwiartkê arkusza 100k
		uint8_t cArkusz25k;		//ma³a litera abcd oznaczaj¹ca æwiartkê arkusza 50k
		uint8_t cArkusz12k;		//cyfra 1234 oznaczaj¹ca æwiartkê arkusza 25k
		uint8_t cArkusz6k;		//cyfra 1234 oznaczaj¹ca æwiartkê arkusza 12k
	};


    CMapaWysokosciowaDoc();
    virtual ~CMapaWysokosciowaDoc();

    virtual BOOL OnNewDocument();
	void Serialize(CArchive& ar);
    stNumerycznyModelTerenu_t m_stNMT;
	uint8_t m_cZmienna[ROZMIAR_BUFORA_ANALIZY];
	uint8_t m_cIndeksZmiennej;
	uint8_t m_cTypParametru;
	BOOL m_bAnalizaNaglowka;
	BOOL m_bPierwszeWa¿neDane = TRUE;
	uint16_t m_sIndeksX, m_sIndeksY;	//indeksy punktów terenu

	uint8_t Analizuj(uint8_t* chBufor, UINT nRozmiar, stNumerycznyModelTerenu_t* stNMT);
	uint8_t ZnajdŸS¹siada(stGodloNMT_t* stGod³o, int8_t cdX, int8_t cdY, std::string* strNazwa);
	uint8_t PobierzS¹siedni¹LiczbêGod³a(uint8_t cLiczba, int8_t cdX, int8_t cdY);
	uint8_t PobierzS¹siedni¹LiterêGod³a(uint8_t cLitera, int8_t cdX, int8_t cdY);
	uint8_t ZamieñGNSSnaPL2000d(double dDlugoscGeo, double dSzerokoscGeo, double *dXPó³n, double *dXWsch);
};

