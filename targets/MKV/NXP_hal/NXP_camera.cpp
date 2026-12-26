/**
 * @file NXP_camera.cpp
 * @brief Implementacja sterownika kamery liniowej (128 pikseli) z 8-krotnym uśrednianiem HSADC.
 *
 * W prostych słowach:
 * Zawiera konkretną logikę sterowania pinami SI/CLK kamery, uśredniania pomiarów
 * z przetwornika ADC oraz wysyłania podglądu obrazu na komputer po UART-cie.
 */
#define LOG_CHANNEL CAMERA

#include "NXP_camera.hpp"
#include "logger.h"
#include "NXP_Kitty.hpp"

/// Globalny wskaźnik na aktywną instancję kamery (używany przez statyczne callbacki ISR).
NXP_Camera* cameraHandler = nullptr;

/**
 * @brief Inicjalizuje referencje do peryferiów i rejestruje obiekt jako `cameraHandler`.
 *
 * W prostych słowach:
 * Zapisuje podane piny, przetwornik ADC i port UART, a następnie ustawia ten obiekt
 * jako odbiorcę przerwań kamery.
 */
NXP_Camera::NXP_Camera(Type type, NXP_ADC& adc, NXP_GPIO& clockPin, NXP_GPIO& SIPin,  NXP_ADC::Sample& sampleCamera1, NXP_ADC::Sample& sampleCamera2, NXP_Uart& debug) :
    type(type), adc(adc), clockPin(clockPin), SIPin(SIPin), sampleCamera1(sampleCamera1), sampleCamera2(sampleCamera2), debug(debug) {
    cameraHandler = this;
}

/**
 * @brief Konfiguruje piny CLK/SI i dodaje `sampleCamera1` 8 razy do skanu HSADC.
 *
 * W prostych słowach:
 * Celowo wpisuje ten sam kanał kamery aż 8 razy do kolejki przetwornika ADC. Dzięki temu
 * pojedyncze wyzwolenie `adc.startConversion()` robi 8 szybkich pomiarów jednego piksela,
 * które potem uśredniamy, żeby odfiltrować szumy elektryczne.
 *
 * @note `sampleCamera2` nie jest dodawane do ADC — obecnie obsługiwana jest wyłącznie kamera 1.
 */
void NXP_Camera::init() {
    clockPin.init();
    SIPin.init();

    // 8 identycznych slotów próbki => sprzętowe zebranie 8 odczytów do uśrednienia na piksel.
    for (uint8_t i = 0; i < 8; i ++) {
        adc.appendSample(&sampleCamera1);
    }

    adc.init();
    clockPin.reset();
    SIPin.reset();
};

/**
 * @brief Wysyła spakowaną ramkę debugową (4 bajty `0xFF` + 128 × 2 bajty = 260 B) przez UART.
 * @param trigger Flaga żądania wysyłki (automatycznie zerowana).
 *
 * W prostych słowach:
 * Gdy program ustawi `trigger = true`, na chwilę wyłącza przerwania, kopiuje cały aktualny
 * obraz (128 liczb 16-bitowych = 256 bajtów) za 4-bajtowym znacznikiem startu (`0xFF...`)
 * i wysyła ramkę po UART-cie, żeby uniknąć „rozdartego” obrazu w trakcie kopiowania.
 */
void NXP_Camera::proc(bool& trigger){
    if(trigger){
        trigger = false;
        __disable_irq(); // Sekcja krytyczna: spójna kopia całego bufora bez ingerencji ISR.
        camera1DataBuffer[0] = 0xff;
        camera1DataBuffer[1] = 0xff;
        camera1DataBuffer[2] = 0xff;
        camera1DataBuffer[3] = 0xff;
        memcpy(&camera1DataBuffer[4], buffer1Data, 256); // 128 pikseli * 2 bajty (uint16_t) = 256 B.
        __enable_irq();
        debug.write(camera1DataBuffer, 260);
    }
}

/**
 * @brief Statyczne przekierowanie callbacku końca konwersji HSADC do `cameraHandler`.
 * @warning Brak sprawdzenia `cameraHandler != nullptr`.
 */
void NXP_Camera::adcInterruptEndOfMeasurementStatic(uint8_t) {
    cameraHandler->adcInterruptEndOfMeasurement();
}

/**
 * @brief Statyczne przekierowanie callbacku timera PIT do `cameraHandler`.
 * @warning Brak sprawdzenia `cameraHandler != nullptr`.
 */
void NXP_Camera::pitInterruptStatic(uint32_t*) {
    cameraHandler->pitInterrupt();
}

/**
 * @brief Oblicza średnią arytmetyczną z 8 próbek HSADC i zapisuje w `buffer1Data[currentPixelIndex]`.
 *
 * W prostych słowach:
 * Sumuje 8 kolejnych pomiarów napięcia dla bieżącego piksela (w zmiennej 32-bitowej,
 * żeby nie przepełnić sumy) i dzieli przez 8, otrzymując stabilniejszą jasność piksela.
 *
 * @warning Brak sprawdzenia zakresu `currentPixelIndex` (`0 <= currentPixelIndex < 128`).
 */
void NXP_Camera::adcInterruptEndOfMeasurement() {
        uint16_t* data = adc.getBufferValues(sampleCamera1.converterType);
        uint32_t result = 0;
        for (uint8_t i = 0; i < 8; i++) {
            result += data[i];
        }
        buffer1Data[currentPixelIndex] = result / 8; // Uśrednienie z 8 próbek.
}

/**
 * @brief Krok maszyny stanów generującej impulsy SI i CLK dla 128 pikseli kamery.
 *
 * Sekwencja:
 * `START` → `SET_SI_PIN` → `SET_FIRST_CLOCK_PIN` → `RESET_SI_PIN` → `RESET_FIRST_CLOCK_PIN`
 * (`currentPixelIndex = -1`) → `WAIT_1` → `WAIT_2` → pętla 128× (`SET_CLOCK_PIN` ↔
 * `RESET_CLOCK_PIN` z `adc.startConversion()`) → `WAIT_END_1` → powrót do `START`.
 *
 * W prostych słowach:
 * To jest serce odczytu kamery. Za każdym tyknięciem timera PIT przesuwa się o jeden
 * mały krok: wystawia impuls startowy SI, potem 128 razy klika zegarem CLK i dla każdego
 * piksela odpala pomiar w przetworniku ADC. Po 128. pikselu wystawia flagę `cameraDataReceived`.
 *
 * @warning **Znany błąd/dziwactwo:** gdy `currentPixelIndex == 128`, najpierw ustawiane jest
 * `cameraState = CameraState::STOPPED;`, ale **natychmiast w następnej linii** jest ono
 * nadpisywane przez `cameraState = CameraState::WAIT_END_1;`. W efekcie kamera nigdy się
 * nie zatrzymuje i od razu po krótkiej przerwie zaczyna kolejną ramkę (ciągły skan).
 */
void NXP_Camera::pitInterrupt() {
    static uint8_t waitEnd = 0;

    switch(cameraState) {
        case CameraState::START:
            cameraState = CameraState::SET_SI_PIN;
        break;
        case CameraState::SET_SI_PIN:
            SIPin.set(); // Rozpoczęcie sygnału SI (nowa ramka / reset integracji).
            cameraState = CameraState::SET_FIRST_CLOCK_PIN;
        break;
        case CameraState::SET_FIRST_CLOCK_PIN:
            clockPin.set(); // Pierwsze zbocze narastające CLK podczas aktywnego SI.
            cameraState = CameraState::RESET_SI_PIN;
        break;
        case CameraState::RESET_SI_PIN:
            SIPin.reset();
            cameraState = CameraState::RESET_FIRST_CLOCK_PIN;
        break;
        case CameraState::RESET_FIRST_CLOCK_PIN:
            clockPin.reset();
            currentPixelIndex = -1; // Pierwsza inkrementacja w SET_CLOCK_PIN da indeks 0.
            waitEnd = 0;
            cameraState = CameraState::WAIT_1;
        break;
        case CameraState::WAIT_1:
            cameraState = CameraState::WAIT_2;
        break;
        case CameraState::WAIT_2:
            cameraState = CameraState::SET_CLOCK_PIN;
        break;
        case CameraState::SET_CLOCK_PIN:
            currentPixelIndex++;

            if (currentPixelIndex == 128) {
                cameraDataReceived = true; // Sygnalizacja gotowości pełnej ramki 128 pikseli.
                cameraState = CameraState::STOPPED;
                // UWAGA: natychmiastowe nadpisanie STOPPED -> kamera działa w pętli ciągłej!
                cameraState = CameraState::WAIT_END_1;
            } else {
                cameraState = CameraState::RESET_CLOCK_PIN;
                clockPin.set();    
            }
        break;
        case CameraState::RESET_CLOCK_PIN:
            adc.startConversion(); // Wyzwolenie 8-próbkowego pomiaru HSADC dla bieżącego piksela.
            clockPin.reset();
            cameraState = CameraState::SET_CLOCK_PIN;
        break;
        case CameraState::WAIT_END_1:
            waitEnd++;
            if (waitEnd > 1) {
                waitEnd = 0;
                cameraState = CameraState::START;
            }
        break;

        case CameraState::STOPPED:
        break;

        default: // CAMERA_WAIT_END_2 etc
        break;
    }
}

/**
 * @brief Przypisuje adres wewnętrznego bufora `buffer1Data` do przekazanego wskaźnika.
 * @param[out] dataBuffer Referencja do wskaźnika docelowego.
 *
 * W prostych słowach:
 * Zamiast kopiować 256 bajtów, podaje od razu miejsce w pamięci, gdzie leży ostatni obraz.
 * @note Wyłączenie przerwań chroni jedynie samo przypisanie wskaźnika; późniejsze odczyty
 * spod zwróconego adresu mogą widzieć dane nadpisywane w trakcie skanu przez ISR.
 */
void NXP_Camera::getData(uint16_t*& dataBuffer){
    __disable_irq();
    // Avoid copying the same thing twice, just point to the same buffer
    dataBuffer = buffer1Data;
    __enable_irq();
}