#pragma once

#define ON_ACCEPT	1
#define ON_CONNECT	2
#define ON_RECEIVE	3
#define ON_SEND		4
#define ON_CLOSE	5
#include <queue>
#include "polecenia_komunikacyjne.h"
#include "../sys_def_wspolny.h"
#include <vector>

struct BinaryFrame
{
	BinaryFrame(int _frameNo, unsigned char _command, unsigned char _time, const void* _pData, size_t _dataLen) :
		frameNo(_frameNo), command(_command), time(_time), data(_dataLen)
	{
		memcpy(&data[0], _pData, _dataLen);
	}

	int					frameNo;	///< Kolejny numer ramki
	unsigned char		command;	///< Komenda
	unsigned char		time;		///< Znacznik czasu ramki
	std::vector< unsigned char > data;		///< Binarne dane ramki
};

struct stRamka_t
{
	uint8_t cPolecenie = 0;
	uint8_t cZnakCzasu = 0;
	uint8_t cRozmiar = 0;
	uint8_t cAdrNadawcy = 0;
	std::vector <uint8_t> vcDane;
};


struct stTelemetria_t
{
	uint8_t cSubSekunda = 0;		//1/256 czêœæ sekundy z RTC w APL
	CTime tCzas;					//Czas odbioru w NSK
	//uint8_t chAdres;
	float fDane[LICZBA_ZMIENNYCH_TELEMETRYCZNYCH] = {0};
};


struct stSzybkaRamkaFFT_t
{
	std::vector <float> vfAkcelX;
	std::vector <float> vfAkcelY;
	std::vector <float> vfAkcelZ;
	std::vector <float> vfZyroX;
	std::vector <float> vfZyroY;
	std::vector <float> vfZyroZ;
};