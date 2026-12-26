/**
 * @file logger_config.h
 * @brief Konfiguracja kanałów i poziomów szczegółowości systemu logowania (`debug_module/logger.h`).
 *
 * W prostych słowach:
 * Ten plik decyduje, jak „gadatliwy” ma być każdy moduł samochodu przy wypisywaniu
 * komunikatów tekstowych przez port szeregowy. Możesz np. pozwolić kamerze wypisywać
 * wszystkie szczegóły (`DEBUG`), a modułowi `KITTY` tylko ważniejsze informacje (`NOTICE`),
 * żeby nie zaśmiecać terminala.
 */

#ifndef LOGGER_CONFIG_H_
#define LOGGER_CONFIG_H_

#define LOG_ENABLE 1                            ///< Globalne włączenie logowania (1 = włączone, 0 = wyłączone).
#define LOG_LAST_CHANNEL 255                    ///< Maksymalny dozwolony numer kanału logów.
#define DEFAULT_LOG_CHANNEL_LEVEL LOG_LEVEL_DEBUG ///< Domyślny poziom gadatliwości dla kanału `DEFAULT`.

/// Kanał modułu kamery liniowej (`NXP_camera.cpp`).
#define CAMERA_LOG_CHANNEL 2
#define CAMERA_LOG_CHANNEL_LEVEL LOG_LEVEL_DEBUG

/// Kanał głównego orkiestratora (`NXP_Kitty.cpp`).
#define KITTY_LOG_CHANNEL       2
#define KITTY_LOG_CHANNEL_LEVEL LOG_LEVEL_NOTICE

/// Kanał menu pokładowego.
#define MENU_LOG_CHANNEL 2
#define MENU_LOG_CHANNEL_LEVEL LOG_LEVEL_DEBUG

/// Kanał historycznej kamery Pixy (tylko błędy).
#define PIXY_LOG_CHANNEL 5
#define PIXY_LOG_CHANNEL_LEVEL LOG_LEVEL_ERROR

/// Kanał sterownika silników i PWM.
#define MOTOR_LOG_CHANNEL 2
#define MOTOR_LOG_CHANNEL_LEVEL LOG_LEVEL_DEBUG

/// Kanał czujników.
#define SENSOR_LOG_CHANNEL 2
#define SENSOR_LOG_CHANNEL_LEVEL LOG_LEVEL_DEBUG

/// Kanał algorytmu analizy toru.
#define TRACK_LOG_CHANNEL 4
#define TRACK_LOG_CHANNEL_LEVEL LOG_LEVEL_DEBUG

#endif