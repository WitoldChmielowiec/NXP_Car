/**
 * @file Pins.hpp
 * @brief Mapa pinów płytki z mikrokontrolerem MIMXRT1062DVJ6B (196-pin MAPBGA).
 *
 * W prostych słowach:
 * To jest spis wszystkich nóżek mikrokontrolera i tego, co jest do nich podłączone —
 * wyświetlacz, kamery, silnik, serwo, przyciski, czujnik ultradźwiękowy, UART i LED.
 * Na razie tylko piny OLED są potwierdzone; reszta to placeholdery „TBD_*”, które
 * trzeba będzie zamienić, gdy schemat nowej płytki będzie gotowy.
 */
#pragma once

namespace kitty::rt1062::pins {

// ============================================================================
// Mapa pinów MIMXRT1062DVJ6B (196-pin MAPBGA)
//
// Potwierdzone są tylko piny OLED (z projektu nowej płytki):
//   OLED na LPI2C1 @ 400 kHz
//   SCL = GPIO_AD_B1_00   (LPI2C1_SCL, tryb ALT 0)
//   SDA = GPIO_AD_B1_01   (LPI2C1_SDA, tryb ALT 0)
//
// Wszystko inne to placeholdery ("TBD_*") do czasu, gdy schemat płytki będzie gotowy,
// a plik multipleksera pinów z MCUXpresso Config Tools zostanie wygenerowany.
// Zmieniaj te nazwy tutaj — sterowniki czytają je wyłącznie w Board.cpp.
// ============================================================================

/** @brief Pin SCL wyświetlacza OLED (LPI2C1_SCL, GPIO_AD_B1_00, tryb ALT 0) — potwierdzony. */
inline constexpr const char* kOledScl = "GPIO_AD_B1_00";
/** @brief Pin SDA wyświetlacza OLED (LPI2C1_SDA, GPIO_AD_B1_01, tryb ALT 0) — potwierdzony. */
inline constexpr const char* kOledSda = "GPIO_AD_B1_01";

// ---- Kamery liniowe (taki sam model jak w starym autku): CLK + SI + wejście ADC ----
/** @brief Pin zegara CLK kamery liniowej A (placeholder). */
inline constexpr const char* kCamA_Clk    = "TBD_CAM_A_CLK";
/** @brief Pin startu integracji SI kamery liniowej A (placeholder). */
inline constexpr const char* kCamA_Si     = "TBD_CAM_A_SI";
/** @brief Kanał/wejście ADC kamery liniowej A (placeholder). */
inline constexpr const char* kCamA_AdcCh  = "TBD_CAM_A_ADC";
/** @brief Pin zegara CLK kamery liniowej B (placeholder). */
inline constexpr const char* kCamB_Clk    = "TBD_CAM_B_CLK";
/** @brief Pin startu integracji SI kamery liniowej B (placeholder). */
inline constexpr const char* kCamB_Si     = "TBD_CAM_B_SI";
/** @brief Kanał/wejście ADC kamery liniowej B (placeholder). */
inline constexpr const char* kCamB_AdcCh  = "TBD_CAM_B_ADC";

// ---- Pojedynczy silnik szczotkowy napędu (mostek H) ----
/** @brief Pin PWM jazdy do przodu, wejście IN1 mostka H (placeholder). */
inline constexpr const char* kMotorForwardPwm = "TBD_MOTOR_IN1_PWM";
/** @brief Pin PWM jazdy do tyłu, wejście IN2 mostka H (placeholder). */
inline constexpr const char* kMotorBackwardPwm = "TBD_MOTOR_IN2_PWM";
/** @brief Pin włączający mostek H silnika, wejście EN (placeholder). */
inline constexpr const char* kMotorEnablePin   = "TBD_MOTOR_EN";

// ---- Serwo kierownicy (PWM, 50 Hz) ----
/** @brief Pin PWM sterujący serwem kierownicy, 50 Hz (placeholder). */
inline constexpr const char* kServoPwm = "TBD_SERVO_PWM";

// ---- Przyciski menu (aktywne nisko, wewnętrzne rezystory podciągające) ----
/** @brief Pin przycisku zmiany strony menu, aktywny nisko (placeholder). */
inline constexpr const char* kButtonPage  = "TBD_BTN_PAGE";
/** @brief Pin przycisku „plus”, aktywny nisko (placeholder). */
inline constexpr const char* kButtonPlus  = "TBD_BTN_PLUS";
/** @brief Pin przycisku „minus”, aktywny nisko (placeholder). */
inline constexpr const char* kButtonMinus = "TBD_BTN_MINUS";
/** @brief Pin przycisku „run/start”, aktywny nisko (placeholder). */
inline constexpr const char* kButtonRun   = "TBD_BTN_RUN";

// ---- Opcjonalny ultradźwiękowy czujnik przeszkód (klasa HC-SR04) ----
/** @brief Pin wyzwalający TRIG czujnika ultradźwiękowego HC-SR04 (placeholder). */
inline constexpr const char* kUltrasonicTrigger = "TBD_US_TRIG";
/** @brief Pin echa ECHO czujnika ultradźwiękowego HC-SR04 (placeholder). */
inline constexpr const char* kUltrasonicEcho    = "TBD_US_ECHO";

// ---- UART debugowania / telemetrii ----
/** @brief Piny TX/RX portu LPUART telemetrii (placeholder). */
inline constexpr const char* kUartTelemetry = "TBD_LPUART_TX/RX";

// ---- Opcjonalna dioda LED statusu ----
/** @brief Pin diody LED sygnalizującej status autka (placeholder). */
inline constexpr const char* kStatusLed = "TBD_LED_STATUS";

} // namespace kitty::rt1062::pins
