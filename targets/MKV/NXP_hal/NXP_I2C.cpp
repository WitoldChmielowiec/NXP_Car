/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_I2C.cpp
 * @brief Implementacja sterownika magistrali I2C opartego na NXP FSL SDK (`fsl_i2c.h`).
 *
 * W prostych słowach:
 * Zawiera właściwy kod sterujący wysyłaniem i odbieraniem bajtów po magistrali I2C.
 * Wykorzystuje gotowe funkcje blokujące biblioteki NXP SDK.
 */

#include "NXP_I2C.hpp"

/**
 * @brief Inicjalizuje multipleksery pinów SDA/SCL oraz kontroler I2C w trybie Master.
 *
 * Pobiera domyślną konfigurację z FSL SDK, ustawia prędkość `baudrade`, przekazuje
 * częstotliwość zegara szyny (`CLOCK_GetBusClkFreq()`), czyści wszystkie flagi statusu
 * (`0xFF`) i włącza peryferium.
 *
 * W prostych słowach:
 * Ustawia piny pod I2C, uruchamia kontroler z wybraną prędkością i „zeruje” stare błędy.
 */
void NXP_I2C::init() {
    sdaPort.setMux();
    sclPort.setMux();

    i2c_master_config_t masterConfig;
    I2C_MasterGetDefaultConfig(&masterConfig);
    masterConfig.baudRate_Bps = baudrade;
    I2C_MasterInit(base, &masterConfig, CLOCK_GetBusClkFreq());
    I2C_MasterClearStatusFlags(base, 0xFF); // Wyczyszczenie wszystkich flag statusu I2C.
    I2C_Enable(base, true);
}

/**
 * @brief Przygotowuje bufor nadawczy, wpisując na pozycję 0 adres z bitem zapisu (`0`).
 * @param address 7-bitowy adres urządzenia Slave.
 *
 * W prostych słowach:
 * Przesuwa 7-bitowy adres o jedno miejsce w lewo (robi miejsce na bit odczyt/zapis = 0)
 * i umieszcza go jako pierwszy bajt w buforze do wysłania.
 *
 * @note Pierwszym bajtem bufora `txBuffer` staje się bajt adresowy; kolejne wywołania
 * `write()` dopisują dane na pozycje `1..19`.
 */
void NXP_I2C::beginTransmission(uint8_t address) {
    txAddress      = address << 1; // Bit 0 = 0 oznacza operację zapisu (W).
    txBuffer[0]    = txAddress;
    dataInTxBuffer = 1;
}

/**
 * @brief Dopisuje pojedynczy bajt do bufora nadawczego `txBuffer`.
 * @param reg Bajt danych lub adres rejestru urządzenia podrzędnego.
 *
 * W prostych słowach:
 * Dokłada jeden bajt na koniec kolejki nadawczej.
 *
 * @warning Brak sprawdzenia, czy `dataInTxBuffer < 20` (ryzyko przepełnienia bufora).
 */
void NXP_I2C::write(uint8_t reg) { txBuffer[dataInTxBuffer++] = reg; }

/**
 * @brief Wysyła zawartość bufora `txBuffer` w trybie blokującym i resetuje licznik.
 *
 * W prostych słowach:
 * Faktycznie wypuszcza zgromadzone bajty na przewody I2C i czeka, aż wszystkie przejdą.
 *
 * @note Zwracany kod błędu (`status_t`) z `I2C_MasterWriteBlocking` nie jest sprawdzany.
 * @warning Funkcja jest blokująca — może zatrzymać pętlę główną przy błędzie magistrali.
 */
void NXP_I2C::endTransmission() {
    I2C_MasterWriteBlocking(base, txBuffer, dataInTxBuffer, kI2C_TransferDefaultFlag);
    dataInTxBuffer = 0;
}

/**
 * @brief Żąda odczytu `count` bajtów z urządzenia o 7-bitowym adresie `address`.
 * @param address 7-bitowy adres urządzenia Slave.
 * @param count Liczba bajtów do odebrania (maks. 20).
 *
 * W prostych słowach:
 * Wysyła adres z bitem „chcę czytać” bez zakańczania transmisji (flaga `NoStop`),
 * a następnie natychmiast odbiera odpowiedź bez ponownego wysyłania startu (`NoStart`).
 *
 * @note Zwracane kody statusu SDK nie są sprawdzane.
 * @warning Brak sprawdzenia `count <= 20` (ryzyko przepełnienia `rxBuffer`).
 */
void NXP_I2C::requestFrom(uint8_t address, uint8_t count) {
    dataToRead = 0;
    rxAddress  = address << 1 | 1u; // Bit 0 = 1 oznacza operację odczytu (R).

    // Najpierw wyślij bajt adresu bez sygnału STOP, potem odbierz dane bez nowego START.
    I2C_MasterWriteBlocking(base, &rxAddress, 1, kI2C_TransferDefaultFlag | kI2C_TransferNoStopFlag);
    I2C_MasterReadBlocking(base, rxBuffer, count, kI2C_TransferDefaultFlag | kI2C_TransferNoStartFlag);
}

/**
 * @brief Odczytuje kolejny bajt z bufora odbiorczego `rxBuffer`.
 * @return Bajt spod indeksu `dataToRead` (z postinkrementacją).
 *
 * W prostych słowach:
 * Podaje kolejną odebraną wartość z czujnika.
 *
 * @warning Brak zabezpieczenia przed wyjściem indeksu `dataToRead` poza zakres 20 bajtów.
 */
uint8_t NXP_I2C::read() { return rxBuffer[dataToRead++]; }