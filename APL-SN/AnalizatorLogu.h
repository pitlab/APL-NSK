#include <vector>
#include "komunikacja/polecenia_komunikacyjne.h"
#include <string>
#pragma once



class CAnalizatorLogu
{
public:
	CAnalizatorLogu();
	~CAnalizatorLogu();

	struct stZmiennaLogu_t 
	{
		uint16_t sIndeksZmiennej;
		CString strNazwaZmiennej;
		std::vector <float> vfWartosci;
		float fMin;		//minimalna wartoœæ zmiennej
		float fMax;		//maksymalna...
	} ;

	
	uint8_t Analizuj(uint8_t * chBufor, UINT nRozmiar, std::vector<stZmiennaLogu_t> &vLogu);
	void ZamienPrzecinekNaKropke(char* cZmienna, uint16_t sRozmiar);

private:
	BOOL m_bAnalizaNaglowka;
	uint16_t m_sIndeksZmiennejLogu;
	uint8_t m_chZmienna[DLUGOSC_NAZWY] = {0,0};
	uint8_t m_chIndeksNazwy = 0;
	uint16_t m_sIndeksZmiennej = 0;
};


