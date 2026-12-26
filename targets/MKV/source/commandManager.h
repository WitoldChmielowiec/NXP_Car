/**
 * @file commandManager.h
 * @brief Deklaracje funkcji zwrotnych (callbacków) dla historycznego terminala komend tekstowych.
 *
 * W prostych słowach:
 * To jest lista trzech prostych poleceń tekstowych („ustaw silniki”, „ustaw serwo”, „stop”)
 * ze starszej wersji programu. Obecnie plik `commandManager.cpp` jest wyłączony z kompilacji
 * w `targets/MKV/target.cmake` — zastąpiły go szybkie komendy jednobajtowe w `Kitty::uartCallback()`.
 */

#pragma once

/** @brief Ustawia jednakową moc na obu silnikach na podstawie tekstu komendy `m <wartość>`. */
void motorsCallback(const char*);
/** @brief Ustawia wychylenie serwa skrętu na podstawie tekstu komendy `s <wartość>`. */
void servoCallback(const char*);
/** @brief Zatrzymuje oba silniki i wyłącza sygnał PWM serwa (komenda `st`). */
void stopCallback(const char*);

