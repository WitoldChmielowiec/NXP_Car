/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2025
 * Authors: Kacper Cwiokowski
 *
 * @file camera.hpp
 * @brief Algorytm przetwarzania obrazu 1D z kamery liniowej: śledzenie linii, przejścia i detekcja wzorca.
 *
 * W prostych słowach:
 * To jest „wzrok” samochodu. Dostaje jednowymiarowy pasek 128 pomiarów jasności z kamery
 * i odpowiada na trzy pytania:
 * 1. Gdzie znajduje się środek toru (w lewo czy w prawo od osi auta)?
 * 2. Ile razy na obrazie jasność przeskoczyła między czarnym a białym (np. pasy/skrzyżowania)?
 * 3. Czy aktualny obraz przypomina specjalny wzorzec (np. strefę stopu / metę)?
 */

#include "NXP_encoder.hpp"
#include "NXP_Params.hpp"
#include "motor.hpp"

#include <cstddef>
#include <stdbool.h>
#include <stdint.h>

#define brightnessCut 0 ///< Nieużywana stała historyczna (zastąpiona parametrem `crossingsCut` w `NXP_Params`).

#pragma once

/**
 * @class Algorithm
 * @brief Realizuje analizę 128-pikselowej klatki z kamery liniowej oraz informuje dyferencjał o wzorcu.
 *
 * W prostych słowach:
 * Klasa pamięta stan pomiędzy kolejnymi klatkami (np. gdzie poprzednio były linie,
 * jaka była średnia jasność i jak długo trwa bieg), dzięki czemu obraz nie „skacze”
 * i algorytm nie gubi się przy chwilowych zakłóceniach oświetlenia.
 */
class Algorithm {
	private:
    	bool                    initialized          = false; ///< Historyczna flaga inicjalizacji (obecnie nieużywana).
    	constexpr static int    lineSearchOffset     = 10;    ///< Margines (w pikselach) wokół poprzedniego środka, od którego szukamy krawędzi.
    	constexpr static size_t cameraBufferWith     = 128;   ///< Rozdzielczość pozioma kamery liniowej (uwaga: literówka w nazwie `With`).
    	constexpr static int    halfCameraBufferWith = cameraBufferWith / 2; ///< Połowa szerokości obrazu (indeks 64 = geometryczny środek).

    	uint16_t                smoothedData[128]    = {0}; ///< Bufor klatki po wygładzeniu 3-punktowym filtrem `[1,5,1]/7` dla korelacji.
    	uint32_t                brightness           = 0;   ///< Średnia jasność bieżącej klatki (próg detekcji krawędzi linii).
		uint32_t 				brightnessCrossThreshold = 0; ///< Dynamiczny próg jasności używany przez `findCrossings()`.
    	uint32_t                brightnessMean 	  	 = 0;   ///< Długookresowa średnia jasność (filtr EMA z `brightness`).
   		uint8_t                 crossings            = 0;   ///< Liczba wykrytych stabilnych przejść ciemne<->jasne w ostatniej klatce.
   		uint32_t                leftLinePosition     = 0;   ///< Wykryta krawędź skanowana od indeksu 127 w dół (prawa strona obrazu — patrz komentarz w `camera.cpp`).
		uint32_t                rightLinePosition    = cameraBufferWith; ///< Wykryta krawędź skanowana od indeksu 0 w górę (lewa strona obrazu).
		uint32_t                leftLineRange        = halfCameraBufferWith; ///< Dolna granica skanowania dla `leftLinePosition`.
		uint32_t                rightLineRange       = halfCameraBufferWith; ///< Górna granica skanowania dla `rightLinePosition`.
		uint32_t                position             = halfCameraBufferWith; ///< Suma indeksów obu krawędzi (`left + right`).
		float                   adjustedPosition     = halfCameraBufferWith; ///< Odchyłka środka toru od indeksu 64 (zakres ok. [-64, +64]).
		float                   filteredPosition     = halfCameraBufferWith; ///< Końcowa pozycja po offsecie i filtrze EMA (zwracana do sterowania).

		uint16_t				filteredData[128]      = {0}; ///< Klatka po czasowym filtrze EMA (używana do detekcji przejść i wzorców).

		NXP_Encoder& encoderLeft;  ///< Referencja do lewego enkodera (zachowana pod przyszłe uzależnienie od prędkości).
		NXP_Encoder& encoderRight; ///< Referencja do prawego enkodera.
		
		Differential& differential; ///< Referencja do dyferencjału — zgłaszamy mu wykrycie wzorca stopu.
		NXP_Params& params;         ///< Referencja do centralnych parametrów strojenia.

		uint32_t algorithmStartTime = 0; ///< Znacznik czasu startu biegu [ms].

		uint64_t patternTimeIterator = 0; ///< Licznik przetworzonych klatek służący do odmierzania blokady detekcji wzorca.

		uint32_t patternsAmount = 0;  ///< Historyczny licznik wzorców (nieużywany).
		bool patternDetected = false; ///< Flaga informująca, czy w bieżącej klatce wzorzec został wykryty.
		uint32_t patternsStartTime = 0; ///< Czas rozpoczęcia bieżącej detekcji wzorca [ms].

		/**
		 * @brief Wykrywa wzorzec referencyjny na torze metodą znormalizowanej korelacji Pearsona.
		 * @param data Wskaźnik do przefiltrowanej klatki 128 px (`filteredData`).
		 * @param currentMillis Aktualny czas systemowy [ms].
		 * @return `true` w momencie potwierdzenia zdarzenia wzorca.
		 *
		 * W prostych słowach:
		 * Porównuje kształt sygnału z kamery z zapisanym „szablonem” specjalnego znaku na torze
		 * i sprawdza, czy jednocześnie widać co najmniej 5 skoków jasności.
		 */
		bool findPatterns(uint16_t* data, uint32_t currentMillis);

		/**
		 * @brief Zlicza stabilne przejścia ciemne<->jasne w klatce kamery.
		 * @param data Wskaźnik do przefiltrowanej klatki 128 px.
		 * @return Obecnie zawsze `false` — wynik zapisywany jest w polu `crossings`.
		 *
		 * W prostych słowach:
		 * Liczy „paski” (zmiany koloru z ciemnego na jasny i odwrotnie), żeby odróżnić
		 * zwykłe dwie linie toru od np. szachownicy lub linii stopu.
		 */
		bool findCrossings(uint16_t* data);

  public:
    /**
     * @brief Konstruktor algorytmu kamery.
     *
     * W prostych słowach:
     * Podpina algorytm do enkoderów, sterownika napędu (`differential`) i ustawień (`params`).
     */
    Algorithm(NXP_Encoder& encoderLeft, NXP_Encoder& encoderRight, Differential& differential, NXP_Params& params) : encoderLeft(encoderLeft), encoderRight(encoderRight), differential(differential), params(params) {};

    /**
     * @brief Analizuje pojedynczą klatkę z kamery i zwraca wygładzoną odchyłkę od środka toru.
     * @param data Surowy bufor 128 próbek 16-bitowych z `HSADC0`.
     * @param currentMillis Aktualny czas systemowy [ms].
     * @return Przefiltrowana pozycja linii względem środka obrazu.
     *
     * W prostych słowach:
     * Główna funkcja „oka” samochodu — woła ją pętla główna dla każdej nowej klatki.
     * Zwraca liczbę mówiącą, jak bardzo i w którą stronę trzeba skręcić koła.
     */
    float    calculatePosition(uint16_t* data, uint32_t currentMillis);

    /** @brief Zwraca średnią jasność ostatniej klatki (próg dla krawędzi toru). */
    uint32_t getBrightness() const { return brightness; }
    /** @brief Zwraca aktualny dynamiczny próg jasności używany w detekcji przejść. */
	uint32_t getBrightnessCrossThreshold() const { return brightnessCrossThreshold; }
    /** @brief Zwraca indeks krawędzi `leftLinePosition` (wysyłany w telemetrii). */
	uint32_t getLeftLinePosition() const { return leftLinePosition; }
    /** @brief Zwraca indeks krawędzi `rightLinePosition` (wysyłany w telemetrii). */
	uint32_t getRightLinePosition() const { return rightLinePosition; }

    /** @brief Zwraca liczbę wykrytych przejść ciemne<->jasne w ostatniej klatce. */
	uint8_t getCrossings() const { return crossings; }
    /** @brief Zwraca `true`, jeśli obecnie wykryto wzorzec na torze. */
	bool isPatternDetected() const { return patternDetected; }

    /**
     * @brief Czyści flagi wykrytego wzorca zarówno w algorytmie, jak i w dyferencjale.
     * @param currentMillis Aktualny czas systemowy [ms].
     *
     * W prostych słowach:
     * Resetuje pamięć o poprzednim zatrzymaniu, żeby można było bezpiecznie rozpocząć nowy przejazd.
     */
	void clearPatterns(uint32_t currentMillis);

    /**
     * @brief Zapisuje czas startu algorytmu i zeruje licznik klatek blokady wzorca.
     * @param currentMillis Aktualny czas systemowy [ms].
     *
     * W prostych słowach:
     * Uruchamia stoper ochronny na początku jazdy, żeby auto nie szukało wzorca stopu
     * zaraz po ruszeniu z miejsca.
     */
	void setAlgorithmStartTime(uint32_t currentMillis);

    /** @brief Zeruje licznik klatek używany do odmierzania `patternDetectTimeoutMs`. */
	void resetPatternIterator() { patternTimeIterator = 0;  }
};