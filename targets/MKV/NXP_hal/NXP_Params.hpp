/**
 * @file NXP_Params.hpp
 * @brief Centralny kontener wszystkich strojalnych parametrów jazdy, algorytmu kamery i sterowania.
 *
 * W prostych słowach:
 * To jest „panel ustawień” całego samochodu zebrany w jednym miejscu. Zamiast szukać
 * liczb rozrzuconych po dziesięciu plikach, wszystkie najważniejsze pokrętła — prędkość,
 * czułość skrętu, parametry PID, progi rozpoznawania wzorca czy częstotliwość kamery —
 * trzymane są tutaj. Menu na wyświetlaczu oraz komendy po UART zmieniają właśnie te pola.
 */

#include "NXP_PIT.hpp"
#include "algorithms/pid.hpp"

#pragma once

/**
 * @class NXP_Params
 * @brief Przechowuje aktualne nastawy algorytmów oraz udostępnia gettery i settery.
 *
 * W prostych słowach:
 * Jedna instancja tej klasy żyje w `Kitty` i jest przekazywana przez referencję do menu,
 * algorytmu kamery i dyferencjału. Dzięki temu zmiana parametru z przycisku albo przez
 * Bluetooth/UART zaczyna działać natychmiast.
 */
class NXP_Params {
  private:
    /// Dzielnik odchyłki pozycji przed wysłaniem do serwa: `servoPos = -(position / servoDivider)`.
    /// W prostych słowach: im mniejsza liczba, tym bardziej nerwowo i ostro skręcają koła.
    float servoDivider = 19.0f;

    /// Współczynnik filtru wykładniczego EMA dla wyznaczonej pozycji linii (0..1).
    /// W prostych słowach: bliżej 1 = szybsza reakcja, bliżej 0 = mocniejsze wygładzanie szumu.
    float algorithmFilterAlpha = 0.7f;

    /// Minimalny współczynnik korelacji Pearsona potrzebny do uznania wzorca na torze.
    /// W prostych słowach: jak bardzo obraz z kamery musi przypominać wzorzec mety/stopu (max 1.0).
    float patternCorrelationThreshold = 0.58f;

    /// Docelowa prędkość obrotowa kół na prostej [RPM].
    /// W prostych słowach: jak szybko samochód chce jechać, gdy jedzie prosto.
    uint32_t startRPM = 3800;

    /// Dzielnik hamowania obu kół w zakręcie (mniejsza wartość = mocniejsze zwalnianie).
    float brakeAll = 19.0f;
    /// Dzielnik różnicowania prędkości między kołami w zakręcie (mniejsza wartość = mocniejszy dyferencjał).
    float brakeOne = 19.5f;

    /// Minimalny współczynnik prędkości obu kół w zakręcie (dolne ograniczenie `brakeComponent`).
    /// W prostych słowach: nie pozwala zwolnić poniżej np. 55% prędkości z prostej.
    float brakeClamp = 0.55f;
    /// Minimalny współczynnik różnicowy dla koła wewnętrznego (dolne ograniczenie `diffComponent`).
    float diffClamp = 0.0f;

    /// Maksymalna redukcja prędkości wewnętrznego koła w zakręcie [RPM].
    /// W prostych słowach: pomaga „dociągnąć” auto do zakrętu, spowalniając wewnętrzne koło.
    uint32_t rpmOffset = 750;

    /// Nastawy regulatorów PID obu silników napędowych.
    float pidKp = 2.0f;     ///< Siła reakcji proporcjonalnej.
    float pidKi = 0.00659f; ///< Siła członu całkującego.
    float pidKd = 0.01f;    ///< Siła członu różniczkującego.

    /// Mnożnik średniej jasności wyznaczający próg dla detekcji przejść (`findCrossings`).
    float crossingsBrightnessMultiplier = 1.0f;
    /// Współczynnik filtru EMA aktualizującego długookresową średnią jasność (`brightnessMean`).
    float brightnessMeanAlpha = 0.3f;
    /// Liczba pikseli ignorowanych z lewej i prawej krawędzi klatki przy liczeniu przejść.
    uint8_t crossingsCut = 0;

    /// Współczynnik filtru EMA nakładanego piksel po pikselu na klatkę przed detekcją przejść i wzorców.
    float cameraCrossingFilterAlpha = 0.5f;

    /// Częstotliwość przerwania `PIT0` taktującego kamerę liniową [Hz].
    /// Przy 50 kHz kamera daje ok. 186-189 klatek na sekundę.
    uint32_t cameraPitFrequency = 50000;

    /// Stałe przesunięcie korygujące pozycję linii (kompensuje lekko krzywy montaż kamery lub obiektywu).
    float algorithmOffset = 1.7f;

    /// Czas od startu biegu, przez który detekcja wzorca pozostaje wyłączona [ms].
    /// W prostych słowach: chroni przed przypadkowym zatrzymaniem tuż po ruszeniu z linii startu.
		uint32_t patternDetectTimeoutMs = 1500;

    /// Globalny przełącznik pozwalający całkowicie wyłączyć zatrzymywanie po wykryciu wzorca.
    bool isPatternStopEnabled = true; 

    /// Flaga zezwalająca na obsługę przychodzących komend RX na `UART0` (`uartCallback`).
    bool uartEnabled = true;

  public:
    /** @brief Domyślny konstruktor inicjalizujący wszystkie parametry wartościami startowymi. */
    NXP_Params() {}

    /** @brief Zwraca dzielnik skrętu serwa. W prostych słowach: jak mocno pozycja linii przekłada się na skręt kół. */
    float getServoDivider() const { return servoDivider; }
    /** @brief Ustawia dzielnik skrętu serwa. */
    void  setServoDivider(float divider) { servoDivider = divider; }

    /** @brief Zwraca współczynnik EMA pozycji linii. */
    float getAlgorithmFilterAlpha() const { return algorithmFilterAlpha; }
    /** @brief Ustawia współczynnik EMA pozycji linii. */
    void  setAlgorithmFilterAlpha(float alpha) { algorithmFilterAlpha = alpha; }

    /** @brief Zwraca próg korelacji Pearsona dla detekcji wzorca. */
    float getPatternCorrelationThreshold() const { return patternCorrelationThreshold; }
    /** @brief Ustawia próg korelacji Pearsona dla detekcji wzorca. */
    void  setPatternCorrelationThreshold(float threshold) { patternCorrelationThreshold = threshold; }

    /** @brief Zwraca docelowe obroty silników na prostej [RPM]. */
    uint32_t getStartRPM() const { return startRPM; }
    /** @brief Ustawia docelowe obroty silników na prostej [RPM]. */
    void     setStartRPM(uint32_t rpm) { startRPM = rpm; }

    /** @brief Zwraca dzielnik hamowania obu kół w zakręcie. */
    float getBrakeAll() const { return brakeAll; }
    /** @brief Ustawia dzielnik hamowania obu kół w zakręcie. */
    void  setBrakeAll(float value) { brakeAll = value; }

    /** @brief Zwraca dzielnik różnicowania prędkości kół w zakręcie. */
    float getBrakeOne() const { return brakeOne; }
    /** @brief Ustawia dzielnik różnicowania prędkości kół w zakręcie. */
    void  setBrakeOne(float value) { brakeOne = value; }

    /** @brief Zwraca dolny limit współczynnika prędkości w zakręcie. */
    float getBrakeClamp() const { return brakeClamp; }
    /** @brief Ustawia dolny limit współczynnika prędkości w zakręcie. */
    void  setBrakeClamp(float value) { brakeClamp = value; }

    /** @brief Zwraca dolny limit współczynnika dyferencjału. */
    float getDiffClamp() const { return diffClamp; }
    /** @brief Ustawia dolny limit współczynnika dyferencjału. */
    void  setDiffClamp(float value) { diffClamp = value; }

    /** @brief Zwraca maksymalny spadek obrotów wewnętrznego koła [RPM]. */
    uint32_t getRPMOffset() const { return rpmOffset; }
    /** @brief Ustawia maksymalny spadek obrotów wewnętrznego koła [RPM]. */
    void     setRPMOffset(uint32_t rpm) { rpmOffset = rpm;  }

    /** @brief Zwraca aktualne wzmocnienie Kp regulatorów silników. */
    float getPidKp() const { return pidKp; }
    /**
     * @brief Ustawia Kp jednocześnie w parametrach oraz w obu aktywnych regulatorach PID kół.
     *
     * W prostych słowach:
     * Sama zmiana liczby w `NXP_Params` nie wystarczyłaby, bo regulatory mają własne kopie
     * wzmocnień — dlatego ta metoda aktualizuje naraz oba koła i zapisuje nową wartość.
     */
    void  setPidKp(float kp, PID& pidLeft, PID& pidRight) { 
        pidLeft.setKp(kp);
        pidRight.setKp(kp);
        pidKp = kp;
    }

    /** @brief Zwraca aktualne wzmocnienie Ki regulatorów silników. */
    float getPidKi() const { return pidKi; }
    /**
     * @brief Ustawia Ki jednocześnie w parametrach oraz w obu aktywnych regulatorach PID kół.
     *
     * W prostych słowach:
     * Działa tak samo jak `setPidKp`, tylko dla członu całkującego I.
     */
    void  setPidKi(float ki, PID& pidLeft, PID& pidRight) { 
        pidLeft.setKi(ki);
        pidRight.setKi(ki);
        pidKi = ki;
    }

    /** @brief Zwraca mnożnik średniej jasności dla progu detekcji przejść. */
    float getCrossingsBrightnessMultiplier() const { return crossingsBrightnessMultiplier; }
    /** @brief Ustawia mnożnik średniej jasności dla progu detekcji przejść. */
    void  setCrossingsBrightnessMultiplier(float multiplier) { crossingsBrightnessMultiplier = multiplier; }

    /** @brief Zwraca współczynnik EMA średniej jasności obrazu. */
    float getBrightnessMeanAlpha() const { return brightnessMeanAlpha; }
    /** @brief Ustawia współczynnik EMA średniej jasności obrazu. */
    void  setBrightnessMeanAlpha(float alpha) { brightnessMeanAlpha = alpha; }

    /** @brief Zwraca margines brzegowy (w pikselach) wycinany w detekcji przejść. */
    uint8_t getCrossingsCut() const { return crossingsCut; }
    /** @brief Ustawia margines brzegowy (w pikselach) wycinany w detekcji przejść. */
    void  setCrossingsCut(uint8_t cut) { crossingsCut = cut; }

    /** @brief Zwraca współczynnik EMA filtrujący sygnał kamery przed detekcją przejść/wzorca. */
    float getCameraCrossingFilterAlpha() const { return cameraCrossingFilterAlpha; }
    /** @brief Ustawia współczynnik EMA filtrujący sygnał kamery przed detekcją przejść/wzorca. */
    void  setCameraCrossingFilterAlpha(float alpha) { cameraCrossingFilterAlpha = alpha; }

    /** @brief Zwraca częstotliwość przerwania PIT0 taktującego kamerę [Hz]. */
    uint32_t getCameraPitFrequency() const { return cameraPitFrequency; }
    /**
     * @brief Zapisuje nową częstotliwość kamery i od razu przeładowuje timer sprzętowy `PIT0`.
     *
     * W prostych słowach:
     * Nie tylko zapamiętuje nową prędkość pracy kamery, ale natychmiast przestawia jej
     * zegar sprzętowy, więc zmiana jest widoczna od razu.
     */
    void     setCameraPitFrequency(NXP_PIT &pit, uint32_t frequency) { cameraPitFrequency = frequency; pit.setFrequency(frequency); }

    /** @brief Zwraca stały offset korygujący pozycję środka linii. */
    float getAlgorithmOffset() const { return algorithmOffset; }
    /** @brief Ustawia stały offset korygujący pozycję środka linii. */
    void  setAlgorithmOffset(float offset) { algorithmOffset = offset; }

    /** @brief Zwraca czas blokady detekcji wzorca po starcie [ms]. */
    uint32_t getPatternDetectTimeoutMs() const { return patternDetectTimeoutMs; }
    /** @brief Ustawia czas blokady detekcji wzorca po starcie [ms]. */
    void     setPatternDetectTimeoutMs(uint32_t timeout) { patternDetectTimeoutMs = timeout; }

    /** @brief Informuje, czy zatrzymywanie po wykryciu wzorca jest włączone. */
    bool getIsPatternStopEnabled() const { return isPatternStopEnabled; }
    /** @brief Włącza lub wyłącza zatrzymywanie po wykryciu wzorca. */
    void setIsPatternStopEnabled(bool enabled) { isPatternStopEnabled = enabled; }

    /** @brief Zwraca aktualne wzmocnienie Kd regulatorów silników. */
    float getPidKd() const { return pidKd; }
    /**
     * @brief Ustawia Kd jednocześnie w parametrach oraz w obu aktywnych regulatorach PID kół.
     *
     * W prostych słowach:
     * Aktualizuje tłumienie D naraz w obiekcie parametrów i w obu regulatorach kół.
     */
    void  setPidKd(float kd, PID& pidLeft, PID& pidRight) { 
        pidLeft.setKd(kd);
        pidRight.setKd(kd);
        pidKd = kd;
    }

    /** @brief Informuje, czy odbieranie komend strojenia przez UART0 jest aktywne. */
    bool getUartEnabled() { return uartEnabled; }
    /** @brief Włącza lub wyłącza obsługę przychodzących komend na UART0. */
    void setUartEnabled(bool enabled) { uartEnabled = enabled; }

};