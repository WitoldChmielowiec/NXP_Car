/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_display.cpp
 * @brief Tablica znaków i implementacja multipleksowania wyświetlacza 7-segmentowego.
 *
 * W prostych słowach:
 * Ten plik jest „czcionką” oraz „sterownikiem odświeżania” naszego małego wyświetlacza.
 * Zawiera gotową tabelę, które kreski zapalić dla każdej cyfry (0–9), minusa, spacji
 * oraz liter A–Z — a nawet sprytną sztuczkę do rysowania ładnej, szerokiej litery `M`
 * z dwóch sąsiednich pozycji (znaki `\` i `[`).
 */

#include "NXP_display.hpp"

/// Mapa masek bitowych segmentów odpowiadająca indeksom generowanym przez `HALina_Display::print()`.
/// - indeksy 0..9: cyfry `'0'..'9'`
/// - indeks 10: znak `'-'`
/// - indeks 11: spacja
/// - indeksy 12..37: wielkie litery `'A'..'Z'`
/// - indeks 38 (`'['`): prawa połowa szerokiego `M`
/// - indeks 39 (`'\\'`): lewa połowa szerokiego `M`
/// Dzięki temu napis `"RP\\["` wygląda na wyświetlaczu jak czytelne „RPM”.
uint32_t displayCharacters [] {
    // 0-9
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_E | DISPLAY_F),
    uint32_t(DISPLAY_B | DISPLAY_C),
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_E | DISPLAY_D | DISPLAY_G),
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_G),
    uint32_t(DISPLAY_B | DISPLAY_C | DISPLAY_F | DISPLAY_G),
    uint32_t(DISPLAY_A | DISPLAY_C | DISPLAY_D | DISPLAY_F | DISPLAY_G),
    uint32_t(DISPLAY_A | DISPLAY_C | DISPLAY_D | DISPLAY_E | DISPLAY_F | DISPLAY_G),
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C),
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_E | DISPLAY_F | DISPLAY_G),
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_F | DISPLAY_G),

    // "-"
    uint32_t(DISPLAY_G),

    // A-Z
    uint32_t(),                                                                                    // SPACE
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_E | DISPLAY_F | DISPLAY_G),               // A
    uint32_t(DISPLAY_C | DISPLAY_D | DISPLAY_E | DISPLAY_F | DISPLAY_G),                           // B
    uint32_t(DISPLAY_A | DISPLAY_D | DISPLAY_E | DISPLAY_F),                                       // C
    uint32_t(DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_E | DISPLAY_G),                           // D
    uint32_t(DISPLAY_A | DISPLAY_D | DISPLAY_E | DISPLAY_F | DISPLAY_G),                           // E
    uint32_t(DISPLAY_A | DISPLAY_E | DISPLAY_F | DISPLAY_G),                                       // F
    uint32_t(DISPLAY_A | DISPLAY_C | DISPLAY_D | DISPLAY_E | DISPLAY_F),                           // G
    uint32_t(DISPLAY_B | DISPLAY_C | DISPLAY_E | DISPLAY_F | DISPLAY_G),                           // H
    uint32_t(DISPLAY_E | DISPLAY_F),                                                               // I 
    uint32_t(DISPLAY_B | DISPLAY_C | DISPLAY_D),                                                   // J
    uint32_t(DISPLAY_B | DISPLAY_C | DISPLAY_E | DISPLAY_F | DISPLAY_G),                           // K 
    uint32_t(DISPLAY_D | DISPLAY_E | DISPLAY_F),                                                   // L
    uint32_t(DISPLAY_A | DISPLAY_C | DISPLAY_E | DISPLAY_G),                                       // M
    uint32_t(DISPLAY_C | DISPLAY_E | DISPLAY_G),                                                   // N
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_E | DISPLAY_F),               // O
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_E | DISPLAY_F | DISPLAY_G),                           // P
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_F | DISPLAY_G),               // Q
    uint32_t(DISPLAY_E | DISPLAY_G),                                                               // R
    uint32_t(DISPLAY_A | DISPLAY_C | DISPLAY_D | DISPLAY_F | DISPLAY_G),                           // S
    uint32_t(DISPLAY_D | DISPLAY_E | DISPLAY_F | DISPLAY_G),                                       // T
    uint32_t(DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_E | DISPLAY_F),                           // U
    uint32_t(DISPLAY_C | DISPLAY_D | DISPLAY_E),                                                   // V
    uint32_t(DISPLAY_B | DISPLAY_D | DISPLAY_F),                                                   // W
    uint32_t(DISPLAY_B | DISPLAY_C | DISPLAY_E | DISPLAY_F | DISPLAY_G),                           // X
    uint32_t(DISPLAY_B | DISPLAY_C | DISPLAY_D | DISPLAY_F | DISPLAY_G),                           // Y
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_D | DISPLAY_E | DISPLAY_G),                           // Z

    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_F),                                       // M (right half, znak '[')
    uint32_t(DISPLAY_A | DISPLAY_B | DISPLAY_E | DISPLAY_F)                                        // M (left half, znak '\')
};

/**
 * @brief Ustawia piny cyfr (`PTC0,1,2,5`) i segmentów (`PTC8..15`) jako wyjścia GPIO (`DSE=1`).
 *
 * W prostych słowach:
 * Konfiguruje 12 nóżek mikrokontrolera do sterowania diodami wyświetlacza (z mocniejszym
 * prądem wyjściowym `PORT_PCR_DSE_MASK`, żeby cyfry świeciły jasno) i gasi ekran.
 */
void NXP_Display::init() {
    DISPLAY_PORT->PCR[0] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[1] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[2] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[5] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[8] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[9] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[10] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[11] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[12] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[13] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[14] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;
    DISPLAY_PORT->PCR[15] = PORT_PCR_MUX(1) | PORT_PCR_DSE_MASK;

    DISPLAY_GPIO->PDDR |= DISPLAY_A1 | DISPLAY_A2 | DISPLAY_A3 | DISPLAY_A4;
    DISPLAY_GPIO->PDDR |= DISPLAY_A | DISPLAY_B | DISPLAY_C | DISPLAY_D;
    DISPLAY_GPIO->PDDR |= DISPLAY_E | DISPLAY_F | DISPLAY_G | DISPLAY_DP;

    digitsOff();
    segmentsOff();
}

/**
 * @brief Wywołuje `updateISR(1)` po odliczeniu software'owego dzielnika odświeżania.
 *
 * W prostych słowach:
 * Spowalnia przełączanie cyfr do tempa wynikającego z `SYSTICK_RATE_HZ` i `REFRESH_RATE_HZ`.
 * W praktyce, ponieważ funkcja jest wołana z pętli głównej (a nie równo co 1 ms z SysTick),
 * jej rzeczywista częstotliwość zależy od szybkości wykonywania `Kitty::proc()`.
 */
void NXP_Display::update() {
    static int refreshCounter;

    // y = SYSTICK_RATE_HZ/REFRESH_RATE_HZ
    // x = (y/4)-1
    // |A1______A2______A3______A4______|
    //  __<---->__<---->__<---->__<---->
    //      x       x       x       x
    // <------------------------------->
    // 				y
    if(displayEnable) {
        if (refreshCounter++ < (((SYSTICK_RATE_HZ / REFRESH_RATE_HZ) / 4) - 1)) {
            return;
        } else {
            refreshCounter = 0;
        }

        updateISR(1);
    }else{
        segmentsOff();
    }
}

/**
 * @brief Wykonuje jeden krok multipleksowania: gasi poprzednią cyfrę, ustawia segmenty i zapala kolejną.
 * @param prescaler Liczba wywołań wymagana do przejścia na następną cyfrę.
 *
 * W prostych słowach:
 * Najpierw wygasza wszystko (żeby nie było „duchów” poprzedniej cyfry na następnej),
 * sprawdza w `displayBuffer`, jaki znak ma się pojawić (minus, spacja lub litera/cyfra
 * z ewentualną kropką), włącza odpowiednie segmenty i na końcu zapala właściwą pozycję A1–A4.
 */
void NXP_Display::updateISR(uint32_t prescaler){
    static uint32_t refreshCnt;
    static uint32_t bufferCounter;
    if(displayEnable) {
        if (prescaler <= refreshCnt++) {
            // Gasimy cyfry i segmenty przed zmianą, aby uniknąć efektu poświaty (ghosting).
            digitsOff();
            segmentsOff();
            if (displayBuffer[bufferCounter] == static_cast<uint8_t>(HALina_Display::SPECIAL_CHARACTERS::DASH)) {
                DISPLAY_GPIO->PCOR = displayCharacters[10];
            } else if (displayBuffer[bufferCounter] ==
                       static_cast<uint8_t>(HALina_Display::SPECIAL_CHARACTERS::SPACE)) {
                digitsOff();
            } else {
                uint8_t character = displayBuffer[bufferCounter];
                    if (dot[bufferCounter]) {
                        DISPLAY_GPIO->PCOR = displayCharacters[character] | static_cast<uint32_t >(SEGMENT::DP);
                    } else {
                        DISPLAY_GPIO->PCOR = displayCharacters[character];
                    }
            }


            // Przejście cykliczne przez cztery cyfry: A1 -> A2 -> A3 -> A4 -> A1.
            switch (bufferCounter) {
                case 0:
                    digitOn(DIGIT::A1);
                    bufferCounter++;;
                    break;
                case 1:
                    digitOn(DIGIT::A2);
                    bufferCounter++;
                    break;
                case 2:
                    digitOn(DIGIT::A3);
                    bufferCounter++;
                    break;
                case 3:
                    digitOn(DIGIT::A4);
                    bufferCounter = 0;
                    break;
            }
            refreshCnt = 0;
        }
    }else{
        segmentsOff();
    }
}