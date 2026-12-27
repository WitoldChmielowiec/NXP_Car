/**
 * @file SimBoard.hpp
 * @brief Symulator płyty NXP_Car v2 dla hosta — zegar, UART, GPIO, I2C, kamera, silniki i czujniki.
 *
 * W prostych słowach:
 * To „makieta” całego autka działająca na zwykłym komputerze zamiast na mikrokontrolerze.
 * Zamiast prawdziwych układów elektronicznych pamięta w zwykłych zmiennych, co zostało
 * wysłane lub ustawione, dzięki czemu testy i demo mogą sprawdzać firmware bez sprzętu.
 */

#pragma once

#include "kitty/hal/IBoard.hpp"
#include "kitty/hal/II2c.hpp"
#include "kitty/platform/rt1062/OledI2c.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace kitty::sim {

/**
 * @class SimClock
 * @brief Programowy zegar milisekundowy — testowy zamiennik `rt1062::SystemClock`.
 *
 * W prostych słowach:
 * Zamiast liczyć prawdziwe sekundy, trzyma czas w jednej liczbie. Test może go
 * przesuwać ręcznie (`advanceMs`, `setMs`), żeby symulować upływ czasu.
 */
class SimClock final : public IClock {
public:
    /** @brief Zwraca bieżący czas w milisekundach. @return Czas [ms]. */
    uint32_t millis() override { return ms_; }
    /** @brief Zwraca bieżący czas w mikrosekundach. @return Czas [us] (milisekundy × 1000). */
    uint32_t micros() override { return ms_ * 1000u; }
    /** @brief „Czeka” podaną liczbę milisekund, przesuwając zegar do przodu. @param ms Czas oczekiwania [ms]. */
    void     delayMs(uint32_t ms) override { ms_ += ms; }
    /** @brief Ręcznie przesuwa zegar do przodu (pomocnik symulacji). @param ms Liczba milisekund. */
    void     advanceMs(uint32_t ms) { ms_ += ms; }
    /** @brief Ustawia zegar na dokładnie podany czas. @param ms Nowy czas [ms]. */
    void     setMs(uint32_t ms) { ms_ = ms; }

private:
    uint32_t ms_ = 0; ///< Bieżący czas symulacji w milisekundach.
};

/**
 * @class SimUart
 * @brief Symulowany port UART — zapisuje wysłane bajty i pozwala testowi wstrzykiwać bajty odbierane.
 *
 * W prostych słowach:
 * Udaje „głos i słuch” autka. Wszystko, co firmware wysyła, ląduje w buforze `tx_`,
 * a test może przez `injectRx()` podać bajt tak, jakby przyszedł z komputera.
 */
class SimUart final : public IUart {
public:
    /** @brief Inicjalizacja portu — w symulatorze nic nie robi. */
    void init() override {}
    /** @brief Zapisuje pojedynczy bajt do bufora wysłanych danych. @param byte Bajt do wysłania. */
    void write(uint8_t byte) override { tx_.push_back(byte); }
    /**
     * @brief Zapisuje blok bajtów do bufora wysłanych danych.
     * @param data Wskaźnik na dane (jeśli `nullptr`, nic się nie dzieje).
     * @param length Liczba bajtów do zapisania.
     */
    void write(const uint8_t* data, std::size_t length) override {
        if (data != nullptr) tx_.insert(tx_.end(), data, data + length);
    }
    /**
     * @brief Rejestruje funkcję zwrotną wywoływaną przy odebraniu bajtu.
     * @param callback Funkcja odbierająca bajt.
     * @param context Wskaźnik kontekstu przekazywany do funkcji.
     */
    void setRxCallback(RxCallback callback, void* context) override {
        callback_ = callback;
        context_  = context;
    }

    /**
     * @brief Wstrzykuje bajt „z zewnątrz” i wywołuje zarejestrowaną funkcję odbioru.
     * @param byte Odebrany bajt.
     *
     * W prostych słowach:
     * Udaje, że po kablu przyszedł nowy znak — jeśli firmware podłączył parser,
     * od razu go o tym powiadamia.
     */
    void injectRx(uint8_t byte) {
        if (callback_ != nullptr) callback_(context_, byte);
    }
    /** @brief Zwraca bufor wszystkich wysłanych bajtów. @return Referencja do danych nadawczych. */
    const std::vector<uint8_t>& tx() const { return tx_; }
    /** @brief Czyści bufor wysłanych bajtów. */
    void clearTx() { tx_.clear(); }

private:
    std::vector<uint8_t> tx_; ///< Bufor bajtów wysłanych przez firmware.
    RxCallback callback_ = nullptr; ///< Zarejestrowana funkcja odbioru bajtów (może być pusta).
    void*      context_  = nullptr; ///< Kontekst przekazywany do `callback_`.
};

/**
 * @class SimGpio
 * @brief Symulowana linia GPIO. Przyciski działają w logice odwrotnej (aktywne w stanie niskim).
 *
 * W prostych słowach:
 * Pamięta dwa stany: co firmware „wypisuje” na pin (`outputLevel_`) i co pin „widzi”
 * na wejściu (`inputLevel_`). Test może nacisnąć przycisk przez `setPressed()`.
 */
class SimGpio final : public IGpio {
public:
    /**
     * @brief Konstruktor symulowanego pinu.
     * @param inputHigh Początkowy poziom wejścia (`true` = wysoki, np. przycisk puszczony).
     */
    explicit SimGpio(bool inputHigh = true) : inputLevel_(inputHigh) {}

    /** @brief Inicjalizacja pinu — w symulatorze nic nie robi. */
    void init() override {}
    /** @brief Ustawia stan wyjścia. @param high `true` = stan wysoki, `false` = niski. */
    void write(bool high) override { outputLevel_ = high; }
    /** @brief Zwraca aktualny stan wejścia. @return `true`, jeśli wejście jest w stanie wysokim. */
    bool read() override { return inputLevel_; }
    /** @brief Neguje stan wyjścia (0→1 lub 1→0). */
    void toggle() override { outputLevel_ = !outputLevel_; }

    /** @brief Wymusza stan wejścia (używane przez testy i `SimBoard`). @param high Nowy poziom wejścia. */
    void simulateInput(bool high) { inputLevel_ = high; }
    /** @brief Symuluje naciśnięcie lub puszczenie przycisku (aktywnego w stanie niskim). @param pressed `true` = wciśnięty. */
    void setPressed(bool pressed) { inputLevel_ = !pressed; }
    /** @brief Zwraca ostatnio ustawiony stan wyjścia. @return Poziom wyjścia pinu. */
    bool outputLevel() const { return outputLevel_; }

private:
    bool inputLevel_  = true;  ///< Stan widziany na wejściu pinu (domyślnie wysoki).
    bool outputLevel_ = false; ///< Stan ustawiony na wyjściu pinu (domyślnie niski).
};

/**
 * @class SimI2c
 * @brief Symulowana magistrala I2C — zapisuje każdą transakcję zapisu do późniejszej weryfikacji.
 *
 * W prostych słowach:
 * Zamiast naprawdę wysyłać dane po dwóch kabelkach, odkłada je na listę „co i pod jaki adres
 * wysłał sterownik OLED”. Dzięki temu test może sprawdzić, czy ekran dostał właściwe rozkazy.
 */
class SimI2c final : public II2c {
public:
    /**
     * @struct Transaction
     * @brief Pojedynczy zapis na magistralę I2C: adres urządzenia i skopiowane bajty danych.
     *
     * W prostych słowach:
     * Jedna „koperta” wysłana po I2C — do kogo (`address`) i z jaką zawartością (`data`).
     */
    struct Transaction {
        uint8_t              address; ///< Adres 7-bitowy urządzenia I2C (np. `0x3C` dla OLED).
        std::vector<uint8_t> data;    ///< Bajty przesłane w tej transakcji.
    };

    /** @brief Inicjalizacja magistrali — zwiększa licznik wywołań `initCount`. */
    void init() override { ++initCount; }
    /**
     * @brief Zapisuje transakcję do historii.
     * @param address Adres urządzenia I2C.
     * @param data Wskaźnik na dane do zapisania.
     * @param length Liczba bajtów.
     * @return Zawsze `true` (symulowany zapis zawsze się udaje).
     *
     * W prostych słowach:
     * Kopiuje wysłane bajty do listy transakcji, żeby test mógł później sprawdzić,
     * co dokładnie trafiło na magistralę.
     */
    bool write(uint8_t address, const uint8_t* data, std::size_t length) override {
        transactions.push_back(Transaction{address, std::vector<uint8_t>(data, data + length)});
        return true;
    }

    int                      initCount = 0; ///< Ile razy wywołano `init()`.
    std::vector<Transaction> transactions;  ///< Historia wszystkich wykonanych zapisów I2C.
};

/**
 * @class SimCamera
 * @brief Symulowana kamera liniowa — klatki są podawane ręcznie przez scenariusz lub test.
 *
 * W prostych słowach:
 * Zamiast czytać prawdziwe światło z toru, trzyma ostatnio wstrzykniętą klatkę i flagę gotowości.
 * Firmware odbiera ją dokładnie tak samo jak z prawdziwego czujnika.
 */
class SimCamera final : public ILineCamera {
public:
    /** @brief Zeruje bufor klatki i czyści flagę gotowości. */
    void init() override {
        frame_.fill(0);
        ready_ = false;
    }
    /** @brief Włącza kamerę (pozwala na przyjmowanie klatek). */
    void start() override { enabled_ = true; }
    /** @brief Wyłącza kamerę i czyści flagę gotowości nowej klatki. */
    void stop() override {
        enabled_ = false;
        ready_   = false;
    }
    /** @brief Sprawdza, czy czeka nowa klatka. @return `true`, jeśli klatka jest gotowa do odczytu. */
    bool isFrameReady() const override { return ready_; }
    /**
     * @brief Odczytuje gotową klatkę i zużywa flagę gotowości.
     * @param out Bufor, do którego zostanie skopiowana klatka.
     * @return `true`, jeśli klatka została odczytana; `false`, gdy brak gotowej klatki.
     *
     * W prostych słowach:
     * Oddaje firmware'owi obraz zapisany przez test i zaznacza, że został już zużyty.
     */
    bool readFrame(LineFrame& out) override {
        if (!ready_) return false;
        out    = frame_;
        ready_ = false;
        return true;
    }
    /** @brief Zwraca aktualnie zapisaną klatkę bez jej zużywania. @return Referencja do bufora klatki. */
    const LineFrame& frame() const override { return frame_; }

    /** @brief Podkłada nową klatkę i oznacza ją jako gotową. @param frame Klatka do „zobaczenia” przez kamerę. */
    void injectFrame(const LineFrame& frame) {
        frame_ = frame;
        ready_ = true;
    }

private:
    LineFrame frame_{};          ///< Ostatnio wstrzyknięta klatka kamery.
    bool      enabled_ = false;  ///< Czy kamera została uruchomiona przez `start()`.
    bool      ready_   = false;  ///< Czy w `frame_` czeka nowa, nieodczytana klatka.
};

/**
 * @class SimMotor
 * @brief Symulowany silnik napędowy — zapamiętuje ostatnio ustawioną moc i stan hamulca.
 *
 * W prostych słowach:
 * Nie kręci prawdziwym kołem, tylko notuje, jakie polecenia dostał od sterownika:
 * jaką moc, czy jest włączony i czy ma hamować.
 */
class SimMotor final : public IMotor {
public:
    /** @brief Resetuje stan silnika: moc 0, wyłączony, bez hamowania. */
    void init() override {
        power_   = 0.0f;
        enabled_ = false;
        braking_ = false;
    }
    /** @brief Ustawia moc silnika i kasuje flagę hamowania. @param power Wartość mocy (zwykle -1..1). */
    void setPower(float power) override {
        power_   = power;
        braking_ = false;
    }
    /** @brief Hamuje: zeruje moc i ustawia flagę hamowania. */
    void brake() override {
        power_   = 0.0f;
        braking_ = true;
    }
    /** @brief Włącza lub wyłącza silnik. @param enabled Żądany stan włączenia. */
    void setEnabled(bool enabled) override { enabled_ = enabled; }
    /** @brief Zwraca ostatnio ustawioną moc. @return Moc silnika. */
    float power() const override { return power_; }
    /** @brief Zwraca stan włączenia silnika. @return `true`, jeśli silnik jest włączony. */
    bool  enabled() const override { return enabled_; }
    /** @brief Zwraca, czy silnik jest w stanie hamowania. @return `true`, jeśli aktywne jest hamowanie. */
    bool  braking() const { return braking_; }

private:
    float power_   = 0.0f;  ///< Ostatnio ustawiona moc silnika.
    bool  enabled_ = false; ///< Czy silnik jest włączony.
    bool  braking_ = false; ///< Czy aktywny jest hamulec.
};

/**
 * @class SimServo
 * @brief Symulowane serwo skrętu — zapisuje ostatnie znormalizowane wychylenie.
 *
 * W prostych słowach:
 * Pamięta, w którą stronę i jak mocno firmware chce skręcić koła (zakres -1..1),
 * żeby test mógł sprawdzić poprawność sterowania.
 */
class SimServo final : public IServo {
public:
    /** @brief Zeruje pozycję serwa. */
    void init() override { position_ = 0.0f; }
    /** @brief Ustawia znormalizowaną pozycję serwa. @param normalized Wychylenie w zakresie -1..1. */
    void setPosition(float normalized) override { position_ = normalized; }
    /** @brief Ustawia serwo w położeniu środkowym (0). */
    void center() override { position_ = 0.0f; }
    /** @brief Wyłącza serwo — w symulatorze nic nie robi. */
    void disable() override {}
    /** @brief Zwraca ostatnio ustawioną pozycję serwa. @return Znormalizowane wychylenie. */
    float position() const override { return position_; }

private:
    float position_ = 0.0f; ///< Ostatnio ustawione wychylenie serwa.
};

/**
 * @class SimUltrasonic
 * @brief Symulowany czujnik ultradźwiękowy — test wstrzykuje odległość i flagę gotowości.
 *
 * W prostych słowach:
 * Udaje czujnik HC-SR04. Zamiast mierzyć odbicie dźwięku, zwraca odległość podaną przez test
 * i jednorazowo zgłasza gotowość nowego pomiaru.
 */
class SimUltrasonic final : public IUltrasonic {
public:
    /** @brief Resetuje czujnik do stanu braku echa i braku gotowego pomiaru. */
    void init() override {
        distanceMm_ = kNoEcho;
        ready_      = false;
    }
    /** @brief Sprawdza, czy jest nowy pomiar. @return `true`, jeśli pomiar czeka na odczyt. */
    bool isReady() const override { return ready_; }
    /** @brief Zwraca odległość i zużywa flagę gotowości. @return Zmierzona odległość [mm]. */
    uint16_t getDistanceMm() override {
        ready_ = false;
        return distanceMm_;
    }

    /**
     * @brief Wstrzykuje nowy pomiar odległości i oznacza go jako gotowy.
     * @param distanceMm Odległość [mm].
     */
    void injectDistance(uint16_t distanceMm) {
        distanceMm_ = distanceMm;
        ready_      = true;
    }

private:
    uint16_t distanceMm_ = kNoEcho; ///< Ostatnio wstrzyknięta odległość [mm].
    bool     ready_      = false;   ///< Czy w `distanceMm_` czeka nowy pomiar.
};

/**
 * @class SimBoard
 * @brief Kompletna symulowana płyta auta — łączy wszystkie peryferia na potrzeby testów hosta i demo.
 *
 * W prostych słowach:
 * To jedna „płytka” zbudowana z symulatorów: zegara, UART, I2C/OLED, dwóch kamer, silnika,
 * serwa, czujnika odległości, przycisków i diody. Firmware dostaje ją zamiast prawdziwego sprzętu
 * i nie wie, że działa w symulacji.
 */
class SimBoard final : public IBoard {
public:
    /** @brief Konstruktor — tworzy wewnętrzne peryferia i podpina wyświetlacz OLED pod symulowaną magistralę I2C. */
    SimBoard();

    /**
     * @brief Inicjalizuje wszystkie symulowane peryferia.
     *
     * W prostych słowach:
     * Przygotowuje wyświetlacz, obie kamery (i je uruchamia), silnik, serwo oraz czujnik odległości,
     * żeby firmware mógł od razu z nich korzystać.
     */
    void init() override;

    /** @brief Zwraca symulowany zegar. @return Referencja do `SimClock`. */
    IClock&      clock() override { return clock_; }
    /** @brief Zwraca symulowany UART. @return Referencja do `SimUart`. */
    IUart&       uart() override { return uart_; }
    /** @brief Zwraca sterownik wyświetlacza OLED podłączony do symulowanego I2C. @return Referencja do `rt1062::OledI2c`. */
    IDisplay&    display() override { return display_; }
    /**
     * @brief Zwraca kamerę wskazanego gniazda.
     * @param slot Gniazdo kamery (`CameraSlot::A` lub `B`).
     * @return Referencja do interfejsu `ILineCamera`.
     */
    ILineCamera& camera(CameraSlot slot) override;
    /** @brief Zwraca symulowany silnik napędowy. @return Referencja do `SimMotor`. */
    IMotor&      motor() override { return motor_; }
    /** @brief Zwraca symulowane serwo skrętu. @return Referencja do `SimServo`. */
    IServo&      servo() override { return servo_; }
    /** @brief Zwraca symulowany czujnik ultradźwiękowy. @return Referencja do `SimUltrasonic`. */
    IUltrasonic& ultrasonic() override { return ultrasonic_; }
    /**
     * @brief Zwraca przycisk o podanym identyfikatorze.
     * @param id Identyfikator przycisku (`Page`, `Plus`, `Minus`, `Run`).
     * @return Referencja do linii GPIO przycisku.
     */
    IGpio&       button(ButtonId id) override;
    /** @brief Zwraca diodę statusu LED. @return Referencja do linii GPIO diody. */
    IGpio&       statusLed() override { return statusLed_; }

    // ---- Pomocniki symulacji ----
    /**
     * @brief Wstrzykuje klatkę obrazu do wybranej kamery.
     * @param slot Gniazdo kamery.
     * @param frame Klatka do podania firmware'owi.
     */
    void injectFrame(CameraSlot slot, const LineFrame& frame);
    /** @brief Wciska przycisk o podanym identyfikatorze. @param id Identyfikator przycisku. */
    void pressButton(ButtonId id);
    /** @brief Puszcza przycisk o podanym identyfikatorze. @param id Identyfikator przycisku. */
    void releaseButton(ButtonId id);
    /** @brief Wstrzykuje odległość z czujnika ultradźwiękowego. @param distanceMm Odległość [mm]. */
    void injectDistance(uint16_t distanceMm);
    /** @brief Wstrzykuje odebrany bajt UART do firmware'u. @param byte Bajt z zewnątrz. */
    void injectUart(uint8_t byte);
    /** @brief Przesuwa symulowany zegar do przodu. @param ms Liczba milisekund. */
    void advanceMs(uint32_t ms);

    // ---- Konkretne akcesory do asercji ----
    /** @brief Zwraca symulowany zegar jako `SimClock`. @return Referencja do `SimClock`. */
    SimClock&       simClock() { return clock_; }
    /** @brief Zwraca symulowany UART jako `SimUart`. @return Referencja do `SimUart`. */
    SimUart&        simUart() { return uart_; }
    /** @brief Zwraca symulowaną magistralę I2C. @return Referencja do `SimI2c`. */
    SimI2c&         simI2c() { return i2c_; }
    /**
     * @brief Zwraca symulowaną kamerę wskazanego gniazda jako `SimCamera`.
     * @param slot Gniazdo kamery.
     * @return Referencja do `SimCamera`.
     */
    SimCamera&      simCamera(CameraSlot slot);
    /** @brief Zwraca symulowany silnik jako `SimMotor`. @return Referencja do `SimMotor`. */
    SimMotor&       simMotor() { return motor_; }
    /** @brief Zwraca symulowane serwo jako `SimServo`. @return Referencja do `SimServo`. */
    SimServo&       simServo() { return servo_; }
    /** @brief Zwraca symulowany czujnik ultradźwiękowy jako `SimUltrasonic`. @return Referencja do `SimUltrasonic`. */
    SimUltrasonic&  simUltrasonic() { return ultrasonic_; }
    /**
     * @brief Zwraca symulowane GPIO wskazanego przycisku jako `SimGpio`.
     * @param id Identyfikator przycisku.
     * @return Referencja do `SimGpio`.
     */
    SimGpio&        buttonGpio(ButtonId id);
    /** @brief Zwraca diodę LED jako `SimGpio`. @return Referencja do `SimGpio`. */
    SimGpio&        led() { return statusLed_; }
    /** @brief Zwraca sterownik OLED (do odczytu tekstu wierszy w testach). @return Referencja do `rt1062::OledI2c`. */
    rt1062::OledI2c& oled() { return display_; }

private:
    SimClock        clock_;      ///< Symulowany zegar systemowy.
    SimUart         uart_;       ///< Symulowany port szeregowy UART.
    SimI2c          i2c_;        ///< Symulowana magistrala I2C.
    rt1062::OledI2c display_;    ///< Sterownik OLED podłączony do `i2c_` (adres 0x3C).

    SimCamera       camA_;       ///< Symulowana kamera w gnieździe A.
    SimCamera       camB_;       ///< Symulowana kamera w gnieździe B.
    SimMotor        motor_;      ///< Symulowany silnik napędowy.
    SimServo        servo_;      ///< Symulowane serwo skrętu.
    SimUltrasonic   ultrasonic_; ///< Symulowany czujnik ultradźwiękowy.

    SimGpio         buttonPage_;  ///< Symulowany przycisk PAGE.
    SimGpio         buttonPlus_;  ///< Symulowany przycisk PLUS.
    SimGpio         buttonMinus_; ///< Symulowany przycisk MINUS.
    SimGpio         buttonRun_;   ///< Symulowany przycisk RUN.
    SimGpio         statusLed_{false}; ///< Symulowana dioda statusu LED (domyślnie zgaszona).
};

} // namespace kitty::sim
