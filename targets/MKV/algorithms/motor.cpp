/**
 * @file motor.cpp
 * @brief Implementacja dyferencjału, regulacji prędkości kół oraz dwuetapowego zatrzymania.
 *
 * W prostych słowach:
 * To serce logiki napędowej samochodu. Podczas wyścigu zwalnia w zakrętach i kręci
 * zewnętrznym kołem szybciej niż wewnętrznym (jak prawdziwy mechanizm różnicowy).
 * Po wykryciu wzorca na torze łagodnie zbija prędkość, a gdy zobaczy przeszkodę blisko
 * z przodu, przełącza się na „asystent parkowania” oparty o czujnik HC-SR04.
 */

#include "motor.hpp"

#include "pid.hpp"

#include <utility>

#include <cmath>

/*
 *@brief set velocity adequate to current conditions on track
 *@param startVelocity is the default speed of the car
 *@param position is the current position of the car on the track
 */

/**
 * @brief Konstruktor klasy `Differential`.
 *
 * W prostych słowach:
 * Zapamiętuje referencje do obu enkoderów oraz do wspólnego obiektu parametrów `params`.
 */
Differential::Differential(NXP_Encoder& encoderLeft, NXP_Encoder& encoderRight, NXP_Params& params) : encoderLeft(encoderLeft), encoderRight(encoderRight), params(params) {}



uint64_t stopTimerIterator = 0; ///< Historyczny licznik (nieużywany).
bool stopTimerFlag = false;     ///< Jednorazowa flaga zapisująca czas wejścia w strefę < 300 mm po wzorcu.

/**
 * @brief Aktualizuje wyjścia mocy dla obu silników w bieżącej iteracji pętli sterowania.
 * @param position Odchyłka pozycji linii z kamery (0 = środek toru).
 * @param currentMillis Aktualny czas systemowy [ms].
 * @param sr04Distance Zmierzona odległość do przeszkody [mm] (`0xFFFF` oznacza brak echa).
 *
 * W prostych słowach:
 * Funkcja sprawdza kolejno, w jakim trybie jesteśmy:
 * 1. Jeśli wzorzec został wykryty — stopniowo zmniejsza prędkość bazową do 450 RPM.
 * 2. Jeśli już zakończyliśmy zatrzymanie (`finalStopDone`) — trzyma silniki na zerze.
 * 3. Jeśli przeszkoda jest bliżej niż 300 mm po wzorcu — steruje dystansem przez `distancePID`.
 * 4. W przeciwnym razie jedzie wyścigowo: zwalnia w zakrętach i pilnuje obrotów PID-em.
 */
void Differential::proc(float position, uint32_t currentMillis, uint16_t sr04Distance) {
    // Jeśli zatrzymywanie po wzorcu jest wyłączone w ustawieniach, ignoruj flagę detekcji.
    if (!params.getIsPatternStopEnabled()) patternDetected = 0;

    // ===== ETAP 1: płynna rampa zwalniania po wykryciu wzorca =====
    if (patternDetected) {
        if (patternDetectedMillis == 0) {
            patternDetectedMillis = currentMillis;
        }
        if (slowedDown == false){
            // Co 20 ms zmniejsza `startRPM` o 1 RPM, aż zejdzie do 450 RPM.
            // Warunek `> 7000` zabezpiecza przed niedomiarem typu bez znakowego (uint32_t wrap-around).
            patternRpm = (params.getStartRPM() - ((currentMillis - patternDetectedMillis) / 20));
            if(patternRpm < 450 || patternRpm > 7000){
                patternRpm = 450;
                slowedDown = true;
            }
            params.setStartRPM(patternRpm);
        }

        // Po zwolnieniu do 450 RPM wyłączamy dodatkowe spowalnianie na zakrętach.
        if(slowedDown){
            params.setBrakeClamp(1.0f);
            params.setDiffClamp(1.0f);
        }

    }

    //     if (patternDetected && currentMillis - patternDetectedMillis >= 1000) {
    //     params.setStartRPM(800);
    // }

    // Przełączenie na etap 2 (precyzyjny dojazd do przeszkody) poniżej 300 mm.
    if (sr04Distance < 300 && patternDetected) {
        distanceModeActive = true;
    }

    if (sr04Distance < 300 && patternDetected && !stopTimerFlag) {
        stopTimerFlag = true;
        patternDetectedMillis = currentMillis;
    }


    // Po pełnym zatrzymaniu silniki pozostają zablokowane na 0.
    if (finalStopDone) {
        leftMotorPower  = 0.0f;
        rightMotorPower = 0.0f;
        return;
    }

    // ===== ETAP 2: utrzymywanie odległości z czujnika HC-SR04 =====
    if (patternDetected && distanceModeActive && !finalStopDone) {
        // if(encoderLeft.getRPM() < 1000 && encoderLeft.getRPM() < 1000) {
        //     params.setAlgorithmFilterAlpha(0.005f);
        // }
        // Domyślny cel to 150 mm; jeśli auto już jest bliżej, zbliża się jeszcze do 90 mm.
        float target  = 150.0f;

        float current = sr04Distance;

        if(current < 150.0f) target = 90.0f;

        // Strefa martwa ±10 mm — bez ciągłego drgania silników przy celu.
        bool inRange = fabs(current - target) < 10.0f;

        // 🔥 jeśli jesteśmy blisko → NIE używamy PID
        if (inRange) {
            distancePID.reset(); // 🔥 bardzo ważne — czyści nagromadzoną całkę

            leftMotorPower  = 0.0f;
            rightMotorPower = 0.0f;

            // Potwierdzenie stabilnego postoju przez 3000 ms kończy bieg na stałe.
            if (!stableActive) {
                stableActive = true;
                stableTimer  = currentMillis;
            } else if (currentMillis - stableTimer > 3000) {
                finalStopDone   = true;
                leftMotorPower  = 0.0f;
                rightMotorPower = 0.0f;
                return;
            }

        } else {


            stableActive = false;

            float output = distancePID.calculate(current, target);

            // Asymetryczne ograniczenie mocy: po 10 s dopuszcza nieco większą moc w przód (do 0.15).
            if(currentMillis - patternDetectedMillis > 10000) {
                output       = std::clamp(output, -0.7f, 0.15f);
            } else {
                output       = std::clamp(output, -0.7f, 0.05f);
            }

            leftMotorPower  = output;
            rightMotorPower = output;

            // 🔥 zabezpieczenie max mocy — jeśli silnik pcha mocno ponad 1 s, odcina zasilanie
            if (fabs(output) >= 0.5f) {
                if (!maxPowerActive) {
                    maxPowerActive = true;
                    maxPowerTimer  = currentMillis;
                } else if (currentMillis - maxPowerTimer > 1000) {
                    leftMotorPower  = 0.0f;
                    rightMotorPower = 0.0f;
                    return;
                }
            } else {
                maxPowerActive = false;
            }
        }

        return;
    }

    // ===== TRYB WYŚCIGOWY: redukcja prędkości w zakręcie i dyferencjał =====
    // Im większa odchyłka |position|, tym mocniejsze zwolnienie obu kół (`brakeComponent`)
    // i jeszcze mocniejsze spowolnienie koła wewnętrznego (`diffComponent`).
    // float breakComponent = (abs(position) / breakRatio);
    float diffComponent = (1 - (abs(position) / params.getBrakeOne()));
    diffComponent       = std::clamp(diffComponent, params.getDiffClamp(), 1.0f);

    brakeComponent = 1 - (abs(position) / params.getBrakeAll());
    brakeComponent = std::clamp(brakeComponent, params.getBrakeClamp(), 1.0f);


    // if (startRPM * brakeComponent < cornerRPM) brakeComponent = cornerRPM / (startRPM);

    if (position >= 0) {
        setLeftMotorRPM = params.getStartRPM() * brakeComponent;

        setRightMotorRPM = (params.getStartRPM() * brakeComponent) - (params.getRPMOffset() * (1 - diffComponent));
    } else if (position < 0) {
        setRightMotorRPM = params.getStartRPM() * brakeComponent;

        setLeftMotorRPM = (params.getStartRPM() * brakeComponent) - (params.getRPMOffset() * (1 - diffComponent));
    }

    // Normalizacja nastaw i pomiarów przez `startRPM` utrzymuje skalę wyjścia PID niezależną od prędkości.
    // @warning UWAGA: zamienione kanały enkoderów! `pidOutLeft` dostaje `encoderRight.getRPM()`,
    //          a `pidOutRight` dostaje `encoderLeft.getRPM()` — zweryfikuj okablowanie przy modyfikacjach!
    float pidOutLeft  = pidLeft.calculate((float)setLeftMotorRPM / (float)params.getStartRPM(), encoderRight.getRPM() / (float)params.getStartRPM());
    float pidOutRight = pidRight.calculate((float)setRightMotorRPM / (float)params.getStartRPM(), encoderLeft.getRPM() / (float)params.getStartRPM());

    leftMotorPower  = pidOutLeft;
    rightMotorPower = pidOutRight;

    // Zabezpieczenie przed rozbieganiem kół (np. gdy bolid zostanie podniesiony z toru).
    if (encoderRight.getRPM() > 5000 || encoderLeft.getRPM() > 5000) {
        leftMotorPower      = 0.0f;
        rightMotorPower     = 0.0f;
        emergencyBrakeTimer = currentMillis;
        emergencyBrake      = true;
    }
}

/** @brief Zwraca wyliczoną moc dla lewego silnika. W prostych słowach: oddaje wynik, który trzeba podać na lewe koło. */
float Differential::getLeft() { return leftMotorPower; }
/** @brief Zwraca wyliczoną moc dla prawego silnika. W prostych słowach: oddaje wynik, który trzeba podać na prawe koło. */
float Differential::getRight() { return rightMotorPower; }
