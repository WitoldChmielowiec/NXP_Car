/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file halina_config.hpp
 * @brief Stałe konfiguracyjne dla warstwy HALina: wyświetlacz 7-segmentowy, domyślny UART oraz zegary silników.
 *
 * W prostych słowach:
 * To jest plik z „twardymi faktami” o płytce drukowanej — zapisuje, do których dokładnie
 * nóżek `PORTC` przylutowano każdą kreskę wyświetlacza 7-segmentowego oraz jakie są
 * bazowe prędkości odświeżania i zegarów. Dzięki temu sterownik wyświetlacza nie ma
 * wpisanych magicznych liczb bezpośrednio w swoim kodzie.
 */

#pragma once

#include "MKV58F24.h"

/////////////////////// UART ///////////////////////
// @note Rzeczywiste prędkości używane przez `Kitty` (921 600 bps dla UART0 i UART2)
//       przekazywane są bezpośrednio w konstruktorach w `NXP_Kitty.hpp`.
#define UART					UART0
#define UART_PORT				PORTA
#define UART_RX_PIN				14U
#define UART_TX_PIN				15U
#define UART_BAUDRATE			115200

#define DMA						DMA0

/////////////////////// LOG ///////////////////////
#define ENABLE_LOG				1 ///< Globalna flaga włączenia logów po stronie HALina.


/////////////////////// DISPLAY ///////////////////////
/// Port i GPIO, do których podłączono 4-cyfrowy wyświetlacz 7-segmentowy.
#define DISPLAY_GPIO			GPIOC
#define DISPLAY_PORT			PORTC

// Docelowa częstotliwość odświeżania wyświetlacza i nominalna częstotliwość SysTick [Hz].
// W prostych słowach: wyznaczają, jak szybko sterownik przełącza się między kolejnymi cyframi.
// set refresh rate when using in systic
#define REFRESH_RATE_HZ			10
#define SYSTICK_RATE_HZ			1000

/// Maski bitowe pinów wybierających jedną z 4 cyfr (`A1`..`A4` -> `PTC0, PTC1, PTC2, PTC5`).
constexpr uint32_t DISPLAY_A1 = ((uint32_t)(1u<<0u));
constexpr uint32_t DISPLAY_A2 = ((uint32_t)(1u<<1u));
constexpr uint32_t DISPLAY_A3 = ((uint32_t)(1u<<2u));
constexpr uint32_t DISPLAY_A4 = ((uint32_t)(1u<<5u));

/// Maski bitowe pinów sterujących poszczególnymi segmentami (`A`..`G` i kropka `DP` -> `PTC8..PTC15`).
constexpr uint32_t DISPLAY_A = ((uint32_t)(1u<<8u));
constexpr uint32_t  DISPLAY_B =	((uint32_t)(1u<<9u));
constexpr uint32_t  DISPLAY_C =	((uint32_t)(1u<<11u));
constexpr uint32_t  DISPLAY_D =	((uint32_t)(1u<<14u));
constexpr uint32_t  DISPLAY_E =	((uint32_t)(1u<<13u));
constexpr uint32_t  DISPLAY_F =	((uint32_t)(1u<<10u));
constexpr uint32_t  DISPLAY_G =	((uint32_t)(1u<<15u));
constexpr uint32_t  DISPLAY_DP = ((uint32_t)(1u<<12u));

/////////////////////// MOTORS ///////////////////////
/// Historyczne definicje zegara PWM silników (obecnie `NXP_PWM` oblicza preskaler i modulo automatycznie).
#define MOTOR_CLOCK_PRESCALER 		1
#define MOTOR_CLOCK_INPUT			240000000
#define MOTOR_CLOCK_OUTPUT			10000
#define MOTOR_CLOCK_MOD				MOTOR_CLOCK_INPUT/MOTOR_CLOCK_PRESCALER/MOTOR_CLOCK_OUTPUT
