/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_I2C.hpp
 * @brief Nagłówek sterownika magistrali I2C w trybie Master (blokującym) dla MKV58F24.
 *
 * Interfejs wzorowany na bibliotece Arduino `Wire` (`beginTransmission`, `write`,
 * `endTransmission`, `requestFrom`, `read`) i oparty na NXP FSL SDK (`fsl_i2c.h`).
 *
 * W prostych słowach:
 * Ten plik opisuje obsługę dwuprzewodowej magistrali I2C (linie SDA i SCL). W autku
 * NXP Cup służy ona do rozmowy z zewnętrznymi czujnikami lub ekspanderami — procesor
 * działa jako „szef” (Master), który wybiera adres urządzenia i wysyła lub odbiera bajty.
 */

#pragma once
#include "HALina.hpp"
#include "NXP_gpio.hpp"
#include "fsl_i2c.h"

/**
 * @class NXP_I2C
 * @brief Sterownik magistrali I2C (tryb Master, transmisja blokująca) z buforami 20-bajtowym TX/RX.
 *
 * W prostych słowach:
 * Klasa działa jak mała poczta na dwa przewody: najpierw pakuje bajty do wysłania
 * do koperty (`txBuffer`), potem jednym poleceniem wysyła je na magistralę, albo
 * prosi czujnik o paczkę danych i pozwala ją odczytywać bajt po bajcie.
 *
 * @warning Bufory `txBuffer` i `rxBuffer` mają stały rozmiar 20 bajtów i nie posiadają
 * kontroli przepełnienia (bounds checking).
 * @note Nazwa pola/parametru `baudrade` jest celowo zachowana (literówka w oryginalnym kodzie).
 */
class NXP_I2C{
    // TX
    uint8_t txBuffer [20];      ///< Stały bufor nadawczy (maks. 20 bajtów, włącznie z bajtem adresu).
    uint8_t dataInTxBuffer = 0; ///< Aktualna liczba bajtów zapisanych w `txBuffer`.
    uint8_t txAddress = 0;      ///< 7-bitowy adres odbiorcy przesunięty w lewo o 1 (bit R/W = 0).

    // RX
    uint8_t rxBuffer [20];      ///< Stały bufor odbiorczy (maks. 20 bajtów).
    uint8_t dataToRead = 0;     ///< Indeks następnego bajtu do odczytania z `rxBuffer`.
    uint8_t rxAddress = 0;      ///< 7-bitowy adres urządzenia przesunięty w lewo o 1 z bitem odczytu (R/W = 1).
    I2C_Type *base;             ///< Wskaźnik na rejestr bazowy modułu sprzętowego I2C (np. `I2C0`).

    NXP_PORT& sdaPort;          ///< Konfiguracja multipleksera pinu danych SDA.
    NXP_PORT& sclPort;          ///< Konfiguracja multipleksera pinu zegara SCL.

    uint32_t baudrade = 0;      ///< Prędkość magistrali I2C w bitach na sekundę (np. 100000 lub 400000 bps).
public:
    /**
     * @brief Konstruktor przechowujący konfigurację magistrali I2C.
     * @param base Wskaźnik na peryferium I2C (`I2C0`, `I2C1` itp.).
     * @param sdaPort Obiekt konfiguracji pinu SDA.
     * @param sclPort Obiekt konfiguracji pinu SCL.
     * @param baudrade Prędkość transmisji w bps.
     *
     * W prostych słowach:
     * Zapamiętuje, którego kontrolera I2C, jakich dwóch pinów i jakiej prędkości używać.
     */
    NXP_I2C(I2C_Type *base, NXP_PORT& sdaPort, NXP_PORT& sclPort, uint32_t baudrade) : base(base), sdaPort(sdaPort), sclPort(sclPort), baudrade(baudrade) {}

    /**
     * @brief Konfiguruje piny SDA/SCL, inicjalizuje kontroler I2C jako Master i czyści flagi statusu.
     *
     * W prostych słowach:
     * Przełącza wybrane nóżki procesora w tryb I2C i uruchamia kontroler z wybraną prędkością.
     */
    void init();

    /**
     * @brief Rozpoczyna przygotowanie ramki nadawczej dla urządzenia o podanym 7-bitowym adresie.
     * @param address 7-bitowy adres urządzenia podrzędnego (Slave).
     *
     * W prostych słowach:
     * Otwiera nową wiadomość i wpisuje na początek adres odbiorcy z bitem „chcę wysłać”.
     */
    void beginTransmission(uint8_t address);

    /**
     * @brief Dopisuje pojedynczy bajt danych lub numer rejestru do bufora nadawczego TX.
     * @param reg Bajt do wysłania.
     *
     * W prostych słowach:
     * Wkłada kolejny bajt do koperty, która zostanie wysłana dopiero przy `endTransmission()`.
     */
    void write(uint8_t reg);

    /**
     * @brief Blokująco wysyła zgromadzony bufor TX na magistralę I2C i zeruje licznik.
     *
     * W prostych słowach:
     * Wysyła wszystkie spakowane bajty przewodami I2C i czeka, aż procesor skończy nadawanie.
     */
    void endTransmission();

    /**
     * @brief Wysyła bajt adresu z bitem odczytu i blokująco odbiera `count` bajtów do `rxBuffer`.
     * @param address 7-bitowy adres urządzenia Slave.
     * @param count Liczba bajtów do odczytania (powinna być <= 20).
     *
     * W prostych słowach:
     * Prosi czujnik o konkretną liczbę bajtów odpowiedzi i zapisuje je do wewnętrznego bufora.
     */
    void requestFrom(uint8_t address, uint8_t count);

    /**
     * @brief Zwraca kolejny bajt z bufora odbiorczego RX i przesuwa indeks odczytu.
     * @return Kolejny odebrany bajt z `rxBuffer`.
     *
     * W prostych słowach:
     * Wyciąga następną liczbę z odebranej paczki danych.
     */
    uint8_t read();
};