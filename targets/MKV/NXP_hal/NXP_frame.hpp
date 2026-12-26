/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_frame.hpp
 * @brief Starsza (historyczna) klasa ramki debugowej do wysyłania stanu pojazdu przez UART.
 *
 * W prostych słowach:
 * To jest starszy sposób pakowania danych z samochodu w jedną „kopertę” i wysyłania
 * ich do komputera. Obecnie klasa nie jest używana (zastąpiła ją 191-bajtowa ramka
 * pakowana bezpośrednio w `NXP_Kitty.cpp`), ale plik został w repozytorium jako część historii.
 *
 * @note Plik nie posiada `#pragma once` / include guarda i jest zakomentowany w `NXP_Kitty.hpp`.
 */
#include <cstdint>
#include <cstring>
#include "NXP_uart.hpp"

/**
 * @class NXP_Frame
 * @brief Pakuje zwarty (`__packed__`) nagłówek oraz ładunek telemetrii i wysyła go po `NXP_Uart`.
 *
 * W prostych słowach:
 * Składa stały znacznik początku (`0xFFFFFFFF`), długość danych oraz zestaw wartości
 * (linie, silniki, enkodery, serwo, wykryte wzorce) w jedną tablicę bajtów bez „dziur”
 * między polami i wysyła całość po porcie szeregowym.
 */
class NXP_Frame{
private:
    /// Nagłówek ramki (bez paddingu kompilatora dzięki `__packed__`).
    struct __attribute__((__packed__)) Header{
        uint32_t checkSum;      ///< Stały znacznik początku ramki (`0xFFFFFFFF`).
        uint16_t payloadLength; ///< Długość ładunku `payload` w bajtach.
    } header;

    /// Zwarty ładunek z podstawowym stanem pojazdu (historyczny format 2020).
    struct __attribute__((__packed__)) payload{
        uint8_t detectedSideLinesIndexes[2]{};
        int16_t motorsValues[2]{};
        int16_t encodersValues[2]{};
        int16_t servoValue = 0;
        uint8_t detectedObstacleSide = 0;
        bool detectedSpeedUpPattern = false;
        bool detectedSpeedDownPattern = false;
        bool detectedEmergencyBreakPattern = false;
        bool detectedStopPattern = false;
        bool crossroadDetected = false;
    } payload;

    NXP_Uart &uart;              ///< Referencja do portu UART używanego do wysyłki.
    uint8_t serializeBuffer[100]; ///< Statyczny bufor roboczy do sklejenia nagłówka i ładunku.

public:
    /**
     * @brief Tworzy obiekt ramki z nagłówkiem `0xFFFFFFFF` i przypisuje port UART.
     */
    NXP_Frame(NXP_Uart &uart) : header{0xFFFFFFFF, sizeof(payload)}, uart(uart){}

    /**
     * @brief Kopiuje nagłówek i ładunek do `serializeBuffer`, wysyła po UART i czyści ładunek.
     *
     * W prostych słowach:
     * „Zakleja kopertę”, wrzuca ją do portu szeregowego i opróżnia formularz na kolejne dane.
     */
    void sendFrameProc(){
        memcpy(serializeBuffer, &header, sizeof(header));
        memcpy(serializeBuffer + sizeof(header), &payload, header.payloadLength);
        uart.write(serializeBuffer, sizeof(header) + header.payloadLength);
        clearPayload();
    }

    /**
     * @brief Wypełnia wszystkie pola ładunku aktualnymi danymi pojazdu.
     *
     * W prostych słowach:
     * Wpisuje bieżący stan czujników, silników i wykrytych zdarzeń do struktury ramki,
     * żeby była gotowa do wysłania.
     */
    void setPayload(uint8_t *lines, int16_t *motors, int16_t *encoders, int16_t servo, uint8_t obstacle, bool speedUp, bool speedDown, bool emergencyBreak, bool stop, bool crossroad){
        memcpy(payload.detectedSideLinesIndexes, lines, sizeof(payload.detectedSideLinesIndexes));
        memcpy(payload.motorsValues, motors, sizeof(payload.motorsValues));
        memcpy(payload.encodersValues, encoders, sizeof(payload.encodersValues));
        payload.servoValue = servo;
        payload.detectedObstacleSide = obstacle;
        payload.detectedSpeedUpPattern = speedUp;
        payload.detectedSpeedDownPattern = speedDown;
        payload.detectedEmergencyBreakPattern = emergencyBreak;
        payload.detectedStopPattern = stop;
        payload.crossroadDetected = crossroad;
    }

private:
    /**
     * @brief Zeruje pola ładunku po wysłaniu ramki.
     * @warning Inicjalizator zawiera mniej pól niż struktura `payload` (pozostałe zerowane są domyślnie przez C++).
     */
    void clearPayload(){
        payload = {{}, {}, {}, false, false, false, false};
    }

};