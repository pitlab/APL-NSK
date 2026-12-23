#include "pch.h"
#include "Protokol.h"
#include "../KodyBledow.h"
#include "../multithreading.h"
#include <chrono>
#include <thread>
#include "../sys_def_wspolny.h"
#include <assert.h>

/*Struktura ramki komunikacyjnej
0xAA - Nag³ówek.Strumieñ danych wejœciowych analizujemy pod k¹tem obecnoœci preambu³y.
ADRES ODBIORCY - 0x00 stacja naziemna, 0xFF broadcast, pozosta³e to numery BSP w roju.Podczas odbioru w tym miejscu przestajemy analizowaæ je¿eli ramka nas nie dotyczy.Od tego miejsca mo¿e zaczynaæ siê szyfrowanie
ADERS NADAWCY - aby mo¿na by³o zidentyfikowaæ od kogo pochodzi ramka
TIMESTAMP - licznik setnych czêœci sekundy po to aby mo¿na by³o posk³adaæ we w³aœciwej kolejnoœci dane przesy³ane w wielu ramkach
POLECENIE - kod polecenia do wykonania. 
ROZMIAR - liczba bajtów danych ramki
DANE - opcjonalne dane
CRC16 - suma kontrolna ramki od nag³ówka do CRC16. M³odszy przodem


Ramki wystêpuj¹ w dwu typach identyfikowanych najstarszym bitem pola POLECENIE: 
- Standardowa ramka wymaga odpowiedzi potwierdzajacej wys³ania
- Ramka telemetryczna nie wymaga odpowiedzi, podobnie jak broadcast
*/


//inicjuj zmienne statyczny u¿ywane w¹tkach odbiorczych
HANDLE			CProtokol::m_hZdarzenieRamkaPolecenGotowa = NULL;
HANDLE			CProtokol::m_hZdarzenieRamkaTelemetriiGotowa = NULL;
HANDLE			CProtokol::m_hZdarzenieRamkaFFTGotowa = NULL;
CGniazdoSieci	CProtokol::m_cGniazdoSluchajace;
CGniazdoSieci	CProtokol::m_cGniazdoPolaczenia;
BOOL			CProtokol::m_bKoniecWatkuUart = FALSE;
BOOL			CProtokol::m_bKoniecWatkuEth = FALSE;
BOOL			CProtokol::m_bPolaczonoEth = FALSE;
CRITICAL_SECTION CProtokol::m_SekcjaKrytycznaPolecen;		//Sekcja chroni¹ca dostêp do wektora danych poleceñ
CRITICAL_SECTION CProtokol::m_SekcjaKrytycznaTelemetrii;
CRITICAL_SECTION CProtokol::m_SekcjaKrytycznaFFT;
std::vector <stRamka_t> CProtokol::m_vRamkaPolecenia;
std::vector <stTelemetria_t> CProtokol::m_vDaneTelemetryczne;
int				CProtokol::m_LicznikInstancji = 0;

CProtokol::CProtokol() 
	: m_iLecznikWejRamekTelemetrii(0)
	, m_iLecznikWejRamekZwyklych(0)
	, m_chStanProtokolu(0)
	, m_iOdebranoETH(0)
	, m_bWyslanoETH(FALSE)
	, m_chAdresOdbiorcy(0)
	, m_chAdresNadawcy(0)
	, m_chIloscDanychRamki(0)
	, m_chOdbieranyBajt(0)
	, m_chPolecenie(0)
	, m_chZnakCzasu(0)
	, m_sCRC16(0)
	, m_chTypPortu(0)
	, m_chDaneWy{0}
	, m_chBuforOdbiorczyETH{0}
	, m_wskaznikInstancji(0)
{
	m_wskaznikInstancji = m_LicznikInstancji++;
	InitializeCriticalSection(&m_SekcjaKrytycznaPolecen);
	InitializeCriticalSection(&m_SekcjaKrytycznaTelemetrii);
	InitializeCriticalSection(&m_SekcjaKrytycznaFFT);
	m_hZdarzenieRamkaPolecenGotowa = CreateEvent(NULL, false, false, _T("RamkaPol")); // auto-reset event, non-signalled state
	m_hZdarzenieRamkaTelemetriiGotowa = CreateEvent(NULL, false, false, _T("RamkaTel")); // auto-reset event, non-signalled state
	m_hZdarzenieRamkaFFTGotowa = CreateEvent(NULL, false, false, _T("RamkaFFT")); // auto-reset event, non-signalled state
	
}


CProtokol::~CProtokol()
{
	//roz³acz wszystko co jest po³¹czone
	for (int n = 0; n < LICZBA_TYPOW_PORTOW; n++)
		ZamknijPort(UART + n);


	m_wskaznikInstancji = --m_wskaznikInstancji;
	if (m_hZdarzenieRamkaPolecenGotowa)
	{
		CloseHandle(m_hZdarzenieRamkaPolecenGotowa);
		m_hZdarzenieRamkaPolecenGotowa = NULL;
	}
	if (m_hZdarzenieRamkaTelemetriiGotowa)
	{
		CloseHandle(m_hZdarzenieRamkaTelemetriiGotowa);
		m_hZdarzenieRamkaTelemetriiGotowa = NULL;
	}
	if (m_hZdarzenieRamkaFFTGotowa)
	{
		CloseHandle(m_hZdarzenieRamkaFFTGotowa);
		m_hZdarzenieRamkaFFTGotowa = NULL;
	}
	
	DeleteCriticalSection(&m_SekcjaKrytycznaPolecen);
	DeleteCriticalSection(&m_SekcjaKrytycznaTelemetrii);
	DeleteCriticalSection(&m_SekcjaKrytycznaFFT);	
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// £¹czy siê z portem komunikacyjnym o podanych parametrach
// [we] chTypPortu - okreœla rodzaj portu komunikacyjnego [UART, Ethernet, USB]
// [we] nNumerPortu - identyfikator portu [nr COM dla UART, gniazdo dla ethernet]
// [we] nPredkosc - prêdkoœæ transmisji dla UART
// [we] pWnd - wskaŸnik na widok obiektu wywo³uj¹cego
// zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::PolaczPort(uint8_t chTypPortu, int nNumerPortu, int nPredkosc, CString strAdres, CView* pWnd)
{
	uint8_t chErr = ERR_CANT_CONNECT;
	DWORD dwErr;
	CString strSprawdzanyAdres;

	switch (chTypPortu)
	{
	case UART:
		chErr = getPortSzeregowy().Connect(nNumerPortu, nPredkosc);
		if (chErr == ERR_OK)
		{
			pWskWatkuSluchajacegoUart = AfxBeginThread((AFX_THREADPROC)WatekSluchajPortuCom, (LPVOID)pWnd, THREAD_PRIORITY_ABOVE_NORMAL, 0, 0, NULL);
			m_chTypPortu = UART;
		}
		break;

	case ETHS:	//ethernet jako serwer
		m_cGniazdoSluchajace.UstawRodzica(pWnd);
		m_cGniazdoPolaczenia.UstawRodzica(pWnd);		//jest potrzebne do uruchomienia accept
		if (m_cGniazdoSluchajace.Create(nNumerPortu, SOCK_STREAM, FD_READ | FD_WRITE | FD_ACCEPT | FD_CLOSE, strAdres))
		{
			chErr = ERR_OK;
		}
		else
		{
			chErr = ERR_CANT_CONNECT;
			dwErr = GetLastError();
		}

		if (m_cGniazdoSluchajace.Listen())
		{
			m_chTypPortu = ETHS;
			pWskWatkuSluchajacegoEth = AfxBeginThread(WatekSluchajPortuEth, (LPVOID)pWnd, THREAD_PRIORITY_ABOVE_NORMAL, 0, 0, NULL);
			chErr = ERR_OK;
		}
		else
		{
			chErr = ERR_CANT_CONNECT;
			dwErr = GetLastError();
		}
		break;

	case ETHK:	//ethernet jako klient
		m_cGniazdoPolaczenia.UstawRodzica(pWnd);
		{
			if (m_cGniazdoPolaczenia.Create())
			{
				m_chTypPortu = ETHK;
				chErr = ERR_OK;
			}
			else
			{
				chErr = ERR_CANT_CONNECT;
				dwErr = GetLastError();
			}
		}

		if (m_cGniazdoPolaczenia.Connect(strAdres, nNumerPortu))
		{
			chErr = ERR_OK;
			dwErr = GetLastError();		
			
		}
		else
		{
			dwErr = GetLastError();
		}

		pWskWatkuSluchajacegoEth = AfxBeginThread((AFX_THREADPROC)WatekSluchajPortuEth, (LPVOID)pWnd, THREAD_PRIORITY_ABOVE_NORMAL, 0, 0, NULL);
		//int nErr = WaitForSingleObject(m_hZdarzenieNawiazanoPolaczenieETH, 5000);
		/*dwErr = WaitForSingleObject(CGniazdoSieci::m_hZdarzeniePolaczonoEth[0], 5000);
		if (dwErr == WAIT_TIMEOUT)
			chErr = ERR_CANT_CONNECT;*/
		break;

	default: chErr = ERR_ZLY_TYP_PORTU;	break;
	}
	return chErr;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Odbiera dane na aktywnym interfejsie
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::OdbierzDane()
{
	uint8_t chErr = ERR_OK;
	return chErr;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Generuje potwierdzenie nawi¹zania po³¹czenia przez ethernet. Jest wywo³ywane z okna w³aœciciela
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void CProtokol::AkceptujPolaczenieETH(void)
{
	m_cGniazdoSluchajace.Accept(m_cGniazdoPolaczenia);
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Zwraca stan po³¹czenia przez ethernet
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
BOOL CProtokol::CzyPolaczonoEth()
{ 
	BOOL bPasywne, bAktywne;
	bPasywne = m_cGniazdoSluchajace.CzyPolaczonoEth();
	bAktywne = m_cGniazdoPolaczenia.CzyPolaczonoEth();
	if (!bPasywne && bAktywne)
		m_bPolaczonoEth = TRUE;
	else
	if (bPasywne && !bAktywne)
		m_bPolaczonoEth = FALSE;

	return m_bPolaczonoEth; 
}


///////////////////////////////////////////////////////////////////////////////////////////////////
// Generuje potwierdzenie odebrania danych przez ethernet. Jest wywo³ywane z okna w³aœciciela
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void CProtokol::OdbierzDaneETH()
{

}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Generuje potwierdzenie wys³ania danych przez ethernet. Jest wywo³ywane z okna w³aœciciela
// zwraca: nic
///////////////////////////////////////////////////////////////////////////////////////////////////
void CProtokol::WyslanoDaneETH(void)
{
	m_bWyslanoETH = TRUE;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Roz³¹cza siê z portem
// [we] nTypPortu - typ zamykanego portu
// zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::ZamknijPort(uint8_t cTypPortu)
{
	uint8_t cErr = ERR_OK;
	uint8_t cZnacznikCzasu = (uint8_t)(clock() * 100 / CLOCKS_PER_SEC);	//czas w "tickach" setnych sekund;
	
	switch(cTypPortu)
	{
	case UART:	
		uint8_t cDaneWy;
		uint8_t cRamka[ROZMIAR_RAMKI_UART];
		
		using namespace std::this_thread; // sleep_for, sleep_until
		using namespace std::chrono; // nanoseconds, system_clock, seconds
		cErr = PrzygotujRamke(ADRES_BROADCAST, ADRES_STACJI, cZnacznikCzasu, PK_ZAMKNIJ_POLACZENIE, &cDaneWy, 0, cRamka);
		if (cErr == ERR_OK)
			cErr = WyslijRamke(m_chTypPortu, cRamka, ROZM_CIALA_RAMKI);
		
		sleep_for(microseconds(1500));	//czekaj a¿ ramka zostanie wys³ana, dopiero potem roz³acz port. Do wys³ania jest 80 bitów. Przy 57600 zajmie to 1388us
		cErr = getPortSzeregowy().Disconnect();
		m_bKoniecWatkuUart = TRUE;
		WaitForSingleObject(pWskWatkuSluchajacegoUart, INFINITE);
		break;

	case ETHS:	
		if (m_cGniazdoSluchajace.m_bPolaczone)
			m_cGniazdoSluchajace.Close();	
		break;

	case ETHK:
		if (m_cGniazdoPolaczenia.m_bPolaczone)
			m_cGniazdoPolaczenia.Close();
		m_bPolaczonoEth = FALSE;
		m_bKoniecWatkuEth = TRUE;
		WaitForSingleObject(pWskWatkuSluchajacegoEth, INFINITE);
		break;

	default: cErr = ERR_ZLY_TYP_PORTU;	break;
	}
	return cErr;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Wywo³uje w¹tek s³uchaj¹cy portu komunikacyjnego
// [we] pParam - typ zamykanego portu
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
UINT CProtokol::WatekSluchajPortuCom(LPVOID pParam)
{
	m_bKoniecWatkuUart = FALSE;
	return reinterpret_cast<CProtokol*>(pParam)->WlasciwyWatekSluchajPortuCom();
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Wywo³uje w¹tek s³uchaj¹cy portu komunikacyjnego
// [we] pParam - typ zamykanego portu
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
UINT CProtokol::WatekSluchajPortuEth(LPVOID pParam)
{
	m_bKoniecWatkuEth = FALSE;
	return reinterpret_cast<CProtokol*>(pParam)->WlasciwyWatekSluchajPortuEth();
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// W¹tek s³uchaj¹cy portu Com
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::WlasciwyWatekSluchajPortuCom()
{
	unsigned int iOdczytano;
	uint8_t cErr = ERR_OK;
	uint8_t chBuforOdb[ROZMIAR_RAMKI_UART];

	
	if (!getPortSzeregowy().GetConnectedState())
		return ERR_NOT_CONNECTED;

	while (!m_bKoniecWatkuUart)
	{
		cErr = getPortSzeregowy().ReceiveData(chBuforOdb, &iOdczytano, ROZM_DANYCH_UART);
		if ((cErr == ERR_OK) && (iOdczytano))
		{
			//analizuj dane binarne bajt po bajcie
			getProtokol().AnalizujOdebraneDane(chBuforOdb, iOdczytano);
		}
	}
	return cErr;
}



//////////////////////////////////////////////////////////////////////////////////////////////////
// W¹tek s³uchaj¹cy portu Ethernet
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::WlasciwyWatekSluchajPortuEth()
{
	unsigned int iOdczytano = 0;
	uint8_t chBuforOdb[ROZM_DANYCH_ETH + ROZM_CIALA_RAMKI];

	WaitForSingleObject(m_cGniazdoSluchajace.m_hZdarzeniePolaczonoEth[1], INFINITE);		//czekaj na po³¹czenie z instancj¹ 1 gniazda, czyli klientem
	//m_bPolaczonoEth = TRUE;
	while (!m_bKoniecWatkuEth)
	{
		WaitForSingleObject(m_cGniazdoSluchajace.m_hZdarzenieOdebranoEth[1], INFINITE);		//czekaj na odbiór danych

		//iOdczytano = m_cGniazdoSluchajace.Receive(chBuforOdb, ROZM_DANYCH_WE_ETH);
		iOdczytano = m_cGniazdoPolaczenia.Receive(chBuforOdb, ROZM_DANYCH_ETH);
		if (iOdczytano != SOCKET_ERROR)		
		{
			//analizuj dane binarne bajt po bajcie
			getProtokol().AnalizujOdebraneDane(chBuforOdb, iOdczytano);
		}
	}
	//m_bPolaczonoEth = FALSE;
	return ERR_OK;
}



void CProtokol::AnalizujOdebraneDane(uint8_t* chDaneWe, uint32_t iOdczytano)
{
	int nIndeksZmiennej;		//indeks zmiennej liczony z bitów obecnoœci zmiennej w ramce
	int nLiczbaZmiennychwRamce;	//para bajtów przenosz¹ca wartoœæ zmiennej
	uint8_t chBity,  cErr;
	uint8_t chZnakCzasuPoprzedniejRamki = 0;
	stRamka_t stRamka;
	stTelemetria_t stDaneTele;
	float fZmienna;

	for (uint32_t n = 0; n < iOdczytano; n++)
	{		
		cErr = AnalizujRamke(chDaneWe[n], &m_chStanProtokolu, &m_chAdresNadawcy, &m_chZnakCzasu, &m_chPolecenie, &m_chIloscDanychRamki, &m_chOdbieranyBajt, m_chDaneWy, &m_sCRC16);
		if ((cErr == ERR_OK) && (m_chStanProtokolu == PR_ODBIOR_NAGL) && (m_chIloscDanychRamki > -1))
		{
			//obs³uga ramek telemetrii
			if ((m_chPolecenie >= PK_TELEMETRIA1) && (m_chPolecenie <= PK_TELEMETRIA4))
			{
				EnterCriticalSection(&m_SekcjaKrytycznaTelemetrii);				
				for (uint16_t t = 0; t< LICZBA_ZMIENNYCH_TELEMETRYCZNYCH; t++)
					stDaneTele.fDane[t] = 0;	//wyczyœæ tablicê przed wstawieniem danych
				nLiczbaZmiennychwRamce = 0;
				stDaneTele.cSubSekunda = m_chZnakCzasu;
				for (uint8_t t = 0; t < LICZBA_BAJTOW_ID_TELEMETRII; t++)
				{
					chBity = m_chDaneWy[t];
					if (chBity)	//obrabiaj dane tylko gdy coœ przysz³o
					{
						for (uint8_t b = 0; b < 8; b++)	//iteracja po bitach bajtu ID telemetrii
						{
							//indeks zmiennej jest zdefiniowany przez numer ustawionego bitu identyfikacyjnego oraz offset wynikaj¹cy z numeru ramki, która definiuje jedna z MAX_INDEKSOW_TELEMETR_W_RAMCE (128) zmiennych
							nIndeksZmiennej = b + t * 8 + ((m_chPolecenie - PK_TELEMETRIA1) * MAX_INDEKSOW_TELEMETR_W_RAMCE);
							if ((chBity & (0x01 << b)) && (nIndeksZmiennej < LICZBA_ZMIENNYCH_TELEMETRYCZNYCH))
							{
								assert(nLiczbaZmiennychwRamce < MAX_INDEKSOW_TELEMETR_W_RAMCE);
								fZmienna = Char2Float16(&m_chDaneWy[2 * nLiczbaZmiennychwRamce + LICZBA_BAJTOW_ID_TELEMETRII]);
								stDaneTele.fDane[nIndeksZmiennej] = fZmienna;
								//znajdŸ ekstrema potrzebne do skalowania wykresów
								if ((fZmienna > m_stEkstremaTelemetrii[nIndeksZmiennej].fMax) && (fZmienna != 0.0))
									m_stEkstremaTelemetrii[nIndeksZmiennej].fMax = fZmienna;
								if ((fZmienna < m_stEkstremaTelemetrii[nIndeksZmiennej].fMin) && (fZmienna != 0.0))
									m_stEkstremaTelemetrii[nIndeksZmiennej].fMin = fZmienna;
								nLiczbaZmiennychwRamce++;
							}
						}
					}
				}
				
				if (nLiczbaZmiennychwRamce)	//je¿eli coœ przysz³o
				{
					std::lock_guard<std::mutex> lock(m_mutexDanychTelemetrii);		//w³¹cz ochronê dostêpu do danych. Wy³¹czenie nastêpuje automatycznie po wyjsciu z nawiasu klamrowego

					//je¿eli dane s¹ wysy³ane w wiecej ni¿ jednej ramce, to wszystkie te ramki maj¹ ten sam znacznik czasu. W takim przypadku scal je w jednym indeksie wektora
					if ((m_chZnakCzasu == chZnakCzasuPoprzedniejRamki) && (!m_vDaneTelemetryczne.empty()))
					{
						size_t nIndeksWektora = m_vDaneTelemetryczne.size() - 1;
						for (uint16_t t = 0; t < LICZBA_ZMIENNYCH_TELEMETRYCZNYCH; t++)
						{
							if (stDaneTele.fDane[t] != 0.0f)
								m_vDaneTelemetryczne[nIndeksWektora].fDane[t] = stDaneTele.fDane[t];
						}
					}
					else
					{	
						stDaneTele.tCzas = CTime::GetCurrentTime();
						m_vDaneTelemetryczne.push_back(stDaneTele);
						SetEvent(m_hZdarzenieRamkaTelemetriiGotowa);		//tutaj zg³aszany jest wyj¹tek
					}
				}
				else
				{
					int dupa_blada = 1;	//pu³apka na ramkê bez danych
				}
				chZnakCzasuPoprzedniejRamki = m_chZnakCzasu;				
				//czyœæ dane wyjsciowe, aby dane z bie¿¹cej ramki nie by³y ponownie analizowane w nastêpnej
				for (int n=0; n< ROZMIAR_RAMKI_UART; n++)
					m_chDaneWy[n] = 0;
			}
			else
			//obs³uga nietypowej ramki nios¹cej wyniki FFT
			if (m_chPolecenie == PK_TELEM_FFT)
			{
				EnterCriticalSection(&m_SekcjaKrytycznaFFT);
				uint8_t chBityZmiennych = m_chDaneWy[0];
				uint8_t chIndeksTestu = m_chDaneWy[1];
				m_unia8_32.dane8[0] = m_chDaneWy[2];
				m_unia8_32.dane8[1] = m_chDaneWy[3];
				uint16_t sIndeksFFT = m_unia8_32.dane16[0];

				if (chIndeksTestu < LICZBA_TESTOW_FFT)	//sprawdzenie jest potrzebne bo chNumerTestu przybiera wartoœæ == LICZBA_TESTOW_FFT (w celu wykrycia koñca procesu) a to przepe³nia zmienn¹
				{
					for (uint8_t d = 0; d < ((m_chIloscDanychRamki - 4) / 12); d++)
					{

						for (uint8_t z = 0; z < LICZBA_ZMIENNYCH_FFT; z++)
						{
							//if (chBityZmiennych & (1 < z))
							{
								fZmienna = Char2Float16(&m_chDaneWy[(12 * d) + (z * 2) + 4]);
								m_vDaneFFT[chIndeksTestu][z].push_back(fZmienna);
							}
						}
					}
				}
				LeaveCriticalSection(&m_SekcjaKrytycznaFFT);
				m_Koniec = clock();
				SetEvent(m_hZdarzenieRamkaFFTGotowa);
				TRACE("SetEvent: FFT[%d, %d]\n", chIndeksTestu, sIndeksFFT);
			}
			else       //ramka komunikacyjna wymagaj¹ca potwierdzenia			
			{
				EnterCriticalSection(&m_SekcjaKrytycznaPolecen);
				if (!m_chIloscDanychRamki)	//wykrzacza siê na zerowych ramkach typu OK, wiêc zrób niezerowy rozmiar danych
					m_chIloscDanychRamki = 1;
				//zbierz dane ramki do struktury
				stRamka.cPolecenie = m_chPolecenie;
				stRamka.cZnakCzasu = m_chZnakCzasu;
				stRamka.cRozmiar = m_chIloscDanychRamki;
				stRamka.cAdrNadawcy = m_chAdresNadawcy;
				for (uint8_t d = 0; d < m_chIloscDanychRamki; d++)
					stRamka.vcDane.push_back(m_chDaneWy[d]);
				m_vRamkaPolecenia.push_back(stRamka);	//wstaw strukturê do wektora
				LeaveCriticalSection(&m_SekcjaKrytycznaPolecen);
				m_Koniec = clock();
				SetEvent(m_hZdarzenieRamkaPolecenGotowa);	
				TRACE("SetEvent: Polecenie %d\n", m_chPolecenie);
			}
		}
	}
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Przygotowuje do wys³ania ramkê komunikacyjn¹
// [i] cAdrNad - adres nadawcy (w³asny)
// [i] cdrOdb - adres odbiorcy
// [i] cZnakCzasu - znacznik czasu
// [i] cPolecenie - polecenie do wykonania
// [i] cDane* - wska¿nik na strukturê przekazywanych danych
// [i] cRozmiar - rozmiar danych
// [o] wskRamka* - wska¿nik na bufor gotowej ramki
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::PrzygotujRamke(uint8_t cAdrOdb, uint8_t cAdrNad, uint8_t cZnakCzasu, uint8_t cPolecenie, uint8_t* cDane, uint8_t cRozmiar, uint8_t* wskRamka)
{
	uint8_t n;
	uint8_t* chKopiaDane = wskRamka;
	uint16_t sCRC = 0;

	*wskRamka++ = NAGLOWEK;
	*wskRamka++ = cAdrOdb;
	*wskRamka++ = cAdrNad;
	//*wskRamka++ = (uint8_t)(clock() * 100 / CLOCKS_PER_SEC);	//czas w "tickach" setnych sekund;
	*wskRamka++ = cZnakCzasu;
	*wskRamka++ = cPolecenie;
	*wskRamka++ = cRozmiar;
	for (n = 0; n < cRozmiar; n++)
		*wskRamka++ = *cDane++;
		
	for (n=1; n< cRozmiar + ROZM_CIALA_RAMKI-2; n++)	//zacznij liczyæ od adresu odbiorcy (1) do CRC (-2)
		sCRC = LiczCRC16(*(chKopiaDane+n), sCRC);

	*wskRamka++ = sCRC & 0xFF;	//m³odszy przodem
	*wskRamka++ = sCRC >> 8;	
	return ERR_OK;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Liczy wielomian CRC-16/XMODEM wg. https://crccalc.com/?crc=0xFF%200x00%200x12%200x06%200x00&method=CRC-16&datatype=hex&outtype=hex
// [i] dane - liczba wejsciowa
// Zwraca: obliczony wielomian
///////////////////////////////////////////////////////////////////////////////////////////////////
uint16_t CProtokol::LiczCRC16(uint8_t dane, uint16_t crc)
{
	uint8_t n;

	crc = crc ^ ((uint16_t)dane << 8);
	for (n = 0; n < 8; n++) {
		if (crc & 0x8000)
			crc = (crc << 1) ^ WIELOMIAN_CRC;
		else
			crc <<= 1;
	}
	return crc;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Wys³a ramkê komunikacyjn¹ przez UART
// [i] cAdrNad - adres nadawcy (w³asny)
// [i] cAdrOdb - adres odbiorcy
// [i] cPolecenie - polecenie do wykonania
// [i] cDaneWy* - wskaŸnik na strukturê danych do wys³ania
// [i] cRozmiarWy - rozmiar danych do wys³ania
// [i] cDaneWe* - wskaŸnik na strukturê danych do odebrania
// [i] cRozmiarWe* - wskaŸnik na rozmiar odebranych danych
// [i] iCzasNaRamke - dopuszczalny czas przeznaczony na wys³anie ramki
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::WyslijOdbierzRamke(uint8_t cAdrOdb, uint8_t cAdrNad, uint8_t cPolecenie, uint8_t* cDaneWy, uint8_t cRozmiarWy, uint8_t* cDaneWe, uint8_t* cRozmiarWe, uint32_t iCzasNaRamke)
{
	uint8_t* cKopiaDaneWe;
	uint8_t* cKopiaRozmiarWe;
	BOOL bPolecenieGotowe = FALSE;
	BOOL bRamkaOK = FALSE;
	uint8_t cLicznikRetransmisji = 0;
	uint8_t cErr = ERR_OK;
	uint8_t cZnacznikCzasu;
	uint32_t nErr;
	int32_t nRozmiar, nIndeksRamki;
	uint8_t chRamka[ROZMIAR_RAMKI_UART];
	clock_t ckCzasPocz¹tku, ckCzasKoñca;
	uint32_t iCzasOczekiwania;

	//zachowaj wskaŸniki. Bêd¹ potrzebne do retransmisji.
	cKopiaDaneWe = cDaneWe;
	cKopiaRozmiarWe = cRozmiarWe;

	m_chStanProtokolu = PR_ODBIOR_NAGL;	//resetuj stan protoko³u odbiorczego
	cZnacznikCzasu = (uint8_t)(clock() * 100 / CLOCKS_PER_SEC);	//czas w "tickach" setnych sekund;
	PrzygotujRamke(cAdrOdb, cAdrNad, cZnacznikCzasu, cPolecenie, cDaneWy, cRozmiarWy, chRamka);
	

	while (!bPolecenieGotowe && (cLicznikRetransmisji < TR_PROB_WYSLANIA))
	{
		//je¿eli przed wys³aniem polecenia w buforze odbiorczym s¹ jakieœ dane to wyczyœæ je 
		cErr = CzyscBuforPortu(m_chTypPortu);
		if (cErr != ERR_OK)
			return cErr;

		//je¿eli ponowne wys³anie ramki
		if (cLicznikRetransmisji > 0)
		{
			//odtwórz wskaŸniki
			cDaneWe = cKopiaDaneWe;
			cRozmiarWe = cKopiaRozmiarWe;
		}

		//wyslij ramkê
		TRACE("Wyœlij ramkê: %d, rt: %d\n", cPolecenie, cLicznikRetransmisji);

		cErr = WyslijRamke(m_chTypPortu, chRamka, cRozmiarWy + ROZM_CIALA_RAMKI);
		if (cErr == ERR_OK)
		{
			//gdy przyjdzie odpowiedŸ to zostanie wygenerowane zdarzenie: m_hZdarzenieRamkaDanychGotowa. Czekaj na nie
			ckCzasPocz¹tku = clock();
			do
			{
				//wersja na zdarzeniach - wychodzi na timeoucie
				nErr = WaitForSingleObject(m_hZdarzenieRamkaPolecenGotowa, iCzasNaRamke / 4);
				if (nErr == WAIT_TIMEOUT)
					nErr = GetLastError();	//breakpoint do testowania timeoutu
				ckCzasKoñca = clock();
				iCzasOczekiwania = (ckCzasKoñca - ckCzasPocz¹tku) / (CLOCKS_PER_SEC / 1000);	//timeout licz w ms
				TRACE("Czas %d\n", iCzasOczekiwania);

				//sprawdŸ czy ostatnia ramka jest odpowiedzi¹ na wys³ane polecenie
				nRozmiar = (uint32_t)m_vRamkaPolecenia.size();
				if (nRozmiar)
				{
					nIndeksRamki = nRozmiar - 1;	//zapamiêtaj indeks ramki

					//odpowiedzi¹ mo¿e byæ ramka PK_BLAD z kodem b³êdu: OK gdy w porz¹dku lub inny gdy b³¹d
					if (m_vRamkaPolecenia[nIndeksRamki].cPolecenie == PK_BLAD)
					{
						if (!m_vRamkaPolecenia[nIndeksRamki].vcDane.empty())	
						{
							cErr = m_vRamkaPolecenia[nIndeksRamki].vcDane[0];	//zwracany kod b³êdu
							if (cErr == ERR_OK)
							{
								if (m_vRamkaPolecenia[nIndeksRamki].vcDane[1] == cPolecenie)	//czy zwracana jest odpowiedŸ na wys³ane polecenie?
									bRamkaOK = TRUE;
							}
						}
					}
					//lub odpowiedz¹ jest ramka o takim samym poleceniu zawieraj¹ca odczytane dane i takim samym znaczniku czasu
					else
					{
						if ((m_vRamkaPolecenia[nIndeksRamki].cPolecenie == cPolecenie) && (m_vRamkaPolecenia[nIndeksRamki].cZnakCzasu == cZnacznikCzasu))
							bRamkaOK = TRUE;
					}
				}
			} while (!bRamkaOK && (iCzasOczekiwania < iCzasNaRamke));

			if (iCzasOczekiwania < iCzasNaRamke)
			{
				nRozmiar = (uint32_t)m_vRamkaPolecenia[nIndeksRamki].vcDane.size();
				*cRozmiarWe = nRozmiar;
				for (int n = 0; n < nRozmiar; n++)
					*cDaneWe++ = m_vRamkaPolecenia[nIndeksRamki].vcDane[n];
				bPolecenieGotowe = TRUE;
			}
			else
			{
				cLicznikRetransmisji++;
				cErr = ERR_TIMEOUT;
			}
		}
		else
			if ((cErr == ERR_NOT_CONNECTED) || (cErr == ERR_SEND_DATA))
				return cErr;
	}
	return cErr;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Czyœci bufory transmisyjne portu
// [we] chTypPortu - okreœla rodzaj portu komunikacyjnego [UART, Ethernet, USB]
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::CzyscBuforPortu(uint8_t chTypPortu)
{
	uint8_t chErr = ERR_OK;
	int32_t iRozmiar = 0;

	switch (chTypPortu)
	{
	case UART:
		iRozmiar = getPortSzeregowy().InBufSize();
		if (iRozmiar)
		{
			getPortSzeregowy().PurgeIncomingData();
			iRozmiar = getPortSzeregowy().InBufSize();	//test zajêtoœci bufora odbiorczego po czyszczeniu
		}
		break;
	case ETHK:		
		break;

	default: chErr = ERR_ZLY_TYP_PORTU;	break;
	}
	return chErr;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// wysy³a ramkê przez port
// [we] chTypPortu - okreœla rodzaj portu komunikacyjnego [UART, Ethernet, USB]
// [we] *wskRamka - wskaŸnik na gotow¹ ramkê komunikacyjn¹
// [we] chRozmiar - rozmiar ramki komunikacyjnej
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::WyslijRamke(uint8_t chTypPortu, uint8_t* wskRamka, uint8_t chRozmiar)
{
	uint8_t chErr = ERR_OK;
	int32_t iWyslanych;

	switch (chTypPortu)
	{
	case UART:	chErr = getPortSzeregowy().SendFrame(wskRamka, chRozmiar); break;
	case ETHS:
	case ETHK:	iWyslanych = m_cGniazdoPolaczenia.Send(wskRamka, chRozmiar); 
		if (iWyslanych == SOCKET_ERROR)
			chErr = ERR_SEND_DATA;
		break;

	default: chErr = ERR_ZLY_TYP_PORTU;	break;
	}
	return chErr;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Analizuje przychod¹ce dane i sk³ada ramkê komunikacyjn¹
// [i] chDaneWe - odebrany bajt wchodz¹cy do analizy
// [o] *chStanProtokolu - zwraca wskaŸnik n informujê jaka czêœæ ramki obecnie jest dekodowana
// [o] *chAdresNadawcy - wska¿nik na adres nadawcy
// [o] *chZnakCzasu - wskaŸnik na znacznik czasu ramki
// [o] *chPolecenie - wskaŸnik na polecenie w ramce
// [o] *chRozmiarDanychWy - wska¿nik na rozmiar danych w ramce
// [o] *chWskOdbDanej - wska¿nik na bie¿¹co odbieran¹ dan¹
// [o] *chDaneWy - wskaŸnik na odbierane dane
// [o] *sCRC16 - wskaŸnik na odebrany wielomian CRC16
// Zwraca: kod b³êdu
///////////////////////////////////////////////////////////////////////////////////////////////////
uint8_t CProtokol::AnalizujRamke(uint8_t chDaneWe, uint8_t* chStanProtokolu,  uint8_t* chAdresNadawcy,  uint8_t* chZnakCzasu, uint8_t* chPolecenie, uint8_t* chRozmiarDanychWy, uint8_t* chWskOdbDanej, uint8_t* chDaneWy, uint16_t* sCRC16)
{
	uint8_t chErr = ERR_OK;

	switch (*chStanProtokolu)
	{
	case PR_ODBIOR_NAGL:	//testuj czy odebrano nag³ówek
		if (chDaneWe == NAGLOWEK)
		{
			*chStanProtokolu = PR_ADRES_ODB;
			m_sCRC16 = LiczCRC16(chDaneWe, 0);	//inicjuj CRC
		}
		else
			chErr = ERR_ZLY_NAGLOWEK;
		break;

	case PR_ADRES_ODB:
		if ((chDaneWe == m_chAdresOdbiorcy) || (chDaneWe == ADRES_BROADCAST))
		{
			*chStanProtokolu = PR_ADRES_NAD;
			m_sCRC16 = LiczCRC16(chDaneWe, m_sCRC16);
		}
		else    //dane nie s¹ dla nas wiêc zacznij nas³uchiwaæ kolejnej ramki
		{
			*chStanProtokolu = PR_ODBIOR_NAGL;
			chErr = ERR_ZLY_ADRESAT;
		}
		break;

	case PR_ADRES_NAD:
		*chStanProtokolu = PR_ZNAK_CZASU;
		*chAdresNadawcy = chDaneWe;
		m_sCRC16 = LiczCRC16(chDaneWe, m_sCRC16);
		break;

	case PR_ZNAK_CZASU:
		*chStanProtokolu = PR_POLECENIE;
		*chZnakCzasu = chDaneWe;
		m_sCRC16 = LiczCRC16(chDaneWe, m_sCRC16);
		break;

	case PR_POLECENIE:
		*chStanProtokolu = PR_ROZM_DANYCH;
		*chPolecenie = chDaneWe;
		m_sCRC16 = LiczCRC16(chDaneWe, m_sCRC16);
		break;

	case PR_ROZM_DANYCH:
		*chStanProtokolu = PR_DANE;
		*chRozmiarDanychWy = chDaneWe;
		*chWskOdbDanej = 0;
		m_sCRC16 = LiczCRC16(chDaneWe, m_sCRC16);
		break;

	case PR_DANE:
		*(chDaneWy + *chWskOdbDanej) = chDaneWe;
		(*chWskOdbDanej)++;
		m_sCRC16 = LiczCRC16(chDaneWe, m_sCRC16);
		if (*chWskOdbDanej == *chRozmiarDanychWy)
			*chStanProtokolu = PR_CRC16_1;
		if (*chWskOdbDanej > *chRozmiarDanychWy)
			*chStanProtokolu = PR_ODBIOR_NAGL;
		break;

	case PR_CRC16_1:
		*sCRC16 = chDaneWe;	//m³odszy przodem
		(*chWskOdbDanej)++;
		*chStanProtokolu = PR_CRC16_2;
		break;

	case PR_CRC16_2:
		*sCRC16 += chDaneWe * 0x100;
		*chStanProtokolu = PR_ODBIOR_NAGL;
		*chWskOdbDanej = 0;			
		if (*sCRC16 != m_sCRC16)
			chErr = ERR_CRC16;
		break;

	default: chErr = ERR_ZLY_STAN_PROT;	break;
	}
	return chErr;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
//dokonaj konwersji 2 bajtów na float (po³owa precyzji)
//znaczenie bitów obu formatów float, 32 bitowego pojedyñczej precyzji i 16 bitowego p³owy precyzji
//gdzie z=znak, c=wyk³adnik, m=mantysa
//float32: zccccccc cmmmmmmm mmmmmmmm mmmmmmmm	(1+8+23)
//float16: zcccccmm mmmmmmmm (1+5+10)
///////////////////////////////////////////////////////////////////////////////////////////////////
float CProtokol::Char2Float16(uint8_t* chDane)
{
	typedef union
	{
		unsigned char array[4];
		float fuData;
	} fUnion;
	fUnion temp;
	unsigned char chCecha, chTemp;
	unsigned short sMantysa;

	chTemp = *(chDane + 1);

	temp.array[3] = chTemp & 0x80;	//znak liczby
	chCecha = ((chTemp & 0x7C) >> 2) + (127 - 15);	//cecha 
	temp.array[3] += chCecha >> 1;
	temp.array[2] = (chCecha & 1) << 7;		//najm³odszy bit wyk³adnika

	sMantysa = 0x100 * (chTemp & 0x03) + *chDane;		//mantysa
	temp.array[2] += (unsigned char)((sMantysa & 0x03F8) >> 3);
	temp.array[1] = (unsigned char)(sMantysa & 0x0007) << 5;
	temp.array[0] = 0;

	return temp.fuData;
}