/**
 * @file uart_frame.cpp
 * @brief Implementacja maszyny stanów parsera ramek binarnych `UART_Frame`.
 *
 * Obsługuje wyszukiwanie 4-bajtowego nagłówka `FF FF FF FF`, zbieranie ładunku
 * do bufora 256 B oraz rozpoznawanie pojedynczego bajtu kończącego `FF`.
 *
 * W prostych słowach:
 * To tutaj znajduje się kod krok po kroku decydujący, czy bieżący bajt jest
 * częścią znacznika startu, właściwej wiadomości, czy jej końcem.
 */

#include "uart_frame.hpp"

/**
 * @brief Analizuje pojedynczy bajt w poszukiwaniu nagłówka `FF FF FF FF`.
 *
 * @param data Odebrany bajt ze strumienia UART.
 *
 * @note Gdy `frameIndex` osiągnie `sizeof(startOfFrame)` (czyli 4), maszyna stanów
 *       przechodzi do `State::RECEIVING_DATA`. Każdy niezgodny bajt zeruje `frameIndex`.
 *
 * @warning W połączeniu z `++frameIndex;` po odebraniu `endOfFrame` w
 *          `handleIncomingDataReception()`, po zakończeniu ramki `frameIndex` przyjmuje
 *          wartość 5 zamiast 0, przez co warunek `frameIndex == sizeof(startOfFrame)` (4)
 *          nie zadziała i nastąpi odczyt spoza tablicy `startOfFrame[5]`.
 *
 * W prostych słowach:
 * Sprawdza, czy kolejny bajt pasuje do oczekiwanego `0xFF`. Cztery trafienia z rzędu
 * otwierają odbiór właściwych danych; jakakolwiek inna wartość resetuje licznik od zera.
 */
void UART_Frame::handleHeaderReception(uint8_t data) {
  // Zabezpieczenie przed wyjściem poza tablicę startOfFrame (sprawdza dokładnie indeks == 4).
  if (frameIndex == sizeof(startOfFrame)) {
    frameIndex = 0;
    return;
  }
  
  if (startOfFrame[frameIndex] == data) {
    frameIndex++;

    // Header matched, switch to data reception state
    // Dopasowano pełny 4-bajtowy nagłówek (FF FF FF FF) -> przejście do odbioru danych.
    if (frameIndex == sizeof(startOfFrame)) {
      state = State::RECEIVING_DATA;
    }
  } else {
    // Reset if the header not matching
    // Niezgodny bajt przerywa sekwencję nagłówka — zaczynamy szukanie od początku.
    frameIndex = 0;
  }
}

/**
 * @brief Zapisuje dane ramki lub kończy jej odbiór po napotkaniu bajtu `endOfFrame` (`0xFF`).
 *
 * @param data Odebrany bajt ze strumienia UART.
 *
 * @note Jeśli liczba bajtów osiągnie rozmiar `dataBuffer` (256 B) bez napotkania `0xFF`,
 *       ramka jest odrzucana, a parser wraca do szukania kolejnego nagłówka.
 *
 * @warning Linia `++frameIndex;` po wywołaniu callbacku zwiększa `frameIndex` z 4 do 5
 *          (zamiast wyzerować go do 0) — szczegółowy opis w dokumentacji `handleHeaderReception()`.
 *
 * W prostych słowach:
 * Odkłada kolejne bajty wiadomości do tablicy. Jeśli pojawi się bajt końcowy `0xFF`,
 * wywołuje callback z gotowymi danymi i wraca do szukania następnej ramki.
 * Jeśli ramka okaże się za długa, zostaje bezpiecznie porzucona.
 */
void UART_Frame::handleIncomingDataReception(uint8_t data) {
  // Ochrona przed przepełnieniem bufora (porzucenie uszkodzonej lub zbyt długiej ramki).
  if (dataCount == sizeof(dataBuffer)) {
    dataCount = 0;
    state = State::RECEIVING_HEADER;
    return;
  }

  if(data == endOfFrame) {
    // Callback — przekazanie skompletowanego ładunku do warstwy aplikacji.
    onDataReceived(dataBuffer, dataCount);
    // Go to header reception — powrót do oczekiwania na nagłówek kolejnej ramki.
    state = State::RECEIVING_HEADER;
    ++frameIndex; // UWAGA: zwiększa indeks z 4 na 5 zamiast zerowania (frameIndex = 0).
    dataCount = 0;
  } else {
    // Store incoming data
    dataBuffer[dataCount] = data;
    ++dataCount;
  }
}

/**
 * @brief Główna pętla maszyny stanów przetwarzająca ciąg bajtów wejściowych.
 *
 * @param data   Wskaźnik na tablicę bajtów odebranych z UART.
 * @param length Liczba bajtów w tablicy `data`.
 *
 * W prostych słowach:
 * Przechodzi po wszystkich dostarczonych bajtach po kolei i kieruje każdy z nich
 * do funkcji obsługującej bieżący stan parsera (nagłówek albo dane).
 */
void UART_Frame::deserialize(const uint8_t* data, size_t length) {
  for(size_t i = 0; i != length; ++i) {
    switch (state) {
      case State::RECEIVING_HEADER:
        handleHeaderReception(data[i]);
        break;
      case State::RECEIVING_DATA:
        handleIncomingDataReception(data[i]);
        break;
      default:
        break;
    }
  }
}
