/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * HALina Main header file
 *
 * Import only this file when You want to use this library
 */

/**
 * @file HALina.hpp
 * @brief Główny plik nagłówkowy zbiorczy biblioteki HALina (Hardware Abstraction Layer).
 *
 * Dołącza podstawowe interfejsy sprzętowe (GPIO, UART, PWM, linijkę LED, serwo,
 * silniki, ADC, przełączniki oraz przyciski) i udostępnia proste makro opóźniające `delay_ms`.
 *
 * W prostych słowach:
 * To „spis treści” i główna brama wejściowa do warstwy sprzętowej HALina naszego bolidu
 * NXP Cup. Zamiast ręcznie dopisywać `#include` dla każdego podzespołu auta (silników,
 * serwa, przycisków itp.), wystarczy dołączyć ten jeden plik. Dzięki temu kod sterujący
 * jazdą nie musi znać szczegółów konkretnego mikrokontrolera.
 *
 * @note Ten nagłówek nie dołącza automatycznie plików `HALina_display.hpp`,
 *       `HALinia_DMA.h` ani `state_machine.hpp` — w razie potrzeby należy je
 *       dołączyć osobno.
 * @note Nagłówki `<gsl/gsl>` oraz `<cstdint>` są dołączone tutaj dla wygody
 *       użytkownika (w samym pliku `HALina.hpp` nie są bezpośrednio używane).
 */
#pragma once

#include <gsl/gsl>
#include "HALina_gpio.hpp"
#include "HALina_uart.hpp"
#include "HALina_pwm.hpp"
#include "HALina_led_line.hpp"
#include "HALina_servo.hpp"
#include "HALina_motor.hpp"
#include "HALina_adc.hpp"
#include "HALina_switches.hpp"
#include "HALina_buttons.hpp"
#include <cstdint>

/**
 * @def delay_ms(ms)
 * @brief Blokujące opóźnienie czasowe realizowane w pętli aktywnego czekania (busy-wait).
 *
 * @param ms Przybliżony czas opóźnienia w milisekundach.
 *
 * W prostych słowach:
 * To najprostszy „stoper”, który każe procesorowi przez zadaną liczbę milisekund
 * nic nie robić (wykonywać puste instrukcje `NOP`). Przydaje się podczas startu auta
 * lub prostych testów, ale podczas szybkiej jazdy po torze lepiej go unikać, bo w tym
 * czasie samochód jest „ślepy” i nie reaguje na kamerę ani czujniki.
 *
 * @note Licznik pętli jest `volatile`, aby kompilator nie usunął pustej pętli podczas
 *       optymalizacji. Współczynnik `4 * 9` dobrano empirycznie pod konkretny rdzeń i taktowanie.
 * @warning W każdej iteracji pętli wywoływana jest funkcja `CLOCK_GetFreq(kCLOCK_CoreSysClk)`,
 *          która musi być wcześniej zadeklarowana w nagłówkach SDK mikrokontrolera.
 * @warning Parametr `ms` nie jest ujęty w nawiasy w rzutowaniu `(int)ms`, więc przekazanie
 *          wyrażenia typu `delay_ms(1 + 2)` zadziała niepoprawnie jako `... * (int)1 + 2`.
 *          Dzielenie całkowite przez `10000000` ucina resztę przed mnożeniem.
 */
#ifndef delay_ms
#define delay_ms(ms) for(volatile int i = 0; i < (int)CLOCK_GetFreq(kCLOCK_CoreSysClk)/10000000*4 * 9 * (int)ms; i+=1){ asm("NOP"); }
#endif