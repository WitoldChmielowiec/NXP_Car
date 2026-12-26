/**
 * @file NXP_SR04.cpp
 * @brief Implementacja sterownika ultradźwiękowego czujnika odległości HC-SR04.
 *
 * W prostych słowach:
 * Zawiera logikę „radaru” opartą na dwóch przerwaniach: timera PIT (co 10 µs) oraz
 * zboczy sygnału `ECHO`. Dzięki temu autko płynnie sprawdza, czy przed nim nie ma przeszkody.
 */
#include "NXP_SR04.hpp"

/// Globalny wskaźnik na jedyną aktywną instancję `NXP_SR04` (dla funkcji statycznych ISR).
NXP_SR04* NXP_SR04::instance = nullptr;

/**
 * @brief Tworzy obiekt sterownika czujnika i konfiguruje PIT na 100 kHz (okres 10 µs).
 * @param trigger Pin GPIO podłączony do wejścia TRIG.
 * @param echo Pin GPIO podłączony do wyjścia ECHO.
 * @param pitChannel Kanał timera PIT dedykowany temu czujnikowi.
 *
 * W prostych słowach:
 * Wiąże piny czujnika z kanałem timera PIT, który będzie tykał dokładnie co 10 mikrosekund
 * (`1 / 100000 Hz = 10 µs`).
 */
NXP_SR04::NXP_SR04(NXP_GPIO trigger, NXP_GPIO echo, NXP_PIT::CHANNEL pitChannel) :
    triggerPin(trigger),
    echoPin(echo),
    pitTimer(pitChannel,
             100000, // 100 kHz => 1 tick = 10 µs
             NXP_SR04::pitCallback,
             nullptr) {}

/**
 * @brief Statyczna funkcja pośrednicząca wywoływana z przerwania PIT.
 *
 * W prostych słowach:
 * Przekierowuje tyknięcie timera do metody `pitHandler()` istniejącego obiektu czujnika.
 */
void NXP_SR04::pitCallback(uint32_t*) {
    if (instance) instance->pitHandler();
}

/**
 * @brief Statyczna funkcja pośrednicząca wywoływana z przerwania GPIO (ECHO).
 *
 * W prostych słowach:
 * Przekierowuje zmianę stanu na pinie ECHO do metody `echoHandler()` istniejącego obiektu.
 */
void NXP_SR04::echoCallback() {
    if (instance) instance->echoHandler();
}

/**
 * @brief Rejestruje instancję dla ISR, inicjalizuje piny GPIO oraz uruchamia timer PIT.
 *
 * W prostych słowach:
 * Ustawia TRIG w stan niski (spoczynkowy), przygotowuje pin ECHO i włącza zegar pomiarowy.
 */
void NXP_SR04::init() {
    instance = this;

    triggerPin.init();
    triggerPin.reset(); // Stan początkowy TRIG = 0 (brak impulsu).

    echoPin.init();

    pitTimer.init();
}

/**
 * @brief Obsługa przerwania timera PIT co 10 µs: automat wyzwalania TRIG oraz kontrola timeoutu.
 *
 * W prostych słowach:
 * Co 10 mikrosekund zwiększa licznik czasu. Po odczekaniu 50 ms (`5000 * 10 µs`) wystawia
 * wysoki impuls na TRIG na 10 µs (`1` tick), aby czujnik wysłał serię ultradźwięków.
 * Dodatkowo pilnuje, czy echo nie trwa za długo (40 ms = `4000` ticków).
 *
 * @warning **Rozbieżność między oryginalnym komentarzem a kodem:**
 * - Komentarz przy `delayTicks >= 5000` mówi `30 ms`, ale przy kroku 10 µs wartość `5000`
 *   oznacza w rzeczywistości **50 ms** (`5000 * 10 µs = 50 000 µs`).
 * - Komentarz przy `timeoutTicks` mówi `echoTimeotMs = 25 ms → 2500 ticków`, ale w pliku
 *   nagłówkowym pole `echoTimeotMs` ma wartość **40** (`40 * 100 = 4000` ticków = **40 ms**).
 * - Stara notatka o `2ms` i `34cm` również jest nieaktualna (50 ms wystarcza na pełny zasięg HC-SR04).
 */
// note that with 2ms between pulses we can measure up to 34cm!
void NXP_SR04::pitHandler() {
    ticks10us  = ticks10us + 1;
    delayTicks = delayTicks + 1;

    // Automat stanów sygnału TRIG: oczekiwanie na odstęp -> impuls 10 µs -> powrót.
    if (!pulseActive) {
        if (delayTicks >= 5000) { // UWAGA: 5000 * 10 µs = 50 ms (stary komentarz mówił 30 ms).
            triggerPin.set();
            pulseActive = true;

            pulseTicks = 0;
            delayTicks = 0;
        }
    } else {
        pulseTicks = pulseTicks + 1;

        if (pulseTicks >= 1) { // 1 * 10 µs = 10 µs (minimalna szerokość impulsu TRIG dla HC-SR04).
            triggerPin.reset();
            pulseActive = false;
        }
    }

    if (echoWaiting) {
        uint64_t now = ticks10us;

        uint64_t elapsed = (now >= echoStartTick) ? (now - echoStartTick) : 0;

        // 1 ms = 100 ticków (bo 100 * 10 µs = 1000 µs).
        // UWAGA: echoTimeotMs w .hpp wynosi 40 ms -> 4000 ticków (stary komentarz mówił 25 ms / 2500).
        uint64_t timeoutTicks = echoTimeotMs * 100;

        if (elapsed > timeoutTicks) {
            // Timeout = brak odbicia / przeszkoda poza zasięgiem czujnika.
            echoWaiting = false;
            distanceMm  = 0xFFFF; // Wartość specjalna oznaczająca brak echa.
            dataReady   = true;
        }
    }
}

/**
 * @brief Obsługa przerwania zewnętrznego pinu ECHO (zbocze narastające i opadające).
 *
 * Przelicza długość impulsu w µs (`delta * 10`) na odległość w mm wg wzoru
 * `(us * 10 + 29) / 58`. Ponieważ prędkość dźwięku to ok. 343 m/s (0,343 mm/µs),
 * droga w obie strony trwa ~5,83 µs na każdy milimetr (przybliżenie: `1 cm ≈ 58 µs`,
 * więc `mm ≈ us * 10 / 58`). Dodanie `29` (połowy z `58`) realizuje zaokrąglenie do najbliższego mm.
 *
 * W prostych słowach:
 * Mierzy, jak długo linia ECHO była w stanie wysokim. Ignoruje bardzo krótkie szpilki
 * (krótsze niż 50 µs, czyli zakłócenia), a normalny impuls zamienia na milimetry.
 *
 * @warning Na 32-bitowym mikrokontrolerze ARM Cortex-M odczyt 64-bitowych zmiennych
 * `ticks10us` / `echoStart` / `echoEnd` nie jest atomowy — jeśli przerwanie PIT wywłaszczy
 * `echoHandler()` w środku odczytu, możliwy jest przekłamany pomiar.
 */
void NXP_SR04::echoHandler() {
    bool     state = echoPin.get();
    uint64_t now   = ticks10us;

    if (state) {
        // Zbocze narastające — początek impulsu echa.
        echoStart     = now;
        echoStartTick = now;
        echoWaiting   = true;
    } else {
        // Zbocze opadające — koniec impulsu echa.
        echoEnd     = now;
        echoWaiting = false;

        uint64_t delta = (echoEnd >= echoStart) ? (echoEnd - echoStart) : 0;

        // Filtr zakłóceń: odrzuć impulsy krótsze niż 5 ticków (50 µs ≈ 8,6 mm).
        if (delta == 0 || delta < 5) return;

        uint32_t us = delta * 10;             // Przeliczenie ticków 10 µs na mikrosekundy.
        distanceMm  = (us * 10 + 29) / 58;    // Przeliczenie na mm z zaokrągleniem (+ 29 = 58 / 2).

        dataReady = true;
    }
}

/**
 * @brief Zwraca ostatnią zmierzoną odległość w milimetrach i resetuje flagę `dataReady`.
 * @return Odległość w mm lub `0xFFFF`, gdy wystąpił timeout.
 *
 * W prostych słowach:
 * Pozwala programowi autka pobrać odległość do przeszkody i odznacza ją jako odczytaną.
 */
uint16_t NXP_SR04::getDistanceMm() {
    dataReady = false;
    return distanceMm;
}

/**
 * @brief Informuje, czy dostępny jest nowy nieodczytany pomiar odległości.
 * @return `true` gdy gotowy jest nowy wynik (lub timeout), w przeciwnym razie `false`.
 *
 * W prostych słowach:
 * Sprawdza, czy czujnik zdążył już zmierzyć nową odległość od ostatniego sprawdzenia.
 */
bool NXP_SR04::isReady() { return dataReady; }
