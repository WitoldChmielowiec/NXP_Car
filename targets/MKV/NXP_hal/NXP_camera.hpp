/**
 * @file NXP_camera.hpp
 * @brief Nagłówek sterownika 128-pikselowej kamery liniowej (interfejs SI + CLK + ADC).
 *
 * Automat stanów napędzany przerwaniem timera PIT generuje sekwencję sygnałów `SI` (Start
 * Integration) oraz `CLK` (Clock), a dla każdego z 128 pikseli wyzwala pomiar HSADC
 * (8-krotnie uśredniany w celu redukcji szumu).
 *
 * W prostych słowach:
 * To są „oczy” naszego autka NXP Cup. Kamera liniowa widzi jeden poziomy pasek przed
 * samochodem (128 punktów jasności). Na podstawie ciemnych linii na jasnym torze autko
 * wie, gdzie jest trasa i jak skręcać.
 */
#pragma once
#include "NXP_gpio.hpp"
#include "NXP_PIT.hpp"
#include "NXP_adc.hpp"
#include "NXP_uart.hpp"

/**
 * @class NXP_Camera
 * @brief Sterownik kamery liniowej 128 px z uśrednianiem 8 próbek HSADC i wysyłką debugową UART.
 *
 * W prostych słowach:
 * Krok po kroku „wyklika” z kamery wszystkie 128 pikseli, każdy mierzy 8 razy i uśrednia,
 * zapisuje cały obrazek do tablicy `buffer1Data`, a na żądanie potrafi go też wysłać
 * na komputer po UART-cie do podglądu.
 *
 * @warning Globalny wskaźnik `cameraHandler` pozwala na obsługę tylko jednej instancji kamery.
 * @note Pola `type` oraz `sampleCamera2` są zapisywane, ale nieużywane w bieżącej implementacji.
 */
class NXP_Camera {
public:
    /**
     * @enum Type
     * @brief Konfiguracja liczby obsługiwanych kamer (jedna lub dwie).
     *
     * W prostych słowach:
     * Określa, czy autko ma korzystać z pierwszej kamery, drugiej, czy obu naraz
     * (obecnie kod obsługuje wyłącznie pierwszą kamerę).
     */
    enum class Type : uint8_t {
        CAMERA_1,
        CAMERA_2,
        BOTH
    };

    /**
     * @enum CameraState
     * @brief Stany maszyny stanów generującej przebiegi sterujące SI/CLK kamery liniowej.
     *
     * W prostych słowach:
     * To jak przepis krok po kroku na odczytanie zdjęcia: najpierw daj impuls startowy SI
     * i pierwszy impuls zegara, chwilę poczekaj, potem 128 razy przełącz zegar i zmierz jasność
     * kolejnego piksela, a na końcu odczekaj moment przed kolejnym zdjęciem.
     *
     * @note Stany `WAIT_END_2`..`WAIT_END_7` oraz `GET_DATA_FROM_ADC` nie są obecnie używane.
     */
    enum class CameraState : uint8_t {
        STOPPED = 0,          ///< Praca zatrzymana (stan bezczynności).
        START,                ///< Rozpoczęcie nowego cyklu odczytu ramki.
        SET_SI_PIN,           ///< Ustawienie pinu SI w stan wysoki (początek integracji/ramki).
        SET_FIRST_CLOCK_PIN,  ///< Narastające zbocze pierwszego impulsu CLK przy aktywnym SI.
        RESET_SI_PIN,         ///< Wyzerowanie pinu SI.
        RESET_FIRST_CLOCK_PIN,///< Opadające zbocze pierwszego impulsu CLK i reset indeksu piksela.
        WAIT_1,               ///< Pierwszy cykl oczekiwania na stabilizację sygnału.
        WAIT_2,               ///< Drugi cykl oczekiwania przed odczytem piksela 0.

        SET_CLOCK_PIN,        ///< Inkrementacja indeksu piksela i ustawienie CLK = 1 (lub koniec ramki przy 128).
        RESET_CLOCK_PIN,      ///< Wyzwolenie pomiaru HSADC i wyzerowanie CLK = 0.

        WAIT_END_1,           ///< Krótka przerwa po zakończeniu 128 pikseli przed kolejną ramką.
        WAIT_END_2,           ///< Zarezerwowane (nieużywane).
        WAIT_END_3,           ///< Zarezerwowane (nieużywane).
        WAIT_END_4,           ///< Zarezerwowane (nieużywane).
        WAIT_END_5,           ///< Zarezerwowane (nieużywane).
        WAIT_END_6,           ///< Zarezerwowane (nieużywane).
        WAIT_END_7,           ///< Zarezerwowane (nieużywane).
        GET_DATA_FROM_ADC,    ///< Zarezerwowane (nieużywane — odczyt odbywa się w przerwaniu ADC).
    };

private:
    uint16_t buffer1Data [128] = {0};           ///< Bufor jasności 128 pikseli (każdy uśredniony z 8 próbek ADC).
    int16_t currentPixelIndex = 0;              ///< Indeks aktualnie odczytywanego piksela (-1 przed startem, 0..127 podczas skanu).
    uint8_t camera1DataBuffer [260];            ///< Ramka debugowa UART: 4 bajty synchronizacji (`0xFF`) + 256 bajtów obrazu.
    CameraState cameraState = CameraState::STOPPED; ///< Bieżący stan maszyny stanów odczytu.
    Type type;                                  ///< Wybrany tryb kamer (nieużywany w aktualnej wersji).
    NXP_ADC& adc;                               ///< Referencja do przetwornika HSADC mierzącego napięcie wyjściowe kamery.
    NXP_GPIO& clockPin;                         ///< Pin wyjściowy zegara CLK kamery.
    NXP_GPIO& SIPin;                            ///< Pin wyjściowy sygnału startu SI (Start Integration).
    NXP_ADC::Sample& sampleCamera1;             ///< Próbka ADC podłączona do wyjścia kamery 1.
    NXP_ADC::Sample& sampleCamera2;             ///< Próbka ADC kamery 2 (obecnie nieużywana).
    NXP_Uart& debug;                            ///< Port UART używany do wysyłania ramek podglądowych.

public:
    /**
     * @brief Konstruktor rejestrujący peryferia kamery oraz ustawiający globalny `cameraHandler`.
     * @param type Tryb pracy kamer.
     * @param adc Referencja do sterownika HSADC.
     * @param clockPin Pin zegara CLK.
     * @param SIPin Pin startu integracji SI.
     * @param sampleCamera1 Próbka ADC pierwszej kamery.
     * @param sampleCamera2 Próbka ADC drugiej kamery (obecnie nieużywana).
     * @param debug Port UART do przesyłania obrazu debugowego.
     *
     * W prostych słowach:
     * Składa wszystkie elementy potrzebne do działania kamery w jeden obiekt i zapamiętuje go
     * dla przerwań timera oraz przetwornika ADC.
     */
    NXP_Camera(Type type, NXP_ADC& adc, NXP_GPIO& clockPin, NXP_GPIO& SIPin,  NXP_ADC::Sample& sampleCamera1, NXP_ADC::Sample& sampleCamera2, NXP_Uart& debug);

    /**
     * @brief Wysyła bieżący obraz z kamery po UART po ustawieniu flagi `trigger`.
     * @param trigger Referencja do flagi wyzwalającej wysyłkę (zerowana po wysłaniu).
     *
     * W prostych słowach:
     * Jeśli flaga jest włączona, pakuje 128 pikseli z nagłówkiem `0xFF 0xFF 0xFF 0xFF`
     * i wysyła na komputer, żeby można było obejrzeć wykres toru na żywo.
     */
    void proc(bool& trigger);

    /**
     * @brief Inicjalizuje piny CLK/SI oraz konfiguruje HSADC na 8 powtórzeń tej samej próbki.
     *
     * W prostych słowach:
     * Przygotowuje nóżki sterujące kamerą i ustawia przetwornik tak, żeby każdy piksel
     * był mierzony 8 razy naraz (co daje czystszy, mniej zaszumiony wynik).
     */
    void init();

    /**
     * @brief Statyczny adapter callbacku końca pomiaru HSADC.
     * @note Nieużywany parametr `uint8_t` wynika z sygnatury callbacku `NXP_ADC`.
     */
    static void adcInterruptEndOfMeasurementStatic(uint8_t);

    /**
     * @brief Statyczny adapter callbacku timera PIT.
     * @note Nieużywany parametr `uint32_t*` wynika z sygnatury callbacku `NXP_PIT`.
     */
    static void pitInterruptStatic(uint32_t*);

    /**
     * @brief Uśrednia 8 odczytów z HSADC i zapisuje wynik dla `currentPixelIndex`.
     *
     * W prostych słowach:
     * Wylicza średnią arytmetyczną z 8 pomiarów i zapisuje jasność aktualnego piksela.
     */
    void adcInterruptEndOfMeasurement();

    /**
     * @brief Jeden krok automatu stanów SI/CLK wywoływany okresowo z przerwania PIT.
     *
     * W prostych słowach:
     * Przesuwa odczyt kamery do kolejnego kroku — przełącza piny SI i CLK oraz zleca
     * pomiary kolejnych pikseli.
     */
    void pitInterrupt();

    /**
     * @brief Rozpoczyna akwizycję ramki przez przejście do stanu `CameraState::START`.
     *
     * W prostych słowach:
     * Startuje pracę maszyny stanów kamery.
     */
    void start() {
        cameraState = CameraState::START;
    }

    /**
     * @brief Zwraca wskaźnik do wewnętrznego bufora 128 pikseli (`buffer1Data`).
     * @param[out] dataBuffer Referencja do wskaźnika, pod który zostanie wpisany adres bufora.
     *
     * W prostych słowach:
     * Przekazuje adres tablicy z aktualnym obrazem toru bez kopiowania jej zawartości.
     */
    void getData(uint16_t*& dataBuffer);


};

