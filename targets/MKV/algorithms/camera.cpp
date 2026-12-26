/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2025
 * Authors: Kacper Cwiokowski
 *
 * @file camera.cpp
 * @brief Implementacja algorytmu śledzenia linii, zliczania przejść i korelacyjnej detekcji wzorca.
 *
 * W prostych słowach:
 * Ten plik bierze surową tablicę 128 liczb z kamery liniowej (gdzie mała liczba oznacza
 * ciemny kolor / czarną linię, a duża liczba jasne tło) i przekształca ją na:
 * - wygładzoną odchyłkę od środka toru dla serwa i dyferencjału,
 * - liczbę przejść między czarnym a białym,
 * - informację, czy auto właśnie przejechało nad specjalnym wzorcem stopu.
 */

#include "camera.hpp"
#include "motor.hpp"


/**
 * @brief Przetwarza pojedynczą klatkę 128 px i zwraca przefiltrowaną pozycję środka toru.
 * @param data Wskaźnik do surowego bufora 128 próbek jasności z przetwornika HSADC.
 * @param currentMillis Aktualny czas systemowy [ms].
 * @return Wygładzona odchyłka toru od środka kadru (po dodaniu `algorithmOffset`).
 *
 * W prostych słowach:
 * Krok po kroku: liczy średnią jasność zdjęcia, szuka ciemnej linii po obu stronach
 * poprzedniego środka, wyznacza nowy środek i delikatnie go wygładza (filtr EMA),
 * żeby koła nie drgały. Na końcu przygotowuje wygładzony obraz do szukania pasów i wzorców.
 */
float Algorithm::calculatePosition(uint16_t* data, uint32_t currentMillis) {
    // 1. Średnia jasność bieżącej klatki — służy jako adaptacyjny próg „co jest czarne”.
    brightness = 0;

    for (size_t i = 0; i != cameraBufferWith; i++) brightness += data[i];
    brightness /= cameraBufferWith;

    // 2. Długookresowa średnia jasności (filtr wykładniczy EMA), stabilniejsza od pojedynczej klatki.
    brightnessMean = (brightnessMean * (1.0f - params.getBrightnessMeanAlpha())) + (brightness * params.getBrightnessMeanAlpha());

    // 3. Wyszukiwanie krawędzi po stronie indeksów 0..środek (uwaga: nazwy left/right są
    // odwrócone względem kolejności pikseli, co kompensuje znak minus przy sterowaniu serwem).
    // Pętla idzie od krawędzi do środka, więc zapisuje OSTATNI ciemny piksel najbliżej toru.
    rightLineRange = ((position / 2) - lineSearchOffset);

    for (size_t i = 0; i != rightLineRange; i++)
        if (data[i] < brightness) rightLinePosition = i;

    // 4. Wyszukiwanie drugiej krawędzi od indeksu 127 w stronę środka.
    leftLineRange = ((position / 2) + lineSearchOffset);

    for (size_t i = (cameraBufferWith - 1); i != leftLineRange; i--)
        if (data[i] < brightness) leftLinePosition = i;

    // 5. Wyznaczenie środka między znalezionymi liniami i przesunięcie do układu [-64, +64].
    position         = (leftLinePosition + rightLinePosition);
    adjustedPosition = (static_cast<float>(position) / 2.0f) - halfCameraBufferWith;

    // 6. Filtr dolnoprzepustowy EMA + ręczny offset montażowy kamery.
    filteredPosition = (filteredPosition * (1 - params.getAlgorithmFilterAlpha())) + ((adjustedPosition + params.getAlgorithmOffset()) * params.getAlgorithmFilterAlpha());


    // 7. Czasowy filtr EMA piksel po pikselu — redukuje migotanie przed detekcją przejść i wzorców.
    for (size_t i = 0; i != cameraBufferWith; i++) {
        filteredData[i] = (filteredData[i] * (1.0f - params.getCameraCrossingFilterAlpha())) + (data[i] * params.getCameraCrossingFilterAlpha());
    }

    // 8. Zliczenie przejść ciemne<->jasne oraz sprawdzenie obecności wzorca stopu.
    findCrossings(filteredData);

    if (findPatterns(filteredData, currentMillis)) differential.setPatternDetected(true);


    // Return filtered position
    return (filteredPosition);
}


/// Znormalizowany (kształtem) 128-elementowy wzorzec referencyjny wykrywany przez korelację Pearsona.
/// W prostych słowach: to jest „odcisk palca” specjalnego znaku na torze nagrany z kamery.
// przykładowy wzorzec — MUSISZ dopasować z realnych danych!
static constexpr float pattern[128] = {7,   8,   13,  11, 18, 19, 28, 32, 36, 37, 41, 39, 34, 30, 40, 55, 71, 75, 78, 79,  81,  80,  84,  84,  89,  86,  88,  89,  89,  83,  68,  48,
                                   36,  37,  37,  37, 38, 37, 40, 40, 41, 44, 44, 45, 48, 47, 52, 51, 62, 78, 97, 105, 108, 105, 107, 107, 110, 108, 109, 108, 106, 111, 112, 108,
                                   111, 100, 91,  79, 78, 75, 79, 77, 80, 77, 79, 79, 82, 79, 83, 82, 84, 80, 82, 81,  84,  86,  98,  105, 110, 105, 107, 104, 108, 105, 106, 103,
                                   103, 100, 100, 96, 96, 93, 92, 80, 59, 40, 41, 50, 60, 58, 58, 52, 52, 47, 44, 38,  37,  26,  20,  16,  14,  9,   10,  6,   8,   4,   0,   0};




/**
 * @brief Porównuje bieżącą klatkę z wzorcem `pattern[128]` przy użyciu korelacji Pearsona.
 * @param data Przefiltrowana czasowo klatka kamery (128 px).
 * @param currentMillis Aktualny czas systemowy [ms].
 * @return `true`, gdy wykryto zdarzenie wzorca (korelacja ponad progiem i >= 5 przejść).
 *
 * W prostych słowach:
 * Najpierw czeka, aż minie czas ochronny po starcie (`patternDetectTimeoutMs`). Potem
 * lekko rozmywa obraz, „ściąga” różnice w ogólnym oświetleniu (normalizacja) i liczy
 * liczbę od -1 do +1 mówiącą, jak bardzo kształt obrazu przypomina wzorzec `pattern`.
 * Jeśli podobieństwo przekracza próg i dodatkowo widać co najmniej 5 przejść ciemne/jasne,
 * funkcja melduje wykrycie wzorca i samochód zaczyna procedurę zatrzymania.
 */
bool Algorithm::findPatterns(uint16_t* data, uint32_t currentMillis) { 
    patternTimeIterator++;
    
    // if (currentMillis - algorithmStartTime < params.getPatternDetectTimeoutMs()) return false;

    // Blokada startowa liczona w klatkach (~268 tyknięć PIT0 na jedną klatkę kamery).
    if(( patternTimeIterator / ( params.getCameraPitFrequency() / 268.0f) ) * 1000 < params.getPatternDetectTimeoutMs() ) return false;

    // ===== SMOOTH =====
    // Wygładzenie przestrzenne 3-punktowym filtrem wagowym [1, 5, 1] / 7.
    for (int i = 1; i < 127; i++) smoothedData[i] = (data[i - 1] + 5 * data[i] + data[i + 1]) / 7;

    // ===== NORMALIZACJA DATA =====
    // Wyznaczenie średniej i normy odchylenia, dzięki czemu korelacja jest niezależna od jasności sali.
    float meanData = 0.0f;
    for (int i = 0; i < 128; i++) meanData += smoothedData[i];
    meanData /= 128.0f;

    float stdData = 0.0f;
    for (int i = 0; i < 128; i++) {
        float d = smoothedData[i] - meanData;
        stdData += d * d;
    }
    stdData = sqrtf(stdData);

    // Zabezpieczenie przed dzieleniem przez zero dla zupełnie płaskiego (jednolitego) obrazu.
    if (stdData < 1e-3f) return false;

    // ===== NORMALIZACJA PATTERN =====
    // Statystyki szablonu liczone są tylko raz przy pierwszym wywołaniu.
    static float meanPattern = 0.0f;
    static float stdPattern  = 0.0f;
    static bool  patternInit = false;

    if (!patternInit) {
        for (int i = 0; i < 128; i++) meanPattern += pattern[i];
        meanPattern /= 128.0f;

        for (int i = 0; i < 128; i++) {
            float d = pattern[i] - meanPattern;
            stdPattern += d * d;
        }
        stdPattern = sqrtf(stdPattern);

        patternInit = true;
    }

    // ===== KORELACJA =====
    // Współczynnik Pearsona z zakresu [-1, +1]; wartość bliska +1 = bardzo podobne kształty.
    float corr = 0.0f;

    for (int i = 0; i < 128; i++) {
        float d1 = smoothedData[i] - meanData;
        float d2 = pattern[i] - meanPattern;
        corr += d1 * d2;
    }

    corr /= (stdData * stdPattern);

    // ===== DECYZJA ===== // na wysokich predkoscuach nadal nie wykrywa prawdziwego a wykrywa zle...

    if (corr > params.getPatternCorrelationThreshold() && crossings >= 5) {
        if (!patternDetected) {
            patternDetected   = true;
            patternsStartTime = currentMillis;
            return true;
        }

        // Po 5 ms ponawia zgłoszenie i resetuje lokalną flagę.
        if (currentMillis - patternsStartTime > 5) {
            patternDetected = false;
            return true;
        }

    } else {
        patternDetected = false;
    }

    return false;
}

// // przykładowy wzorzec — MUSISZ dopasować z realnych danych!
// static const uint32_t pattern[60] = {
//     100,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//     0,0,0,0,0,0,100,100,100,100,100,100,100,100,100,100,
//     100,100,100,100,100,100,100,0,0,0,0,0,0,0,0,0,
//     0,0,0,0,0,0,0,0,0,0,0,0
// };
// bool Algorithm::findPatterns(uint16_t* data, uint32_t currentMillis)
// {
//     if (currentMillis - algorithmStartTime < patternDetectTimeoutMs)
//         return false;

//     // ===== SMOOTH =====
//     for (int i = 1; i < 127; i++)
//         smoothedData[i] = (data[i - 1] + 5 * data[i] + data[i + 1]) / 7;

//     // ===== SLIDING CROSS-CORRELATION =====
//     int32_t bestCorr = 0;
//     int bestIndex = -1;

//     // Slide pattern over data
//     for (int offset = 20; offset <= 100 - 60; offset++) {

//         int32_t corr = 0;

//         for (int i = 0; i < 60; i++) {
//             corr += (int32_t)smoothedData[offset + i] * pattern[i];
//         }

//         if (corr > bestCorr) {
//             bestCorr = corr;
//             bestIndex = offset;
//         }
//     }

//     // ===== THRESHOLD =====
//     // MUST be tuned experimentally
//     // originally was 200000
//     const int32_t THRESHOLD = 2000000000;  

//     if (bestCorr > THRESHOLD) {

//         if (!patternDetected) {
//             patternDetected   = true;
//             patternsStartTime = currentMillis;
//             // detectedIndex     = bestIndex; // optional: where pattern was found
//             return true;
//         }

//         if (currentMillis - patternsStartTime > 5) {
//             patternDetected = false;
//             return true;
//         }

//     } else {
//         patternDetected = false;
//     }

//     return false;
// }

/**
 * @brief Zlicza wyraźne przejścia jasności (zbocza narastające i opadające) w klatce.
 * @param data Przefiltrowana czasowo klatka kamery (128 px).
 * @return Zawsze `false` (wynik trafia do pola `crossings`).
 *
 * W prostych słowach:
 * Przechodzi przez pasek pikseli (z pominięciem marginesu `crossingsCut` po bokach)
 * i liczy miejsca, gdzie dwie kolejne próbki są ciemniejsze od progu, a dwie następne
 * jaśniejsze (albo odwrotnie). Wymóg 2+2 próbek chroni przed przypadkowym szumem.
 */
bool Algorithm::findCrossings(uint16_t* data) {
    crossings = 0;

    // Próg odcięcia wyznaczany na bazie długookresowej średniej jasności i mnożnika z parametrów.
    brightnessCrossThreshold = brightnessMean * params.getCrossingsBrightnessMultiplier();

    for (size_t i = 1 + params.getCrossingsCut(); i < cameraBufferWith - 3 - params.getCrossingsCut(); i++) {
        // Zbocze ciemne -> jasne (2 próbki poniżej progu, 2 powyżej).
        if ((data[i - 1] < brightnessCrossThreshold) && (data[i] < brightnessCrossThreshold) && (data[i + 1] > brightnessCrossThreshold) && (data[i + 2] > brightnessCrossThreshold)) crossings++;
        // Zbocze jasne -> ciemne (2 próbki powyżej progu, 2 poniżej).
        if ((data[i - 1] > brightnessCrossThreshold) && (data[i] > brightnessCrossThreshold) && (data[i + 1] < brightnessCrossThreshold) && (data[i + 2] < brightnessCrossThreshold)) crossings++;
    }

    return false;
}

/**
 * @brief Resetuje flagi detekcji wzorca w algorytmie i powiązanym dyferencjale.
 * @param currentMillis Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Przywraca algorytm do stanu „jeszcze nie widziałem wzorca stopu”.
 */
void Algorithm::clearPatterns(uint32_t currentMillis) {
    patternDetected   = false;
    patternsStartTime = currentMillis;
    differential.clearAllFlags();
}

/**
 * @brief Zapamiętuje moment startu biegu i zeruje licznik klatek dla blokady wzorca.
 * @param currentMillis Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Wywoływane w chwili ruszenia z linii startu, żeby od nowa odmierzać czas blokady
 * detekcji wzorców.
 */
void Algorithm::setAlgorithmStartTime(uint32_t currentMillis) { 
    algorithmStartTime = currentMillis; 
    resetPatternIterator();
}