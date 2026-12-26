/**
 * Copyright (c) Kolo Naukowe Elektronikow, Akademia Gorniczo-Hutnicza im. Stanislawa Staszica w Krakowie 2020
 * Authors: Arkadiusz Balys, Kamil Kasperczyk, Witold Lukasik
 *
 * @file NXP_Kitty.hpp
 * @brief Główna klasa orkiestrująca `Kitty` (singleton) — mapa pinów i instancje wszystkich peryferiów bolidu.
 *
 * W prostych słowach:
 * To jest „schemat montażowy” samochodu zapisany w kodzie C++. W jednym miejscu
 * zadeklarowane są wszystkie fizyczne części auta (kamera, silniki, serwo, enkodery,
 * czujnik odległości, diody, przyciski, wyświetlacz, porty UART, timery) oraz to,
 * do których dokładnie nóżek mikrokontrolera MKV58 są podłączone.
 */

#pragma once

#include "HALina.hpp"
#include "NXP_DMA.h"
#include "NXP_I2C.hpp"
#include "NXP_PIT.hpp"
#include "NXP_adc.hpp"
#include "NXP_camera.hpp"
#include "NXP_display.hpp"
#include "NXP_encoder.hpp"
#include "NXP_frame.hpp"
#include "NXP_gpio.hpp"
#include "NXP_menu.hpp"
#include "NXP_motor.hpp"
#include "NXP_servo.hpp"
#include "NXP_uart.hpp"
#include "NXP_SR04.hpp"
#include "NXP_Params.hpp"

#include <algorithms/camera.hpp>
#include <algorithms/motor.hpp>
#include <algorithms/pid.hpp>
#include <application/uart_frame.hpp>

/**
 * @brief Handler timera `PIT1` (30 Hz) — ustawia historyczne flagi wyzwalające.
 * W prostych słowach: dawniej „stukał” w stałym rytmie 30 razy na sekundę, żeby wywoływać
 * zadania okresowe; obecnie główna pętla reaguje głównie na gotowe klatki z kamery.
 */
void pit_generalHandler(uint32_t*);

void pit_sendCameraData(uint8_t);

/**
 * @brief Funkcja zwrotna używana przez `fctprintf` i logger — wysyła pojedynczy znak na `uartDebug` (`UART0`).
 * W prostych słowach: mostek łączący komunikaty tekstowe z portem szeregowym do komputera.
 */
void logWrite(char c,[[maybe_unused]] void* const context);

extern bool cameraDataReceived; ///< Flaga ustawiana w przerwaniu kamery po zebraniu pełnych 128 pikseli.

/**
 * @class Kitty
 * @brief Singleton reprezentujący cały pojazd autonomiczny `KnightRider::Kitty`.
 *
 * W prostych słowach:
 * W całym programie istnieje dokładnie jeden obiekt `Kitty`. Ma on metodę `init()`
 * (jednorazowa konfiguracja wszystkiego po włączeniu zasilania) oraz `proc()`
 * (pętla główna kręcąca się w kółko podczas menu i jazdy po torze).
 */
class Kitty {
  private:
    size_t lastLogTimepoint; ///< Historyczny znacznik czasu ostatniego logu.
    constexpr static uint32_t LOG_UPDATE_INTERVAL = 12; ///< Historyczny interwał logowania [ms].


    // ===== SYSTICK =====
    static uint_fast64_t milliseconds; ///< Globalny licznik czasu od uruchomienia systemu [ms].

    // ===== LISTWA 8 DIOD LED (PORTA) =====
    // Używana do animacji „Knight Rider” sygnalizującej, że procesor żyje.
    NXP_GPIO LED0 = NXP_GPIO(PORTA, GPIOA, 16U);
    NXP_GPIO LED1 = NXP_GPIO(PORTA, GPIOA, 17U);
    NXP_GPIO LED2 = NXP_GPIO(PORTA, GPIOA, 24U);
    NXP_GPIO LED3 = NXP_GPIO(PORTA, GPIOA, 25U);
    NXP_GPIO LED4 = NXP_GPIO(PORTA, GPIOA, 26U);
    NXP_GPIO LED5 = NXP_GPIO(PORTA, GPIOA, 27U);
    NXP_GPIO LED6 = NXP_GPIO(PORTA, GPIOA, 28U);
    NXP_GPIO LED7 = NXP_GPIO(PORTA, GPIOA, 29U);

    // ===== PRZEŁĄCZNIKI DIP (PORTB) =====
    NXP_GPIO         SWITCH0  = {PORTB, GPIOB, 20U, NXP_GPIO::Mode::INPUT};
    NXP_GPIO         SWITCH1  = {PORTB, GPIOB, 21U, NXP_GPIO::Mode::INPUT};
    NXP_GPIO         SWITCH2  = {PORTB, GPIOB, 22U, NXP_GPIO::Mode::INPUT};
    NXP_GPIO         SWITCH3  = {PORTB, GPIOB, 23U, NXP_GPIO::Mode::INPUT};
    halina::Switches switches = {SWITCH0, SWITCH1, SWITCH2, SWITCH3};

    // ===== PRZYCISKI MENU (PORTC, aktywne stanem niskim) =====
    NXP_GPIO        BUTTON0 = {PORTC, GPIOC, 16U, NXP_GPIO::Mode::INPUT}; ///< PAGE+
    NXP_GPIO        BUTTON1 = {PORTC, GPIOC, 17U, NXP_GPIO::Mode::INPUT}; ///< VAL+
    NXP_GPIO        BUTTON2 = {PORTC, GPIOC, 18U, NXP_GPIO::Mode::INPUT}; ///< VAL-
    NXP_GPIO        BUTTON3 = {PORTC, GPIOC, 19U, NXP_GPIO::Mode::INPUT}; ///< RUN
    halina::Buttons buttons = {BUTTON0, BUTTON1, BUTTON2, BUTTON3};

    // Listwa LED zgrupowana pod interfejsem HALina.
    halina::LedLine ledLine = {LED0, LED1, LED2, LED3, LED4, LED5, LED6, LED7};

    // ===== ENKODERY KWADRATUROWE (FTM1 i FTM2) =====
    NXP_PORT encoderRightA = {PORTB, 18, 0x06, NXP_PORT::Pull::PullUp};
    NXP_PORT encoderRightB = {PORTB, 19, 0x06};
    NXP_PORT encoderLeftA  = {PORTA, 12, 0x07, NXP_PORT::Pull::PullUp};
    NXP_PORT encoderLeftB  = {PORTA, 13, 0x07};

    // ===== MOSTEK H I SILNIKI NAPĘDOWE (FTM3, 200 Hz) =====
    NXP_GPIO  motorEnablePin        = NXP_GPIO(PORTE, GPIOE, 4U); ///< Wspólny pin EN odblokowujący oba mostki H.
    NXP_PORT  motorLeftPortMLB      = {PORTE, 5, 0x06};
    NXP_PORT  motorLeftPortMLF      = {PORTE, 6, 0x06};
    NXP_PORT  motorRightPortMLB     = {PORTE, 7, 0x06};
    NXP_PORT  motorRightPortMLF     = {PORTE, 8, 0x06};
    NXP_PWM   motorLeftForwardPwm   = {FTM3, motorLeftPortMLF, 0, 200};
    NXP_PWM   motorLeftBackwardPwm  = {FTM3, motorLeftPortMLB, 1, 200};
    NXP_PWM   motorRightForwardPwm  = {FTM3, motorRightPortMLF, 2, 200};
    NXP_PWM   motorRightBackwardPwm = {FTM3, motorRightPortMLB, 3, 200};
    NXP_Motor motorLeft             = {motorLeftForwardPwm, motorLeftBackwardPwm, motorEnablePin};
    NXP_Motor motorRight            = {motorRightForwardPwm, motorRightBackwardPwm, motorEnablePin};

    // ===== MAPOWANIE PINÓW PORTÓW UART =====
    NXP_PORT uart0RXmux = {PORTA, 14U, 0x03}; ///< UART0: telemetria, logi i komendy strojenia.
    NXP_PORT uart0TXmux = {PORTA, 15U, 0x03};
    NXP_PORT uart1RXmux = {PORTC, 3U, 0x03};  ///< UART1: zarezerwowany (nieużywany).
    NXP_PORT uart1TXmux = {PORTC, 4U, 0x03};
    NXP_PORT uart2RXmux = {PORTE, 17U, 0x03}; ///< UART2: komunikacja pomocnicza.
    NXP_PORT uart2TXmux = {PORTE, 16U, 0x03};
    NXP_PORT uart4TXmux = {PORTE, 25U, 0x08}; ///< UART4: historyczne łącze do płytki KLZ.
    NXP_PORT uart4RXmux = {PORTE, 24U, 0x08};

    // ===== SERWO SKRĘTU (FTM0 CH4, 200 Hz) =====
    NXP_PORT servoPort = {PORTA, 7, 0x03};
    NXP_PWM  servoPwm  = {FTM0, servoPort, 4, 200};

    // ===== KAMERA LINIOWA (piny sterujące + wejścia analogowe) =====
    NXP_GPIO cameraClockPin = {PORTB, GPIOB, 6, halina::GPIO::Mode::OUTPUT}; ///< Sygnał zegarowy CLK kamery.
    NXP_GPIO cameraSIPin    = {PORTB, GPIOB, 5, halina::GPIO::Mode::OUTPUT}; ///< Sygnał startu integracji SI kamery.
    NXP_PORT adc0mux        = {PORTB, 0U, 0x00};                             ///< Wejście analogowe kamery 2 (B_CH2).
    NXP_PORT adc1mux        = {PORTB, 1U, 0x00};                             ///< Wejście analogowe kamery 1 (B_CH3, aktywna).

    // ===== SZYBKI PRZETWORNIK ANALOGOWO-CYFROWY (HSADC0) =====
    NXP_ADC         adc           = {HSADC0, nullptr, NXP_Camera::adcInterruptEndOfMeasurementStatic};
    NXP_ADC::Sample camera2Sample = {adc0mux, NXP_ADC::ChannelSingleEnded::B_CH2};
    NXP_ADC::Sample camera1Sample = {adc1mux, NXP_ADC::ChannelSingleEnded::B_CH3};

    // ===== DMA =====
    NXP_DMA uart0DMA = {kDmaRequestMux0UART0Tx}; ///< Kanał DMA przypisany do wysyłania z UART0.

    // ===== TIMERY OKRESOWE PIT =====
    NXP_PIT pitCamera         = {NXP_PIT::CHANNEL::_0, 50000, NXP_Camera::pitInterruptStatic, nullptr}; ///< PIT0: 50 kHz dla maszyny stanów kamery.
    NXP_PIT pitSendCameraData = {NXP_PIT::CHANNEL::_1, 30, pit_generalHandler, nullptr};                ///< PIT1: 30 Hz (historyczne flagi).
    NXP_PIT encodersPit       = {NXP_PIT::CHANNEL::_2, 50, nullptr, nullptr};                           ///< PIT2: 50 Hz do obliczania RPM enkoderów.

    // // COMMAND TERMINAL
    // CommandManager<3, '\n', false> commandManager{__enable_irq, __disable_irq,
    //                                                 {
    //                                                         Command("m", "", motorsCallback),
    //                                                         Command("s", "", servoCallback),
    //                                                         Command("st", "", stopCallback)
    //                                                 }};

    // ===== I2C1 (400 kHz, obecnie nieinicjalizowany w `init()`) =====
    NXP_PORT sdaPort = {PORTE, 0, 6, NXP_PORT::Pull::PullUp, NXP_PORT::OpenDrain::Enable};
    NXP_PORT sclPort = {PORTE, 1, 6, NXP_PORT::Pull::PullUp, NXP_PORT::OpenDrain::Enable};
    NXP_I2C  i2c     = {I2C1, sdaPort, sclPort, 400000};

    // FRAME
    // NXP_Frame frame = {uartCommunication};

  public:
    // ===== PARAMETRY STROJENIA =====
    NXP_Params params = {};

    // Enkodery kwadraturowe (40 impulsów na obrót koła).
    NXP_Encoder encoderLeft  = {FTM1, encoderLeftA, encoderLeftB, NXP_Encoder::Mode::SingleCounter, 40};
    NXP_Encoder encoderRight = {FTM2, encoderRightA, encoderRightB, NXP_Encoder::Mode::SingleCounter, 40};

    // ===== KAMERA LINIOWA =====
    NXP_Camera::Type cameraType    = NXP_Camera::Type::CAMERA_1;
    NXP_Camera       camera        = {cameraType, adc, cameraClockPin, cameraSIPin, camera1Sample, camera2Sample, uartDebug};
    // Wskaźnik bez kopiowania danych — wskazuje bezpośrednio na bufor w `NXP_Camera`.
    // This is now a pointer to avoid copying buffer data from one buffer to another
    uint16_t*        cameraDataBuf = nullptr;

    // ===== INTERFEJSY SZEREGOWE UART =====
    NXP_Uart uartCommunication = {UART2, 921600, uart2RXmux, uart2TXmux, NXP_DMA::emptyDMA()};
    NXP_Uart uartDebug         = {UART0, 921600, uart0RXmux, uart0TXmux, uart0DMA};
    NXP_Uart uartKLZ           = {UART4, 115200, uart4RXmux, uart4TXmux, NXP_DMA::emptyDMA()};

    // ===== WYŚWIETLACZ 7-SEGMENTOWY =====
    NXP_Display display;

    // ===== SERWO SKRĘTU =====
    // Offset PWM MaxDegreeDeviation ServoMultiplier
    NXP_Servo servo = {-0.07f, servoPwm, 35, 2.0f};

    // ===== NAPĘD =====
    NXP_Motors motors = {motorLeft, motorRight};

    // ===== ALGORYTMY =====
    // @warning Kolejność deklaracji: `newAlgorithm` jest deklarowane przed `differential`,
    //          mimo że przyjmuje referencję do `differential` (nie wywołuje jej w konstruktorze).
    Algorithm     newAlgorithm = Algorithm(encoderLeft, encoderRight, differential, params);
    Differential  differential = Differential(encoderLeft, encoderRight, params);

    // ===== PARSER HISTORYCZNEJ KOMUNIKACJI Z PŁYTKĄ KLZ =====
    UART_Frame uartFrame = {onKLZDataReceivedCallback};

    // ===== MENU POKŁADOWE =====
    NXP_Menu menu = {buttons, switches, display, motors, differential, newAlgorithm, params, pitCamera};

    // ===== DALMIERZ ULTRADŹWIĘKOWY HC-SR04 (PIT3 @ 100 kHz + przerwanie PORTD) =====
    NXP_GPIO triggerPin = {PORTD, GPIOD, 7U, NXP_GPIO::Mode::OUTPUT};
    NXP_GPIO echoPin = {PORTD, GPIOD, 8U, NXP_GPIO::Mode::INTERRUPT,
                    kPORT_InterruptEitherEdge, NXP_SR04::echoCallback};
      
    NXP_SR04 sr04 = {triggerPin, echoPin, NXP_PIT::CHANNEL::_3}; 


  private:
    Kitty() = default; ///< Prywatny konstruktor — wymusza wzorzec singletona.

    /**
     * @brief Włącza sygnały zegarowe dla portów i timerów FTM0/FTM3 oraz wybiera źródło PLL/FLL.
     * W prostych słowach: „podłącza prąd” do układów odpowiedzialnych za PWM silników i serwa.
     */
    static void FTM_Init();

    /**
     * @brief Przerwaniowy odbiornik jednobajtowych komend strojenia i jazdy na `UART0`.
     * @param receivedByte Odebrany znak ASCII (np. `'r'` = start, `'s'` = stop, `'+'`/`'-'` = RPM).
     * W prostych słowach: pilot zdalnego sterowania i strojenia na żywo przez kabel/Bluetooth.
     */
    static void uartCallback(uint8_t receivedByte);

    /**
     * @brief Przekazuje każdy bajt odebrany z `UART4` do maszyny stanów `UART_Frame`.
     */
    static void uartKLZCallback(uint8_t receivedByte);

    /**
     * @brief Callback wywoływany po zdekodowaniu pełnej ramki z dawnej płytki KLZ.
     * @param data Bufor zdekodowanych danych (oczekiwane 2 bajty big-endian).
     * @param length Długość danych w bajtach.
     */
    static void onKLZDataReceivedCallback(uint8_t* data, size_t length);

  public:
    /**
     * @brief Animuje 8 diod LED w stylu „Knight Rider” (fala tam i z powrotem).
     * W prostych słowach: wizualny znak życia — dopóki diody biegają, pętla główna działa poprawnie.
     */
    void magicDiodComposition();

    /**
     * @brief Zwraca jedyną globalną instancję obiektu `Kitty`.
     * W prostych słowach: punkt dostępu do całego samochodu z dowolnego miejsca w kodzie.
     */
    static Kitty& kitty() {
        static Kitty staticKitty;
        return staticKitty;
    }

    /**
     * @brief Inicjalizuje zegary, piny, przerwania, UART-y, kamerę, silniki, serwo, enkodery, menu i HC-SR04.
     * W prostych słowach: „poranna rozgrzewka” samochodu zaraz po włączeniu zasilania.
     */
    void init();

    /**
     * @brief Jedna iteracja głównej pętli programu: LED-y, obsługa menu, analiza klatki kamery,
     *        wysyłka telemetrii 191 B oraz aktualizacja serwa i silników.
     * W prostych słowach: „bicie serca” samochodu, które wykonuje się bez przerwy.
     */
    void proc();

    /** @brief Zwiększa licznik czasu systemowego o 1 ms (wywoływane w `SysTick_Handler`). */
    static void millisIncrease() { milliseconds++; }

    /** @brief Zwraca liczbę milisekund, które upłynęły od uruchomienia mikrokontrolera. */
    static uint32_t millis() { return milliseconds; }

    /** @brief Adapter wysyłający znak do `uartCommunication` (dla zakomentowanego `CommandManager`). */
    static void printCommandManager(char data) { Kitty::kitty().uartCommunication.write(data); }
};