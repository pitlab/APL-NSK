
// APL-SNDoc.cpp: implementacja klasy CAPLSNDoc
//

#include "pch.h"
#include "framework.h"
// Element SHARED_HANDLERS można zdefiniować w projekcie ATL z implementacją podglądu, miniaturze
// procedury obsługi serializacji i filtrów wyszukiwania oraz umożliwia udostępnianie kodu dokumentu w tym projekcie.
#ifndef SHARED_HANDLERS
#include "APL-SN.h"
#endif

#include "APL-SNDoc.h"
#include "APL-SNView.h"
#include "Errors.h"
#include <propkey.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CAPLSNDoc

IMPLEMENT_DYNCREATE(CAPLSNDoc, CDocument)

BEGIN_MESSAGE_MAP(CAPLSNDoc, CDocument)
END_MESSAGE_MAP()


// Tworzenie/niszczenie obiektu CAPLSNDoc

CAPLSNDoc::CAPLSNDoc() noexcept
	: m_bZdjecieGotowe(FALSE)
	, m_bFFTGotowe(FALSE)
	, m_bOdczytanaMapaNMT(FALSE)
	, m_bOdczytanoLog(FALSE)
	, m_sZdjecieRGB565()
	, m_fWynikFFT()
{
	//Długość nazwy nie powinna przekraczać stałej DLUGOSC_NAZWY
	m_strNazwyZmiennychTele[TID_AKCEL1X] = "Akcelerometr1 X [m/s2]";
	m_strNazwyZmiennychTele[TID_AKCEL1Y] = "Akcelerometr1 Y [m/s2]";
	m_strNazwyZmiennychTele[TID_AKCEL1Z] = "Akcelerometr1 Z [m/s2]";
	m_strNazwyZmiennychTele[TID_AKCEL2X] = "Akcelerometr2 X [m/s2]";
	m_strNazwyZmiennychTele[TID_AKCEL2Y] = "Akcelerometr2 Y [m/s2]";
	m_strNazwyZmiennychTele[TID_AKCEL2Z] = "Akcelerometr2 Z [m/s2]";
	m_strNazwyZmiennychTele[TID_ZYRO1P] = "Żyroskop1 P [rad/s]";
	m_strNazwyZmiennychTele[TID_ZYRO1Q] = "Żyroskop1 Q [rad/s]";
	m_strNazwyZmiennychTele[TID_ZYRO1R] = "Żyroskop1 R [rad/s]";
	m_strNazwyZmiennychTele[TID_ZYRO2P] = "Żyroskop2 P [rad/s]";
	m_strNazwyZmiennychTele[TID_ZYRO2Q] = "Żyroskop2 Q [rad/s]";
	m_strNazwyZmiennychTele[TID_ZYRO2R] = "Żyroskop2 R [rad/s]";
	m_strNazwyZmiennychTele[TID_MAGNE1X] = "Magnetometr 1 X [uT]";
	m_strNazwyZmiennychTele[TID_MAGNE1Y] = "Magnetometr 1 Y [uT]";
	m_strNazwyZmiennychTele[TID_MAGNE1Z] = "Magnetometr 1 Z [uT]";
	m_strNazwyZmiennychTele[TID_MAGNE2X] = "Magnetometr 2 X [uT]";
	m_strNazwyZmiennychTele[TID_MAGNE2Y] = "Magnetometr 2 Y [uT]";
	m_strNazwyZmiennychTele[TID_MAGNE2Z] = "Magnetometr 2 Z [uT]";
	m_strNazwyZmiennychTele[TID_MAGNE3X] = "Magnetometr 3 X [uT]";
	m_strNazwyZmiennychTele[TID_MAGNE3Y] = "Magnetometr 3 Y [uT]";
	m_strNazwyZmiennychTele[TID_MAGNE3Z] = "Magnetometr 3 Z [uT]";
	m_strNazwyZmiennychTele[TID_TEMPIMU1] = "Temperatura IMU1 [K]";
	m_strNazwyZmiennychTele[TID_TEMPIMU2] = "Temperatura IMU2 [K]";

	//zmienna AHRS
	m_strNazwyZmiennychTele[TID_KAT_IMU1X] = "Trygono. Phi [rad]";
	m_strNazwyZmiennychTele[TID_KAT_IMU1Y] = "Trygono. Theta [rad]";
	m_strNazwyZmiennychTele[TID_KAT_IMU1Z] = "Trygono. Psi [rad]";
	m_strNazwyZmiennychTele[TID_KAT_IMU2X] = "Kwatern. Phi [rad]";
	m_strNazwyZmiennychTele[TID_KAT_IMU2Y] = "Kwatern. Theta [rad]";
	m_strNazwyZmiennychTele[TID_KAT_IMU2Z] = "Kwatern. Psi [rad]";
	m_strNazwyZmiennychTele[TID_DLUG_VMAG1] = "Długość wektora Mag1";	//długość wektora magetycznego 1
	m_strNazwyZmiennychTele[TID_DLUG_VMAG2] = "Długość wektora Mag2";
	m_strNazwyZmiennychTele[TID_DLUG_VMAG3] = "Długość wektora Mag3";
	m_strNazwyZmiennychTele[TID_KAT_ZYRO1X] = "Żyro. Phi [rad]";
	m_strNazwyZmiennychTele[TID_KAT_ZYRO1Y] = "Żyro. Theta [rad]";
	m_strNazwyZmiennychTele[TID_KAT_ZYRO1Z] = "Żyro. Psi [rad]";
	//m_strNazwyZmiennychTele[TID_KAT_AKCELX]			= "Akcel. Phi [rad]";
	//m_strNazwyZmiennychTele[TID_KAT_AKCELY]			= "Akcel. Theta [rad]";
	//m_strNazwyZmiennychTele[TID_KAT_AKCELZ]			= "Akcel. Psi [rad]";

	//zmienne barametryczne
	m_strNazwyZmiennychTele[TID_CISBEZW1] = "Ciśn.Bzwzgl.1 [Pa]";
	m_strNazwyZmiennychTele[TID_CISBEZW2] = "Ciśn.Bzwzgl.2 [Pa]";
	m_strNazwyZmiennychTele[TID_WYSOKOSC_AGL1] = "Wysokość AGL1 [m]";
	m_strNazwyZmiennychTele[TID_WYSOKOSC_AGL2] = "Wysokość AGL2 [m]";
	m_strNazwyZmiennychTele[TID_WYSOKOSC_MSL1] = "Wysokość MSL1 [m]";
	m_strNazwyZmiennychTele[TID_WYSOKOSC_MSL2] = "Wysokość MSL2 [m]";

	m_strNazwyZmiennychTele[TID_CISROZN1] = "Ciśn.Różn.1 [Pa]";
	m_strNazwyZmiennychTele[TID_CISROZN2] = "Ciśn.Różn.2 [Pa]";
	m_strNazwyZmiennychTele[TID_PREDIAS1] = "Prędkość IAS1 [m/s]";
	m_strNazwyZmiennychTele[TID_PREDIAS2] = "Prędkość IAS2 [m/s]";
	m_strNazwyZmiennychTele[TID_WARIO1] = "Prędk.zm.wys.1 [m/s]";
	m_strNazwyZmiennychTele[TID_WARIO2] = "Prędk.zm.wys.2 [m/s]";

	m_strNazwyZmiennychTele[TID_TEMPCISB1] = "Temp.Ciśn.Bzwz1 [K]";
	m_strNazwyZmiennychTele[TID_TEMPCISB2] = "Temp.Ciśn.Bzwz2 [K]";
	m_strNazwyZmiennychTele[TID_TEMPCISR1] = "Temp.Ciśn.Różn1 [K]";
	m_strNazwyZmiennychTele[TID_TEMPCISR2] = "Temp.Ciśn.Różn2 [K]";

	//odbiorniki RC i serwa
	m_strNazwyZmiennychTele[TID_RC_KAN1] = "Odb RC kan.1 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN2] = "Odb RC kan.2 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN3] = "Odb RC kan.3 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN4] = "Odb RC kan.4 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN5] = "Odb RC kan.5 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN6] = "Odb RC kan.6 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN7] = "Odb RC kan.7 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN8] = "Odb RC kan.8 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN9] = "Odb RC kan.9 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN10] = "Odb RC kan.10 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN11] = "Odb RC kan.11 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN12] = "Odb RC kan.12 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN13] = "Odb RC kan.13 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN14] = "Odb RC kan.14 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN15] = "Odb RC kan.15 [us]";
	m_strNazwyZmiennychTele[TID_RC_KAN16] = "Odb RC kan.16 [us]";

	m_strNazwyZmiennychTele[TID_SERWO1] = "Serwo kan.1 [us]";
	m_strNazwyZmiennychTele[TID_SERWO2] = "Serwo kan.2 [us]";
	m_strNazwyZmiennychTele[TID_SERWO3] = "Serwo kan.3 [us]";
	m_strNazwyZmiennychTele[TID_SERWO4] = "Serwo kan.4 [us]";
	m_strNazwyZmiennychTele[TID_SERWO5] = "Serwo kan.5 [us]";
	m_strNazwyZmiennychTele[TID_SERWO6] = "Serwo kan.6 [us]";
	m_strNazwyZmiennychTele[TID_SERWO7] = "Serwo kan.7 [us]";
	m_strNazwyZmiennychTele[TID_SERWO8] = "Serwo kan.8 [us]";
	m_strNazwyZmiennychTele[TID_SERWO9] = "Serwo kan.9 [us]";
	m_strNazwyZmiennychTele[TID_SERWO10] = "Serwo kan.10 [us]";
	m_strNazwyZmiennychTele[TID_SERWO11] = "Serwo kan.11 [us]";
	m_strNazwyZmiennychTele[TID_SERWO12] = "Serwo kan.12 [us]";
	m_strNazwyZmiennychTele[TID_SERWO13] = "Serwo kan.13 [us]";
	m_strNazwyZmiennychTele[TID_SERWO14] = "Serwo kan.14 [us]";
	m_strNazwyZmiennychTele[TID_SERWO15] = "Serwo kan.15 [us]";
	m_strNazwyZmiennychTele[TID_SERWO16] = "Serwo kan.16 [us]";

	m_strNazwyZmiennychTele[TID_BSP_AKCELX] = "Przyspiesz BSP X [m/s2]";
	m_strNazwyZmiennychTele[TID_BSP_AKCELY] = "Przyspiesz BSP Y [m/s2]";
	m_strNazwyZmiennychTele[TID_BSP_AKCELZ] = "Przyspiesz BSP Z [m/s2]";
	m_strNazwyZmiennychTele[TID_BSP_ZYROP] = "Predk.kątowa BSP P [rad/s]";
	m_strNazwyZmiennychTele[TID_BSP_ZYROQ] = "Predk.kątowa BSP Q [rad/s]";
	m_strNazwyZmiennychTele[TID_BSP_ZYROR] = "Predk.kątowa BSP R [rad/s]";
	m_strNazwyZmiennychTele[TID_BSP_MAGNEX] = "Pole magn.BSP X [uT]";
	m_strNazwyZmiennychTele[TID_BSP_MAGNEY] = "Pole magn.BSP Y [uT]";
	m_strNazwyZmiennychTele[TID_BSP_MAGNEZ] = "Pole magn.BSP Z [uT]";

	m_strNazwyZmiennychTele[TID_BSP_KAT_PRZE] = "Kąt BSP Phi [rad]";			//przefiltrowany kąt przechylenia
	m_strNazwyZmiennychTele[TID_BSP_KAT_POCH] = "Kąt BSP Theta [rad]";		//przefiltrowany kąt pochylenia
	m_strNazwyZmiennychTele[TID_BSP_KAT_ODCH] = "Kąt BSP Psi [rad]";			//przefiltrowany kąt odchylenia
	m_strNazwyZmiennychTele[TID_BSP_AGL] = "Wysokość BSP AGL [m]";
	m_strNazwyZmiennychTele[TID_BSP_AMSL] = "Wysokość BSP AMSL [m]";
	m_strNazwyZmiennychTele[TID_BSP_IAS] = "Prędkość BAS IAS [m/s]";
	m_strNazwyZmiennychTele[TID_BSP_PRED_POLN] = "Składowa półn.prędk.BSP";
	m_strNazwyZmiennychTele[TID_BSP_PRED_WSCH] = "Składowa wsch.prędk.BSP";
	m_strNazwyZmiennychTele[TID_BSP_PRED_WDOL] = "Składowa prędk. BSP w dół";
	m_strNazwyZmiennychTele[TID_BSP_SZER_GEO] = "Szerokość geo. BSP [rad]";
	m_strNazwyZmiennychTele[TID_BSP_DLUG_GEO] = "Długość geo. BSP [rad]";

	//m_strNazwyZmiennychTele[TID_DOTYK_ADC0]			= "Ekran dotyk. ADC[0]";
	//m_strNazwyZmiennychTele[TID_DOTYK_ADC1]			= "Ekran dotyk. ADC[1]";
	//m_strNazwyZmiennychTele[TID_DOTYK_ADC2]			= "Ekran dotyk. ADC[2]";
	m_strNazwyZmiennychTele[TID_CISBEZW3] = "Ciśn.Bzwzgl.3 [Pa]";
	m_strNazwyZmiennychTele[TID_WYSOKOSC_MSL3] = "Wysokość MSL3 [m]";
	m_strNazwyZmiennychTele[TID_WARIO3] = "Prędk.zm.wys.3 [m/s]";

	m_strNazwyZmiennychTele[TID_CZAS_PETLI] = "Czas pętli głównej [us]";
	m_strNazwyZmiennychTele[TID_JAKOSC_UP_RC1] = "Jakość up-linku RC1";
	m_strNazwyZmiennychTele[TID_JAKOSC_UP_RC2] = "Jakość up-linku RC2";
	m_strNazwyZmiennychTele[TID_JAKOSC_DOWN_RC] = "Jakość down-linku RC";

	m_strNazwyZmiennychTele[TID_ADC1_1] = "Napięcie czujn analog 1";
	m_strNazwyZmiennychTele[TID_ADC1_2] = "Napięcie czujn analog 2";
	m_strNazwyZmiennychTele[TID_ADC2_1] = "Napięcie czujn analog 3";
	m_strNazwyZmiennychTele[TID_ADC2_2] = "Napięcie czujn analog 4";

	m_strNazwyZmiennychTele[TID_BAT1_NAPIECIE] = "Bateria1: Napięcie [V]";
	m_strNazwyZmiennychTele[TID_BAT1_PRAD] = "Bateria1: Prąd [A]";
	m_strNazwyZmiennychTele[TID_BAT1_ENERGIA] = "Bateria1: Energia [mAh]";
	m_strNazwyZmiennychTele[TID_BAT2_NAPIECIE] = "Bateria2: Napięcie [V]";
	m_strNazwyZmiennychTele[TID_BAT2_PRAD] = "Bateria2: Prąd [A]";
	m_strNazwyZmiennychTele[TID_BAT2_ENERGIA] = "Bateria2: Energia [mAh]";

	m_strNazwyZmiennychTele[TID_BAT_RTC_NAPIECIE] = "Bateria RTC: Napięcie [V]";
	m_strNazwyZmiennychTele[TID_TEMPERATURA_CPU] = "Temperatura CPU [K]";

	m_strNazwyZmiennychTele[TID_NAPIECIE_WE1] = "Napięcie wejściowe 1 [V]";
	m_strNazwyZmiennychTele[TID_NAPIECIE_WE2] = "Napięcie wejściowe 2 [V]";
	m_strNazwyZmiennychTele[TID_NAPIECIE_SERW] = "Napięcie magistrali serw [V]";
	m_strNazwyZmiennychTele[TID_NAPIECIE_USB] = "Napięcie zasilania z USB [V]";


	//--- zmienne telemetryczne w ramce 2 -----------------------------------------------
	m_strNazwyZmiennychTele[TID_PID_PRZE_WZAD] = "Wart.zadana przechyl";	//wartość zadana regulatora sterowania przechyleniem
	m_strNazwyZmiennychTele[TID_PID_PRZE_FZAD] = "Filtr war.zad.przech";	//przefiltrowana (0..255) wartość zadana dla członu wyprzedzenia
	m_strNazwyZmiennychTele[TID_PID_PRZE_FWEJ] = "Filtr wej. przech";		//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_PRZE_FROZ] = "Filtr różn.przech";		//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_PRZE_WY_P] = "Wyj P przechylenia";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_PRZE_WY_I] = "Wyj I przechylenia";		//wyjście członu I
	m_strNazwyZmiennychTele[TID_PID_PRZE_WY_D] = "Wyj D przechylenia";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_PRZE_WYPRZ] = "Wyprzedz.kąta przech";	//wyjście członu wyprzedzenia kąta
	m_strNazwyZmiennychTele[TID_PID_PRZE_WYJ] = "Wy PID przechylenia";	//wyjście regulatora sterowania przechyleniem
	m_strNazwyZmiennychTele[TID_PID_PK_PRZE_WZAD] = "Wart.zad.pr.kąt.prze";	//wartość zadana regulatora prędkością kątowej przechylenia
	m_strNazwyZmiennychTele[TID_PID_PK_PRZE_FZAD] = "Fil.w.zad.pr.kąt.prze";	//przefiltrowana (0..255) wartość zadana dla członu wyprzedzenia
	m_strNazwyZmiennychTele[TID_PID_PK_PRZE_FWEJ] = "Fil.w.wej.pr.kąt.prze";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_PK_PRZE_FROZ] = "Fil.różn.pr.kąt.prze";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_PK_PRZE_WY_P] = "Wyj P pr.kąt.prze";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_PK_PRZE_WY_D] = "Wyj D pr.kąt.prze";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_PK_PRZE_WYPRZ] = "Wyprzedz. pr.kąt.prze";	//wartość wyprzedzająca
	m_strNazwyZmiennychTele[TID_PID_PK_PRZE_WYJ] = "Wyj PID pr.kąt.prze";	//wyjście regulatora sterowania prędkością kątową przechylenia

	m_strNazwyZmiennychTele[TID_PID_POCH_WZAD] = "Wart.zadana pochylenia";	//wartość zadana regulatora sterowania pochyleniem
	m_strNazwyZmiennychTele[TID_PID_POCH_FZAD] = "Filtr war.zad.pochyl";	//przefiltrowana (0..255) wartość zadana dla członu wyprzedzenia
	m_strNazwyZmiennychTele[TID_PID_POCH_FWEJ] = "Filtr wej. pochyl";		//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_POCH_FROZ] = "Filtr różn.pochyl";		//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_POCH_WY_P] = "Wyj P pochylenia";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_POCH_WY_I] = "Wyj I pochylenia";		//wyjście członu I
	m_strNazwyZmiennychTele[TID_PID_POCH_WY_D] = "Wyj D pochylenia";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_POCH_WYPRZ] = "Wyprzedz.kąta pochyl";	//wyjście członu wyprzedzenia kąta
	m_strNazwyZmiennychTele[TID_PID_POCH_WYJ] = "Wy PID pochylenia";		//wyjście regulatora sterowania pochyleniem
	m_strNazwyZmiennychTele[TID_PID_PK_POCH_WZAD] = "Wart.zad.pr.kąt.poch";	//wartość zadana regulatora prędkością kątowej pochylenia
	m_strNazwyZmiennychTele[TID_PID_PK_POCH_FZAD] = "Fil.w.zad.pr.kąt.poch";	//przefiltrowana (0..255) wartość zadana dla członu wyprzedzenia
	m_strNazwyZmiennychTele[TID_PID_PK_POCH_FWEJ] = "Fil.w.wej.pr.kąt.poch";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_PK_POCH_FROZ] = "Fil.różn.pr.kąt.poch";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_PK_POCH_WY_P] = "Wyj P pr.kąt.poch";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_PK_POCH_WY_D] = "Wyj D pr.kąt.poch";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_PK_POCH_WYPRZ] = "Wyprzedz. pr.kąt.poch";	//wartość wyprzedzająca
	m_strNazwyZmiennychTele[TID_PID_PK_POCH_WYJ] = "Wyj PID pr.kąt.poch";	//wyjście regulatora sterowania prędkością kątową pochylenia

	m_strNazwyZmiennychTele[TID_PID_ODCH_WZAD] = "Wart.zadana odchenia";	//wartość zadana regulatora sterowania odchyleniem
	m_strNazwyZmiennychTele[TID_PID_ODCH_FZAD] = "Filtr war.zad.odchyl";	//przefiltrowana (0..255) wartość zadana dla członu wyprzedzenia
	m_strNazwyZmiennychTele[TID_PID_ODCH_FWEJ] = "Filtr wej. odchylenia";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_ODCH_FROZ] = "Filtr różn.odchylenia";	//przefiltrowana(0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_ODCH_WY_P] = "Wyjście P odchylenia";	//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_ODCH_WY_I] = "Wyjście I odchylenia";	//wyjście członu I
	m_strNazwyZmiennychTele[TID_PID_ODCH_WY_D] = "Wyjście D odchylenia";	//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_ODCH_WYPRZ] = "Wyprzedz. kąta odchyl";	//wyjście członu wyprzedzenia kąta
	m_strNazwyZmiennychTele[TID_PID_ODCH_WYJ] = "Wy PID odchylenia";		//wyjście regulatora sterowania odchyleniem
	m_strNazwyZmiennychTele[TID_PID_PK_ODCH_WZAD] = "Wart.zadana pr.kąt.odch";//wartość zadana regulatora prędkością kątowej pochylenia
	m_strNazwyZmiennychTele[TID_PID_PK_ODCH_FZAD] = "Fil.w.zad.pr.kąt.odch";	//przefiltrowana (0..255) wartość zadana dla członu wyprzedzenia
	m_strNazwyZmiennychTele[TID_PID_PK_ODCH_FWEJ] = "Fil.w.wej.pr.kąt.odch";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_PK_ODCH_FROZ] = "Filtr.różn.pr.kąt.odch";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_PK_ODCH_WY_P] = "Wyj P pr.kąt.odch";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_PK_ODCH_WY_D] = "Wyj D pr.kąt.odch";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_PK_ODCH_WYPRZ] = "Wyprzedz. pr.kąt.odch";	//wartość wyprzedzająca
	m_strNazwyZmiennychTele[TID_PID_PK_ODCH_WYJ] = "Wyj. PID pr.kąt.odch";	//wyjście regulatora sterowania prędkością kątową odchylenia

	m_strNazwyZmiennychTele[TID_PID_WYSO_WZAD] = "Wart.zadana wysokości";	//wartość zadana regulatora sterowania wysokością
	m_strNazwyZmiennychTele[TID_PID_WYSO_FZAD] = "Filtr war.zad.wysoko";	//przefiltrowana (0..255) wartość zadana dla członu wyprzedzenia
	m_strNazwyZmiennychTele[TID_PID_WYSO_FWEJ] = "Filtr wej. wysokości";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_WYSO_FROZ] = "Filtr różn.wysokości";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_WYSO_WY_P] = "Wyjście P wysokości";	//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_WYSO_WY_I] = "Wyjście I wysokości";	//wyjście członu I
	m_strNazwyZmiennychTele[TID_PID_WYSO_WY_D] = "Wyjście D wysokości";	//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_WYSO_WYPRZ] = "Wyprzedz.wysokosci";		//wyjście członu wyprzedzenia wysokości
	m_strNazwyZmiennychTele[TID_PID_WYSO_WYJ] = "Wy PID wysokości";		//wyjście regulatora sterowania wysokością
	m_strNazwyZmiennychTele[TID_PID_PR_WYSO_WZAD] = "Wart.zad.pr.zm.wysoko";	//wartość zadana regulatora prędkości zmiany wysokości
	m_strNazwyZmiennychTele[TID_PID_PR_WYSO_FZAD] = "Filtr.w.zad.pr.zm.wys";	//przefiltrowana (0..255) wartość zadana dla członu wyprzedzenia
	m_strNazwyZmiennychTele[TID_PID_PR_WYSO_FWEJ] = "Filtr.we.pr.zm.wysoko";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_PK_WYSO_FROZ] = "Filtr.we.pr.zm.wysoko";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_PR_WYSO_WY_P] = "Wyj P pr.zm.wysoko";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_PR_WYSO_WY_D] = "Wyj D pr.zm.wysoko";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_PR_WYSO_WYPRZ] = "Wyprzedz.zm.wysoko";		//wartość wyprzedzająca
	m_strNazwyZmiennychTele[TID_PID_PR_WYSO_WYJ] = "Wyj PID pr.zm.wysoko";	//wyjście regulatora sterowania prędkością zmiany wysokości

	m_strNazwyZmiennychTele[TID_PID_NAWN_WZAD] = "Wart.zadana naw. N";		//wartość zadana regulatora sterowania nawigacją w kierunku północnym
	m_strNazwyZmiennychTele[TID_PID_NAWN_FWEJ] = "Filtr.wejście naw. N";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_NAWN_FROZ] = "Filtr różn. nawig.N";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_NAWN_WY_P] = "Wyj. P nawigacji N";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_NAWN_WY_I] = "Wyj I nawigacji N";		//wyjście członu I
	m_strNazwyZmiennychTele[TID_PID_NAWN_WY_D] = "Wyj D nawigacji N";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_NAWN_WYJ] = "Wy PID nawig. N";		//wyjście regulatora sterowania nawigacją w kierunku północnym
	m_strNazwyZmiennychTele[TID_PID_PR_NAWN_WZAD] = "Wart.zadana pr.naw.N";	//wartość zadana prędkości w kierunku północnym
	m_strNazwyZmiennychTele[TID_PID_PR_NAWN_FWEJ] = "Filtr.wej.pr.nawig.N";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_PR_NAWN_FROZ] = "Fil.różn.pr.nawig.N";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_PR_NAWN_WY_P] = "Wyj P pręd.nawig.N";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_PR_NAWN_WY_I] = "Wyj I pręd.nawig.N";		//wyjście członu I
	m_strNazwyZmiennychTele[TID_PID_PR_NAWN_WY_D] = "Wyj D pręd.nawig.N";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_PR_NAWN_WYJ] = "Wyj PID pr.nawig.N";		//wyjście regulatora sterowania prędkością w kierunku północnym

	m_strNazwyZmiennychTele[TID_PID_NAWE_WZAD] = "Wart.zad.naw. E";		//wartość zadana regulatora sterowania nawigacją w kierunku wschodnim
	m_strNazwyZmiennychTele[TID_PID_NAWE_FWEJ] = "Filtr.wejście naw.E";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_NAWE_FROZ] = "Filtr różn. nawig.E";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_NAWE_WY_P] = "Wyj P nawigacji E";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_NAWE_WY_I] = "Wyj I nawigacji E";		//wyjście członu I
	m_strNazwyZmiennychTele[TID_PID_NAWE_WY_D] = "Wyj D nawigacji E";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_NAWE_WYJ] = "Wyj PID nawig. E";		//wyjście regulatora sterowania nawigacją w kierunku wschodnim
	m_strNazwyZmiennychTele[TID_PID_PR_NAWE_WZAD] = "Wart.zadana pr.naw.E";	//wartość zadana prędkości w kierunku wschodnim
	m_strNazwyZmiennychTele[TID_PID_PR_NAWE_FWEJ] = "Filtr.we.pr.nawig.E";	//przefiltrowana (0..15) wartość wejściowa dla wszystkich członów
	m_strNazwyZmiennychTele[TID_PID_PR_NAWE_FROZ] = "Fil.różn.pr.nawig.E";	//przefiltrowana (0..255) wartość wejściowa dla członu różniczkującego
	m_strNazwyZmiennychTele[TID_PID_PR_NAWE_WY_P] = "Wyj P pręd.nawig.E";		//wyjście członu P
	m_strNazwyZmiennychTele[TID_PID_PR_NAWE_WY_I] = "Wyj I pręd.nawig.E";		//wyjście członu I
	m_strNazwyZmiennychTele[TID_PID_PR_NAWE_WY_D] = "Wyj D pręd.nawig.E";		//wyjście członu D
	m_strNazwyZmiennychTele[TID_PID_PR_NAWE_WYJ] = "Wyj PID pr.nawig.E";		//wyjście regulatora sterowania prędkością w kierunku wschodnim

	m_strNazwyZmiennychTele[TID_PID_STROJENIE1] = "Param. Strojenia 1";		//wartość parametru strojącego 1
	m_strNazwyZmiennychTele[TID_PID_STROJENIE2] = "Param. Strojenia 2";		//wartość parametru strojącego 2

	m_strNazwyZmiennychTele[TID_TOF_ODLEGLOSC] = "TOF.Odległość [m]";		//odległość w metrach
	m_strNazwyZmiennychTele[TID_TOF_STATUS] = "TOF.Status Pomiaru";		//status pomiaru
	m_strNazwyZmiennychTele[TID_TOF_NOWY_POMIAR] = "TOF.Licznik Pomiarów";	//licznik inkrementowany przy nowym pomiarze
	m_strNazwyZmiennychTele[TID_TOF_SIGMA] = "TOF.Odchylenie std.";	//odchylenie standardowe pomiaru
	m_strNazwyZmiennychTele[TID_TOF_REFLEKT_CELU] = "TOF.Reflekt.celu";		//reflektancja celu
	m_strNazwyZmiennychTele[TID_TOF_NATEZENIE_TLA] = "TOF.Natęż.tła";			//poziom natężenia tła

	m_strNazwyZmiennychTele[TID_LIDAR_ODLEGLOSC] = "Lidar Odległość [m]";	//odległość mierzona lidarem Banewake [m]
	m_strNazwyZmiennychTele[TID_LIDAR_NATEZ_SYGN] = "Lidar Natęż.Sygnału";	//natężenie sygnału odbitej plamki w zakresie 0..65535
	m_strNazwyZmiennychTele[TID_LIDAR_TEMP_CZUJN] = "Lidar Temp.Czujn [K]";	//temperatura czujnika [K]


	for (int n = TID_235; n <= TID_255; n++)
		m_strNazwyZmiennychTele[n] = "-- jeszcze puste --";

	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X0] = "Kalm.Wys.X[0]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X1] = "Kalm.Wys.X[1]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X2] = "Kalm.Wys.X[2]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X3] = "Kalm.Wys.X[3]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X4] = "Kalm.Wys.X[4]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X5] = "Kalm.Wys.X[5]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X6] = "Kalm.Wys.X[6]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X7] = "Kalm.Wys.X[7]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X8] = "Kalm.Wys.X[8]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_X9] = "Kalm.Wys.X[9]";

	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K0] = "Kalm.Wys.K[hc1 -> h]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K1] = "Kalm.Wys.K[hc2 -> h]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K2] = "Kalm.Wys.K[vc1 -> v]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K3] = "Kalm.Wys.K[vc2 -> v]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K4] = "Kalm.Wys.K[a1 -> a]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K5] = "Kalm.Wys.K[a2 -> a]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K6] = "Kalm.Wys.K[hg1 -> h]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K7] = "Kalm.Wys.K[hg2 -> h]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K8] = "Kalm.Wys.K[hl -> h]";
	m_strNazwyZmiennychTele[TID_KALMAN_WYS_K9] = "Kalm.Wys.K[hm -> h]";

	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X0] = "Kalm.Kątów X[0]";	//kwaternion w
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X1] = "Kalm.Kątów X[1]";	//kwaternion x
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X2] = "Kalm.Kątów X[2]";	//kwaternion y
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X3] = "Kalm.Kątów X[3]";	//kwaternion z
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X4] = "Kalm.Kątów X[4]";	//bias żyro 1P
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X5] = "Kalm.Kątów X[5]";	//bias żyro 1Q
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X6] = "Kalm.Kątów X[6]";	//bias żyro 1R
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X7] = "Kalm.Kątów X[7]";	//bias żyro 2P
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X8] = "Kalm.Kątów X[8]";	//bias żyro 2Q
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_X9] = "Kalm.Kątów X[9]";	//bias żyro 2R

	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X0] = "Kalm.Kal.Mag.X[0]";	//kąt obrotu Phi wektora mag
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X1] = "Kalm.Kal.Mag.X[1]";	//kąt obrotu Theta wektora mag
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X2] = "Kalm.Kal.Mag.X[2]";	//kąt obrotu Psi wektora mag
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X3] = "Kalm.Kal.Mag.X[3]";	//bias X magnetometru 1
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X4] = "Kalm.Kal.Mag.X[4]";	//bias Y magnetometru 1
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X5] = "Kalm.Kal.Mag.X[5]";	//bias Z magnetometru 1
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X6] = "Kalm.Kal.Mag.X[6]";	//bias X magnetometru 2
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X7] = "Kalm.Kal.Mag.X[7]";	//bias Y magnetometru 2
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X8] = "Kalm.Kal.Mag.X[8]";	//bias Z magnetometru 2
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X9] = "Kalm.Kal.Mag.X[9]";	//bias X magnetometru 3
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X10] = "Kalm.Kal.Mag.X[10]";	//bias Y magnetometru 3
	m_strNazwyZmiennychTele[TID_KALMAN_KAL_MAG_X11] = "Kalm.Kal.Mag.X[11]";	//bias Z magnetometru 3	

	m_strNazwyZmiennychTele[TID_SYMUL_PREDK_P] = "Symul.predk.kątow P";	//prędkość kątowa P symulacji
	m_strNazwyZmiennychTele[TID_SYMUL_PREDK_Q] = "Symul.predk.kątow Q";	//prędkość kątowa Q symulacji
	m_strNazwyZmiennychTele[TID_SYMUL_PREDK_R] = "Symul.predk.kątow R";	//prędkość kątowa R symulacji
	m_strNazwyZmiennychTele[TID_SYMUL_AKCEL_X] = "Symul.przyspiesz. X";	//składowa przyspieszenia X
	m_strNazwyZmiennychTele[TID_SYMUL_AKCEL_Y] = "Symul.przyspiesz. Y";	//składowa przyspieszenia Y
	m_strNazwyZmiennychTele[TID_SYMUL_AKCEL_Z] = "Symul.przyspiesz. Z";	//składowa przyspieszenia Z
	m_strNazwyZmiennychTele[TID_SYMUL_MAGN_X] = "Symul.pola magnet. X";	//składowa magnetyczna X
	m_strNazwyZmiennychTele[TID_SYMUL_MAGN_Y] = "Symul.pola magnet. Y";	//składowa magnetyczna Y
	m_strNazwyZmiennychTele[TID_SYMUL_MAGN_Z] = "Symul.pola magnet. Z";	//składowa magnetyczna Z
	m_strNazwyZmiennychTele[TID_SYMUL_KAT_PHI] = "Symul.kąt Phi";	//kąt przechylenia uzyskany przez całkowanie prędkosci kątowej P
	m_strNazwyZmiennychTele[TID_SYMUL_KAT_THE] = "Symul.kąt Theta";	//kąt pochylenia uzyskany przez całkowanie prędkosci kątowej Q
	m_strNazwyZmiennychTele[TID_SYMUL_KAT_PSI] = "Symul.kąt Psi";	//kąt odchylenia uzyskany przez całkowanie prędkosci kątowej R

	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KA10] = "Kalm.Kątów.Kacc1[0]";	//wzmocnienie akcelerometru 1
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KA11] = "Kalm.Kątów.Kacc1[1]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KA12] = "Kalm.Kątów.Kacc1[2]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KA20] = "Kalm.Kątów.Kacc2[0]";	//wzmocnienie akcelerometru 2
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KA21] = "Kalm.Kątów.Kacc2[1]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KA22] = "Kalm.Kątów.Kacc2[2]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM10] = "Kalm.Kątów.Kmag1[0]";	//wzmocnienie magnetometru 1
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM11] = "Kalm.Kątów.Kmag1[1]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM12] = "Kalm.Kątów.Kmag1[2]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM20] = "Kalm.Kątów.Kmag2[0]";	//wzmocnienie magnetometru 2
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM21] = "Kalm.Kątów.Kmag2[1]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM22] = "Kalm.Kątów.Kmag2[2]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM30] = "Kalm.Kątów.Kmag3[0]";	//wzmocnienie magnetometru 3
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM31] = "Kalm.Kątów.Kmag3[1]";
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_KM32] = "Kalm.Kątów.Kmag3[2]";

	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YA10] = "Kalm.Kątów.Yacc1[0]";	//innowacja akcelerometru 1 X
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YA11] = "Kalm.Kątów.Yacc1[1]";	//innowacja akcelerometru 1 Y
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YA12] = "Kalm.Kątów.Yacc1[2]";	//innowacja akcelerometru 1 Z
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YA20] = "Kalm.Kątów.Yacc2[0]";	//innowacja akcelerometru 2 X
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YA21] = "Kalm.Kątów.Yacc2[1]";	//innowacja akcelerometru 2 Y
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YA22] = "Kalm.Kątów.Yacc2[2]";	//innowacja akcelerometru 2 Z
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM10] = "Kalm.Kątów.Ymag1[0]";	//innowacja magnetometru 1 X
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM11] = "Kalm.Kątów.Ymag1[1]";	//innowacja magnetometru 1 Y
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM12] = "Kalm.Kątów.Ymag1[2]";	//innowacja magnetometru 1 Z
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM20] = "Kalm.Kątów.Ymag2[0]";	//innowacja magnetometru 2 X
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM21] = "Kalm.Kątów.Ymag2[1]";	//innowacja magnetometru 2 Y
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM22] = "Kalm.Kątów.Ymag2[2]";	//innowacja magnetometru 2 Z
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM30] = "Kalm.Kątów.Ymag3[0]";	//innowacja magnetometru 3 X
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM31] = "Kalm.Kątów.Ymag3[1]";	//innowacja magnetometru 3 Y
	m_strNazwyZmiennychTele[TID_KALMAN_KATOW_YM32] = "Kalm.Kątów.Ymag3[2]";	//innowacja magnetometru 3 Z
}

CAPLSNDoc::~CAPLSNDoc()
{
}

BOOL CAPLSNDoc::OnNewDocument()
{
	if (!CDocument::OnNewDocument())
		return FALSE;

	// TODO: Dodaj tutaj kod ponownego inicjowania
	// (Dokumenty SDI będą ponownie używać tego dokumentu)

	return TRUE;
}




// Serializacja klasy CAPLSNDoc

void CAPLSNDoc::Serialize(CArchive& ar)
{
	CFile file;
	CHAR szBuf[ROZMIAR_BUFORA_ODCZYTU_LOGU];
	uint8_t chRead[ROZMIAR_BUFORA_ODCZYTU_LOGU];
	CString string, strNazwaPliku;
	CFileException ex;
	UINT nOdczytano;
	int nIndeksKropki;
	int nIndeksDronaWRoju = 0;	//zakładam że komunikuję się z jedynym pierwszym dronem w roju
	for (int n = 0; n < 512; n++)
		szBuf[n] = n;

	//ta metoda zapisuje log w firmacie wchar, zawierajacy 2 bajty na znak. To powoduje powstawanie dużych plików, więc stosuję metodę poniżej tej funkcji zapisujacą dane w formacie ansii
	if (ar.IsStoring())		
	{
		//Legenda: nazwy zmiennych
		string.Format(_T("Czas Odbioru;"));
		ar.WriteString(string);		

		string.Format(_T("Sek/256 Wysyłki;"));
		ar.WriteString(string);

		for (size_t z = 0; z < LICZBA_ZMIENNYCH_TELEMETRYCZNYCH; z++)	//indeksowanie po zmiennych			
		{
			if (getKomunikacja().m_cRoj.vWron[nIndeksDronaWRoju].m_sOkresTelemetrii[z] != TEMETETRIA_WYLACZONA)
			{
				string.Format(_T("%s;"), m_strNazwyZmiennychTele[z]);
				ar.WriteString(string);
			}
		}

		getProtokol().m_vDaneTelemetryczne;
		for (size_t r = 0; r < getProtokol().m_vDaneTelemetryczne.size(); r++)	//indeksowanie po liczbie odebranych ramek
		{
			//znacznik czasu odbioru ramki
			string.Format(_T("\n\r%2d:%2d:%2d;"), getProtokol().m_vDaneTelemetryczne[r].tCzas.GetHour(), getProtokol().m_vDaneTelemetryczne[r].tCzas.GetMinute(), getProtokol().m_vDaneTelemetryczne[r].tCzas.GetSecond());
			ar.WriteString(string);
			string.Format(_T("%d;"), getProtokol().m_vDaneTelemetryczne[r].cSubSekunda);	//ułamkowa część sekundy lokalnego czasu APL
			ar.WriteString(string);

			for (size_t z = 0; z < LICZBA_ZMIENNYCH_TELEMETRYCZNYCH; z++)	//indeksowanie po zmiennych
			{
				//zapisuj tylko te dane, które są wysyłane w telemetrii
				if (getKomunikacja().m_cRoj.vWron[nIndeksDronaWRoju].m_sOkresTelemetrii[z] != TEMETETRIA_WYLACZONA)
				{
					string.Format(_T("%.4f;"), getProtokol().m_vDaneTelemetryczne[r].fDane[z]);
					nIndeksKropki = string.Find(_T('.'));
					if (nIndeksKropki)
						string.SetAt(nIndeksKropki, _T(','));
					ar.WriteString(string);
				}
			}
			
		}
	}
	else
	{
		if (file.Open(ar.m_strFileName, CFile::modeRead | CFile::shareDenyWrite, &ex))
		{
			//trzeba znaleźć metodę rozróżniajacą plik logu od pliku mapy i wywołać odpowiednią funkcję
			CString strNazwaPliku = file.GetFileName();
			int nPozyjaKropki = strNazwaPliku.Find(_T("asc"), 0);
			if (strNazwaPliku.Find(_T("asc"), 0) > 0)
			{
				//obsługa pliku mapy
				m_cMapaWysokosciowa.m_bAnalizaNaglowka = TRUE;
				m_cMapaWysokosciowa.m_bPierwszeWażneDane = TRUE;
				m_cMapaWysokosciowa.m_cIndeksZmiennej = 0;
				CArchive ar(&file, CArchive::load, ROZMIAR_BUFORA_ODCZYTU_LOGU, szBuf);				
				if (strNazwaPliku.Find(_T("asc"), 0) > 0)
					do {
						nOdczytano = ar.Read(chRead, ROZMIAR_BUFORA_ODCZYTU_LOGU);
						m_cMapaWysokosciowa.Analizuj(chRead, nOdczytano, &m_stNMT);
					} while (nOdczytano);
					ar.Close();
					m_bOdczytanaMapaNMT = TRUE;
			}

			if (strNazwaPliku.Find(_T("log"), 0) > 0)
			{
				//obsługa pliku logu
				CArchive ar(&file, CArchive::load, ROZMIAR_BUFORA_ODCZYTU_LOGU, szBuf);
				if (strNazwaPliku.Find(_T("log"), 0) > 0)
					do {
						nOdczytano = ar.Read(chRead, ROZMIAR_BUFORA_ODCZYTU_LOGU);
						m_cAnalizatorLogu.Analizuj(chRead, nOdczytano, m_vLog);
					} while (nOdczytano);
					ar.Close();
					m_bOdczytanoLog = TRUE;
			}
			UpdateAllViews(NULL);
		}
	}
}


void CAPLSNDoc::WriteANSI(CFile& file, const CString& str)
{
	CW2A ansi(str, CP_ACP);

	file.Write((LPCSTR)ansi, (UINT)strlen((LPCSTR)ansi));
}


///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na zapis dokumentu. Zapisuje dane telemetryczne w pliku w takim samym formacie jak log na karcie
// Parametry: lpszPathName - nazwa pliku
// zwraca: powodzenie zapisu
///////////////////////////////////////////////////////////////////////////////////////////////////
BOOL CAPLSNDoc::OnSaveDocument(LPCTSTR lpszPathName)
{
	CFile file;
	int nIndeksKropki;
	int nIndeksDronaWRoju = 0;	//zakładam że komunikuję się z jedynym pierwszym dronem w roju

	if (!file.Open(lpszPathName, CFile::modeCreate | CFile::modeWrite | CFile::typeBinary))
		return FALSE;

	CString string;

	//Legenda: nazwy zmiennych
	WriteANSI(file, _T("Czas Odbioru;"));
	WriteANSI(file, _T("Sek/256 Wysyłki;"));

	for (size_t z = 0; z < LICZBA_ZMIENNYCH_TELEMETRYCZNYCH; z++)	//indeksowanie po zmiennych			
	{
		if (getKomunikacja().m_cRoj.vWron[nIndeksDronaWRoju].m_sOkresTelemetrii[z] != TEMETETRIA_WYLACZONA)
		{
			string.Format(_T("%s;"), m_strNazwyZmiennychTele[z]);
			WriteANSI(file, string);
		}
	}

	getProtokol().m_vDaneTelemetryczne;
	for (size_t r = 0; r < getProtokol().m_vDaneTelemetryczne.size(); r++)	//indeksowanie po liczbie odebranych ramek
	{
		//znacznik czasu odbioru ramki
		string.Format(_T("\n\r%2d:%2d:%2d;"), getProtokol().m_vDaneTelemetryczne[r].tCzas.GetHour(), getProtokol().m_vDaneTelemetryczne[r].tCzas.GetMinute(), getProtokol().m_vDaneTelemetryczne[r].tCzas.GetSecond());
		WriteANSI(file, string);
		string.Format(_T("%d;"), getProtokol().m_vDaneTelemetryczne[r].cSubSekunda);	//ułamkowa część sekundy lokalnego czasu APL
		WriteANSI(file, string);

		for (size_t z = 0; z < LICZBA_ZMIENNYCH_TELEMETRYCZNYCH; z++)	//indeksowanie po zmiennych
		{
			//zapisuj tylko te dane, które są wysyłane w telemetrii
			if (getKomunikacja().m_cRoj.vWron[nIndeksDronaWRoju].m_sOkresTelemetrii[z] != TEMETETRIA_WYLACZONA)
			{
				string.Format(_T("%.4f;"), getProtokol().m_vDaneTelemetryczne[r].fDane[z]);
				nIndeksKropki = string.Find(_T('.'));
				if (nIndeksKropki)
					string.SetAt(nIndeksKropki, _T(','));
				WriteANSI(file, string);
			}
		}

	}

	file.Close();
	return TRUE;
}



///////////////////////////////////////////////////////////////////////////////////////////////////
// Reakcja na odczytwczeęniej zapisanego dokumentu. Zapisuje dane telemetryczne w pliku w takim samym formacie jak log na karcie
// Parametry: lpszPathName - nazwa pliku
// zwraca: powodzenie zapisu
///////////////////////////////////////////////////////////////////////////////////////////////////
BOOL CAPLSNDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
	CFile file;
	uint8_t chRead[ROZMIAR_BUFORA_ODCZYTU_LOGU];
	CString string, strNazwaPliku;
	CFileException ex;
	UINT nOdczytano;
	int nIndeksKropki;

	if (!file.Open(lpszPathName, CFile::modeRead | CFile::typeBinary)) 
		return FALSE;

	//trzeba znaleźć metodę rozróżniajacą plik logu od pliku mapy i wywołać odpowiednią funkcję
	strNazwaPliku = file.GetFileName();
	if (strNazwaPliku.Find(_T("asc"), 0) > 0)		//obsługa pliku mapy
	{		
		m_cMapaWysokosciowa.m_bAnalizaNaglowka = TRUE;
		m_cMapaWysokosciowa.m_bPierwszeWażneDane = TRUE;
		m_cMapaWysokosciowa.m_cIndeksZmiennej = 0;
		do
		{
			nOdczytano = file.Read(chRead, ROZMIAR_BUFORA_ODCZYTU_LOGU);
			m_cMapaWysokosciowa.Analizuj(chRead, nOdczytano, &m_stNMT);
		} while (nOdczytano);
		file.Close();
		m_bOdczytanaMapaNMT = TRUE;
	}

	if (strNazwaPliku.Find(_T("log"), 0) > 0)		//obsługa pliku logu
	{
		do 
		{
			nOdczytano = file.Read(chRead, ROZMIAR_BUFORA_ODCZYTU_LOGU);
			m_cAnalizatorLogu.Analizuj(chRead, nOdczytano, m_vLog);
		} while (nOdczytano);
		file.Close();
		m_bOdczytanoLog = TRUE;
	}
	UpdateAllViews(NULL);

	/*ULONGLONG size = file.GetLength();

	if (size > INT_MAX)
		return FALSE;

	std::vector<char> buffer((size_t)size);

	if (size > 0)
		file.Read(buffer.data(), (UINT)size);

	file.Close();

	int nChars = MultiByteToWideChar(CP_ACP, 0,	buffer.data(), (int)size, NULL, 0);

	if (size > 0 && nChars == 0)
		return FALSE;

	CString str;

	LPWSTR p = str.GetBuffer(nChars);

	if (nChars > 0)
		MultiByteToWideChar(CP_ACP, 0, buffer.data(), (int)size, p, nChars);

	str.ReleaseBuffer(nChars);*/

	SetModifiedFlag(FALSE);
	return TRUE;
}



#ifdef SHARED_HANDLERS

// Obsługa miniatur
void CAPLSNDoc::OnDrawThumbnail(CDC& dc, LPRECT lprcBounds)
{
	// Zmodyfikuj ten kod pod kątem rysowania danych dokumentu
	dc.FillSolidRect(lprcBounds, RGB(255, 255, 255));

	CString strText = _T("TODO: implement thumbnail drawing here");
	LOGFONT lf;

	CFont* pDefaultGUIFont = CFont::FromHandle((HFONT) GetStockObject(DEFAULT_GUI_FONT));
	pDefaultGUIFont->GetLogFont(&lf);
	lf.lfHeight = 36;

	CFont fontDraw;
	fontDraw.CreateFontIndirect(&lf);

	CFont* pOldFont = dc.SelectObject(&fontDraw);
	dc.DrawText(strText, lprcBounds, DT_CENTER | DT_WORDBREAK);
	dc.SelectObject(pOldFont);
}

// Obsługa procedur obsługi wyszukiwania
void CAPLSNDoc::InitializeSearchContent()
{
	CString strSearchContent;
	// Ustaw zawartość wyszukiwania na podstawie danych dokumentu.
	// Części zawartości powinny być rozdzielone znakami „;”

	// Na przykład: strSearchContent = _T("point;rectangle;circle;ole object;");
	SetSearchContent(strSearchContent);
}

void CAPLSNDoc::SetSearchContent(const CString& value)
{
	if (value.IsEmpty())
	{
		RemoveChunk(PKEY_Search_Contents.fmtid, PKEY_Search_Contents.pid);
	}
	else
	{
		CMFCFilterChunkValueImpl *pChunk = nullptr;
		ATLTRY(pChunk = new CMFCFilterChunkValueImpl);
		if (pChunk != nullptr)
		{
			pChunk->SetTextValue(PKEY_Search_Contents, value, CHUNK_TEXT);
			SetChunkValue(pChunk);
		}
	}
}

#endif // SHARED_HANDLERS

// Diagnostyka klasy CAPLSNDoc

#ifdef _DEBUG
void CAPLSNDoc::AssertValid() const
{
	CDocument::AssertValid();
}

void CAPLSNDoc::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}
#endif //_DEBUG


// Polecenia CAPLSNDoc


