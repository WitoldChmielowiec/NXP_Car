# NXP_Car — Firmware autonomicznego bolidu `KnightRider::Kitty` (NXP Cup)

> Oprogramowanie wbudowane (bare-metal C++20 / C11) dla autonomicznego samochodu wyścigowego na platformie **NXP Kinetis MKV58F1M0VLQ24** (ARM Cortex-M7 @ 240 MHz), przygotowanego na zawody **NXP Cup** przez członków **Koła Naukowego Elektroników AGH w Krakowie**.

Projekt łączy historyczną bazę sprzętową i warstwę abstrakcji **HALina** z lat 2020–2021 z gruntownie rozwijanymi w latach 2025–2026 algorytmami widzenia z kamery liniowej, detekcji przejść i wzorców (korelacja Pearsona), różnicowego sterowania napędem (dyferencjał + PID na enkoderach), dwuetapowego zatrzymania przed przeszkodą z użyciem czujnika ultradźwiękowego **HC-SR04**, menu pokładowego oraz telemetrii binarnej w czasie rzeczywistym.

---

## Spis treści

1. [O projekcie](#o-projekcie)
2. [Jak zacząć? (przewodnik po repozytorium)](#jak-zacząć-przewodnik-po-repozytorium)
3. [Najważniejsze możliwości](#najważniejsze-możliwości)
4. [Architektura systemu](#architektura-systemu)
5. [Struktura katalogów i tabela najważniejszych plików](#struktura-katalogów-i-tabela-najważniejszych-plików)
6. [Platforma sprzętowa, zegary, pamięć i mapa pinów](#platforma-sprzętowa-zegary-pamięć-i-mapa-pinów)
7. [Timery, przerwania i przepływ sterowania](#timery-przerwania-i-przepływ-sterowania)
8. [Głęboki opis podsystemów i algorytmów](#głęboki-opis-podsystemów-i-algorytmów)
   - [Kamera liniowa (`NXP_Camera` + `HSADC0`)](#kamera-liniowa-nxp_camera--hsadc0)
   - [Algorytm śledzenia linii (`Algorithm::calculatePosition`)](#algorytm-śledzenia-linii-algorithmcalculateposition)
   - [Detekcja przejść i wzorców (`findCrossings` / `findPatterns`)](#detekcja-przejść-i-wzorców-findcrossings--findpatterns)
   - [Dyferencjał, regulatory PID i dwuetapowe hamowanie (`Differential`)](#dyferencjał-regulatory-pid-i-dwuetapowe-hamowanie-differential)
   - [Czujnik odległości HC-SR04 (`NXP_SR04`)](#czujnik-odległości-hc-sr04-nxp_sr04)
   - [Napęd, serwo i enkodery kwadraturowe](#napęd-serwo-i-enkodery-kwadraturowe)
   - [Warstwa abstrakcji `HALina` i system logowania](#warstwa-abstrakcji-halina-i-system-logowania)
9. [Centralna konfiguracja parametrów (`NXP_Params`)](#centralna-konfiguracja-parametrów-nxp_params)
10. [Menu pokładowe na wyświetlaczu 7-segmentowym (`NXP_Menu`)](#menu-pokładowe-na-wyświetlaczu-7-segmentowym-nxp_menu)
11. [Telemetria binarna i zdalne sterowanie przez UART](#telemetria-binarna-i-zdalne-sterowanie-przez-uart)
    - [Ramka telemetryczna 191 bajtów (`UART0`)](#ramka-telemetryczna-191-bajtów-uart0)
    - [Komendy jednobajtowe (`Kitty::uartCallback`)](#komendy-jednobajtowe-kittyuartcallback)
    - [Protokół ramkowy `UART_Frame` (`UART4` / historyczny KLZ)](#protokół-ramkowy-uart_frame-uart4--historyczny-klz)
12. [Budowanie, wgrywanie i formatowanie kodu](#budowanie-wgrywanie-i-formatowanie-kodu)
13. [Testy jednostkowe (`targets/x86`)](#testy-jednostkowe-targetsx86)
14. [Znane niuanse, usterki i dług techniczny](#znane-niuanse-usterki-i-dług-techniczny)
15. [Kierunki dalszego rozwoju](#kierunki-dalszego-rozwoju)

---

## O projekcie

**NXP_Car** to kompletny firmware sterujący autonomicznym modelem samochodu w skali zawodów **NXP Cup**. Zadaniem pojazdu jest jak najszybsze pokonanie zamkniętego toru wyznaczonego czarnymi liniami bocznymi na jasnym podłożu, rozpoznawanie specjalnych wzorców na torze (np. strefa stopu/mety/przeszkody), płynna redukcja prędkości w zakrętach z realizacją elektronicznego mechanizmu różnicowego oraz bezpieczne zatrzymanie w zadanej odległości przed przeszkodą.

Projekt działa w trybie **bare-metal** (bez RTOS — definicje `FSL_RTOS_BM` i `SDK_OS_BAREMETAL`). Wszystkie krytyczne czasowo operacje (taktowanie kamery, próbkowanie HSADC, zliczanie impulsów enkoderów, generowanie sygnału Trigger i pomiar czasu Echo dla HC-SR04, tyknięcia zegara systemowego oraz obsługa RX/TX na UART) są napędzane sprzętowymi przerwaniami `PIT`, `SysTick`, `HSADC0`, `PORTD` i `UART`, podczas gdy pętla główna `main()` → `Kitty::proc()` przetwarza gotowe klatki z kamery, wyznacza sterowanie serwa i silników, obsługuje menu oraz wysyła telemetrię.

Historia repozytorium obejmuje 137 commitów:
- **2020–2021**: powstanie platformy `HALina`, sterowników `NXP_hal` dla MKV58F24, modułu logowania, podstawowego regulatora PID oraz dwupłytkowej architektury (MKV + KLZ).
- **2025–2026**: wprowadzenie nowego algorytmu detekcji linii i wzorców (korelacja Pearsona + zliczanie przejść), refaktoryzacja konfiguracji do `NXP_Params`, dodanie obsługi HC-SR04, dwuetapowego zatrzymywania, rozszerzonego menu i 191-bajtowej telemetrii po `UART0` (921 600 bps) dla zewnętrznego narzędzia wizualizacji (wspominanego w historii commitów jako `wykres.py`, nieobecnego w tym repozytorium), a następnie usunięcie przestarzałego targetu `KLZ`.

---

## Jak zacząć? (przewodnik po repozytorium)

Większość plików w repozytorium to kod producenta (NXP/ARM), do którego na początku nie trzeba zaglądać. Wszystkie własne pliki źródłowe i konfiguracyjne zawierają polskie komentarze oznaczone jako **`W prostych słowach:`**, które w przystępny sposób streszczają ich rolę.

Poniższa kolejność pozwala szybko złapać cały obraz projektu — od ogółu do szczegółów:

### Krok 1 — Zobacz, gdzie program się zaczyna i jak jest złożony
1. [targets/MKV/source/main.cpp](targets/MKV/source/main.cpp) — ma zaledwie kilka linii kodu. Pokazuje cały cykl życia programu: ustawienie zegara, jednorazowy start (`kitty.init()`) i nieskończoną pętlę (`kitty.proc()`).
2. [targets/MKV/NXP_hal/NXP_Params.hpp](targets/MKV/NXP_hal/NXP_Params.hpp) — „panel ustawień” bolidu. Świetny na start, bo od razu zobaczysz, jakie parametry decydują o jeździe (prędkość, skręt, hamowanie, PID, kamera).
3. [targets/MKV/NXP_hal/NXP_Kitty.hpp](targets/MKV/NXP_hal/NXP_Kitty.hpp) i [NXP_Kitty.cpp](targets/MKV/NXP_hal/NXP_Kitty.cpp) — główny „dyrygent” samochodu. Najpierw przejrzyj `init()` (co się uruchamia) i `proc()` (co dzieje się po otrzymaniu klatki z kamery); długą listę komend UART w `uartCallback()` możesz na razie tylko przekartkować.

### Krok 2 — Zrozum „mózg” jazdy (algorytmy)
4. [targets/MKV/algorithms/pid.hpp](targets/MKV/algorithms/pid.hpp) i [pid.cpp](targets/MKV/algorithms/pid.cpp) — mały, samodzielny moduł uczący podstaw regulacji prędkości/odległości.
5. [targets/MKV/algorithms/camera.hpp](targets/MKV/algorithms/camera.hpp) i [camera.cpp](targets/MKV/algorithms/camera.cpp) — jak z paska 128 liczb jasności wylicza się środek toru i wykrywa wzorzec stopu.
6. [targets/MKV/algorithms/motor.hpp](targets/MKV/algorithms/motor.hpp) i [motor.cpp](targets/MKV/algorithms/motor.cpp) — jak bolid zwalnia w zakrętach, kręci kołami z różną prędkością i zatrzymuje się przed przeszkodą.

### Krok 3 — Sprawdź sterowanie fizycznym sprzętem
Gdy wiesz już *co* robi auto, możesz zajrzeć *jak* rozmawia z elektroniką — wybierz tylko te elementy, które Cię interesują:
- **Ruch**: [NXP_motor.cpp](targets/MKV/NXP_hal/NXP_motor.cpp), [NXP_servo.cpp](targets/MKV/NXP_hal/NXP_servo.cpp), [NXP_encoder.hpp](targets/MKV/NXP_hal/NXP_encoder.hpp)
- **Czujniki**: [NXP_camera.cpp](targets/MKV/NXP_hal/NXP_camera.cpp), [NXP_SR04.cpp](targets/MKV/NXP_hal/NXP_SR04.cpp)
- **Obsługa na płytce**: [NXP_menu.cpp](targets/MKV/NXP_hal/NXP_menu.cpp), [NXP_display.cpp](targets/MKV/NXP_hal/NXP_display.cpp)

### Krok 4 — Dopiero później: niskopoziomowe peryferia i build
- Sterowniki „pod maską”: `NXP_gpio`, `NXP_pwm`, `NXP_PIT`, `NXP_adc`, `NXP_uart`, `NXP_DMA`.
- Pliki budowania: [CMakeLists.txt](CMakeLists.txt) → [targets/MKV/target.cmake](targets/MKV/target.cmake) → pozostałe `*.cmake` w katalogach modułów.
- Interfejsy bazowe: katalog `halina/` (przydaje się, gdy chcesz zrozumieć, dlaczego klasy dziedziczą po `halina::Motor`, `halina::GPIO` itd.).

> **Co spokojnie pominąć na początku:** `targets/MKV/CMSIS/`, `targets/MKV/drivers/`, `targets/MKV/board/` (kod SDK i pliki wygenerowane przez MCUXpresso), `printf.c/h`, `cpp_config.cpp`, `semihost_hardfault.c`, oraz nieużywane pozostałości (`NXP_I2C`, `NXP_frame.hpp`, `halina/command_terminal/`, `targets/MKV/application/`, `targets/x86/`).

> **Wskazówka praktyczna:** Jeśli chcesz wprowadzić pierwszą małą zmianę, najbezpieczniej zacząć od przestawienia pojedynczej wartości domyślnej w [NXP_Params.hpp](targets/MKV/NXP_hal/NXP_Params.hpp) i ponownego skompilowania projektu (patrz [Budowanie, wgrywanie i formatowanie kodu](#budowanie-wgrywanie-i-formatowanie-kodu)).

---

## Najważniejsze możliwości

- **Obsługa kamery liniowej 128 px** sterowanej automatem stanów w przerwaniu `PIT0` (`50 kHz`) z **8-krotnym uśrednianiem próbkowania** każdego piksela w module `HSADC0` (Converter B).
- **Adaptacyjne śledzenie obu krawędzi toru** z dynamicznym progiem jasności (średnia bieżącej klatki), filtrem EMA na jasności i pozycji końcowej oraz regulowanym offsetem.
- **Detekcja przejść (crossings) i rozpoznawanie wzorców** za pomocą filtra wygładzającego `[1, 5, 1]/7` oraz znormalizowanej **korelacji Pearsona** z 128-elementowym wzorcem referencyjnym.
- **Elektroniczny dyferencjał i hamowanie w zakrętach** z niezależnymi regulatorami `PID` dla obu kół, sprzężonymi z enkoderami kwadraturowymi na `FTM1` i `FTM2`.
- **Dwuetapowe zatrzymanie przed przeszkodą**: płynna rampa zwalniania do `450 RPM` po wykryciu wzorca, a następnie precyzyjne dojeżdżanie/utrzymywanie dystansu na podstawie `HC-SR04` (`distancePID`, cel `150 mm` lub `90 mm`, strefa martwa `±10 mm`, potwierdzenie stabilizacji przez `3 s`).
- **Zabezpieczenia bezpieczeństwa**: awaryjne odcięcie mocy przy przekroczeniu `5000 RPM` na dowolnym kole oraz zabezpieczenie czasowe maksymalnej mocy podczas dojazdu do przeszkody (`|output| >= 0.5` przez `> 1000 ms`).
- **Menu pokładowe (21 stron w enumie, 20 dostępnych w pętli)** na 4-cyfrowym wyświetlaczu 7-segmentowym i 4 przyciskach — strojenie niemal każdego parametru bez przekompilowywania firmware'u.
- **Telemetria binarna 191 B @ 921 600 bps** (wysyłana co drugą klatkę kamery) wraz z **jednobajtowym protokołem strojenia na żywo** i ręcznego sterowania przez UART.

---

## Architektura systemu

Projekt jest podzielony na wyraźne warstwy oddzielające kod SDK producenta, przenośne interfejsy sprzętowe, sterowniki specyficzne dla MKV58, algorytmy sterowania oraz orkiestrację aplikacji.

```mermaid
flowchart TD
    subgraph APP["Warstwa aplikacji i orkiestracji"]
        MAIN["main.cpp"]
        KITTY["Kitty (NXP_Kitty)"]
        MENU["NXP_Menu"]
        PARAMS["NXP_Params"]
        UFRAME["UART_Frame (parser KLZ)"]
    end

    subgraph ALGO["Warstwa algorytmów"]
        CAM_ALG["Algorithm (camera.cpp)"]
        DIFF["Differential (motor.cpp)"]
        PID["PID (pid.cpp)"]
    end

    subgraph HAL_MKV["Sterowniki sprzętowe (NXP_hal)"]
        CAM["NXP_Camera"]
        ADC["NXP_ADC (HSADC0)"]
        SR04["NXP_SR04"]
        ENC["NXP_Encoder (FTM1/2)"]
        MOT["NXP_Motor / NXP_Motors"]
        SRV["NXP_Servo (FTM0)"]
        PWM["NXP_PWM"]
        DISP["NXP_Display"]
        UART["NXP_Uart + NXP_DMA"]
        PIT["NXP_PIT (CH0..CH3)"]
        GPIO["NXP_GPIO / NXP_PORT"]
        I2C["NXP_I2C"]
    end

    subgraph HALINA["Warstwa abstrakcji (halina/)"]
        IFACES["Interfejsy GPIO, UART, PWM, ADC, Motor, Servo, Display, Buttons, Switches, LedLine"]
        GSL["Microsoft GSL (ExternalProject)"]
    end

    subgraph INFRA["Debug i SDK producenta"]
        LOG["debug_module (logger, printf, ring_buffer)"]
        BOARD["board/ (clocks, pin_mux, startup)"]
        SDK["drivers/ (fsl_*) + CMSIS/"]
    end

    MAIN --> KITTY
    KITTY --> MENU
    KITTY --> PARAMS
    KITTY --> CAM_ALG
    KITTY --> DIFF
    KITTY --> UFRAME
    KITTY --> CAM
    KITTY --> SR04
    KITTY --> ENC
    KITTY --> MOT
    KITTY --> SRV
    KITTY --> DISP
    KITTY --> UART
    KITTY --> PIT
    KITTY --> I2C

    DIFF --> PID
    DIFF --> ENC
    DIFF --> PARAMS
    CAM_ALG --> DIFF
    CAM_ALG --> PARAMS
    CAM_ALG --> ENC

    CAM --> ADC
    CAM --> GPIO
    MOT --> PWM
    MOT --> GPIO
    SRV --> PWM
    SR04 --> PIT
    SR04 --> GPIO
    UART --> LOG

    HAL_MKV --> IFACES
    IFACES --> GSL
    HAL_MKV --> SDK
    KITTY --> BOARD
    KITTY --> LOG
```

### Przebieg pojedynczego cyklu sterowania

```mermaid
sequenceDiagram
    participant PIT0 as PIT0 (50 kHz)
    participant CAM as NXP_Camera
    participant HSADC as HSADC0 (Conv B)
    participant MAIN as Kitty::proc()
    participant ALG as Algorithm
    participant DIFF as Differential
    participant ACT as Servo / Motors
    participant UART as UART0 (921600)

    PIT0->>CAM: pitInterrupt() (automat stanów)
    CAM->>CAM: Impuls SI + 128 impulsów CLK
    CAM->>HSADC: startConversion() dla każdego piksela
    HSADC-->>CAM: EOS ISR: średnia z 8 próbek → buffer1Data[idx]
    CAM-->>MAIN: cameraDataReceived = true

    MAIN->>CAM: getData(cameraDataBuf) (bez kopiowania)
    MAIN->>ALG: calculatePosition(cameraDataBuf, millis())
    ALG->>ALG: Jasność, granice linii, EMA pozycji
    ALG->>ALG: findCrossings() + findPatterns() (korelacja Pearsona)
    ALG-->>DIFF: setPatternDetected(true) (jeśli wykryto)

    opt Co druga klatka
        MAIN->>UART: Wysyłka ramki binarnej 191 B
    end

    alt menuActive == false
        MAIN->>ACT: servo.set(-(position / servoDivider)) (lub 0 w trybie dystansu)
        MAIN->>DIFF: proc(position, millis(), sr04DistMm)
        DIFF->>DIFF: Dyferencjał / PID kół lub distancePID (2-etapowy stop)
        MAIN->>ACT: motors.setValue(left, right)
    end
```

### Podział linkowanych bibliotek CMake

W [targets/MKV/target.cmake](targets/MKV/target.cmake) firmware `MKV` jest składany ze statycznych bibliotek:
- `halina` — nagłówkowe interfejsy abstrakcji sprzętowej + `msftgsl`
- `board` — konfiguracja zegarów, pinów i kod startowy Cortex-M7
- `CMSIS` — definicje rdzenia ARM i rejestrów `MKV58F24`
- `debug_module` — logger kanałowy, `printf` bez alokacji dynamicznej, bufor kołowy
- `drivers` — sterowniki peryferiów z NXP MCUXpresso SDK (`fsl_*`)
- `algorithms` — `camera.cpp`, `motor.cpp`, `pid.cpp`
- `NXP_hal` — implementacje peryferiów MKV58, `NXP_Kitty`, `NXP_menu`
- `application` — `uart_frame.cpp`

---

## Struktura katalogów i tabela najważniejszych plików

```text
NXP_Car/
├── CMakeLists.txt              # Główny skrypt budowania CMake (wybór TARGET)
├── functions.cmake             # Funkcje pomocnicze: .hex/.elf/.size/.lss, ST-Link, J-Link
├── code_formatting.cmake       # Wsparcie dla clang-format
├── CodeCoverage.cmake          # Szablon pokrycia kodu (niepodpięty w głównym buildzie)
├── .clang-format(.config)      # Reguły formatowania kodu C/C++
├── jlink/
│   └── flash.jlink.template    # Szablon skryptu flashowania dla SEGGER J-Link
├── halina/                     # Przenośna warstwa abstrakcji sprzętowej (HALina)
│   ├── HALina*.hpp             # Interfejsy bazowe (GPIO, UART, PWM, ADC, Motor, Servo, ...)
│   ├── state_machine.hpp       # Ogólny szablon maszyny stanów
│   ├── command_terminal/       # Parser komend tekstowych (obecnie wyłączony w CMake)
│   └── external/gsl/           # Pobieranie microsoft/GSL przez ExternalProject
└── targets/
    ├── MKV/                    # Główny target firmware'u (MKV58F1M0VLQ24)
    │   ├── target.cmake        # Definicja celu MKV, flag kompilatora i linkera
    │   ├── toolchain.cmake     # Konfiguracja toolchaina arm-none-eabi
    │   ├── openocd.cfg         # Konfiguracja OpenOCD (ST-Link + target/kx.cfg)
    │   ├── MKV58F1M0xxx24.ld   # Skrypt linkera (układ Flash/SRAM)
    │   ├── MKV58F1M0xxx24_Project.mex  # Projekt MCUXpresso Config Tools
    │   ├── source/             # main.cpp, konfiguracje HALina/logger, hardfault
    │   ├── NXP_hal/            # Sterowniki MKV58, NXP_Kitty, NXP_Params, NXP_Menu
    │   ├── algorithms/         # Algorytm kamery, dyferencjał, PID
    │   ├── application/        # Deserializer ramek UART_Frame (komunikacja z KLZ)
    │   ├── debug_module/       # Logger, embedded printf, ring_buffer
    │   ├── board/              # clock_config, pin_mux, peripherals, startup
    │   ├── drivers/            # NXP SDK fsl_*
    │   └── CMSIS/              # Nagłówki ARM CMSIS i MKV58F24
    └── x86/                    # Target testów jednostkowych GoogleTest (nieaktualny)
```

### Tabela najważniejszych plików i ich rola

| Plik | Moduł | Rola i kluczowa zawartość |
| :--- | :--- | :--- |
| [CMakeLists.txt](CMakeLists.txt) | Build | Punkt wejścia CMake (min. 3.24), wybór platformy (`TARGET=MKV`), globalne flagi `-Ofast -g0 -DNDEBUG -flto`, dołączenie `halina/`. |
| [functions.cmake](functions.cmake) | Build | Makra `target_generate_hex`, `target_generate_elf`, `target_memory_report`, `target_asm_listing`, `target_stlink_flash`, `target_jlink_flash`. |
| [code_formatting.cmake](code_formatting.cmake) | Build | Kopiuje `.clang-format.config` do `.clang-format` (jeśli nie istnieje) i sprawdza obecność `clang-format`. |
| [targets/MKV/target.cmake](targets/MKV/target.cmake) | Build (MKV) | Definiuje `MKV`, makra `CPU_MKV58F1M0VLQ24` / `FSL_RTOS_BM` / `SDK_OS_BAREMETAL`, flagi `gnu11`/`gnu++2a` (`-fno-exceptions -fno-rtti`), linkowanie oraz post-build generujący `.hex` i `.elf`. |
| [targets/MKV/toolchain.cmake](targets/MKV/toolchain.cmake) | Build (MKV) | Konfiguruje cross-kompilację `arm-none-eabi-gcc`/`g++` dla `Generic`/`arm`. |
| [targets/MKV/MKV58F1M0xxx24.ld](targets/MKV/MKV58F1M0xxx24.ld) | Linker | Mapa pamięci Flash (`1 MB`) i RAM (`SRAM_DTC 128 KB`, `SRAM_OC 64 KB`, `SRAM_ITC 64 KB`, `FLEX_RAM 4 KB`) oraz punkt wejścia `ResetISR`. |
| [targets/MKV/openocd.cfg](targets/MKV/openocd.cfg) | Debug/Flash | Konfiguracja OpenOCD pod programator ST-Link (`CPUTAPID 0x5ba02477`, `target/kx.cfg`). |
| [jlink/flash.jlink.template](jlink/flash.jlink.template) | Debug/Flash | Szablon komend dla SEGGER J-Link (`loadbin`, `r`, `g`, `exit`). |
| [targets/MKV/source/main.cpp](targets/MKV/source/main.cpp) | Entry point | Wywołuje `BOARD_BootClockRUN()`, inicjalizuje singleton `Kitty::kitty().init()`, a następnie w nieskończonej pętli uruchamia `kitty.proc()`. |
| [targets/MKV/source/halina_config.hpp](targets/MKV/source/halina_config.hpp) | Konfiguracja | Stałe sprzętowe dla wyświetlacza 7-seg (`PORTC`, `REFRESH_RATE_HZ=10`, `SYSTICK_RATE_HZ=1000`), domyślne definicje UART0 i zegarów silników. |
| [targets/MKV/source/logger_config.h](targets/MKV/source/logger_config.h) | Konfiguracja | Włączenie logowania (`LOG_ENABLE 1`), przypisanie numerów kanałów (`CAMERA`, `KITTY`, `MENU`, `PIXY`, `MOTOR`, `SENSOR`, `TRACK`) i ich poziomów. |
| [targets/MKV/NXP_hal/NXP_Kitty.hpp](targets/MKV/NXP_hal/NXP_Kitty.hpp) | Orkiestracja | Singleton `Kitty` łączący wszystkie obiekty sprzętowe, piny, timery PIT, DMA, UART-y, algorytmy, menu i czujnik HC-SR04. |
| [targets/MKV/NXP_hal/NXP_Kitty.cpp](targets/MKV/NXP_hal/NXP_Kitty.cpp) | Orkiestracja | Implementacja `SysTick_Handler`, `pit_generalHandler`, `uartCallback` (strojenie i ręczna jazda), `uartKLZCallback`, `init()`, pętli `proc()` (telemetria 191 B + sterowanie) i animacji LED (`magicDiodComposition`). |
| [targets/MKV/NXP_hal/NXP_Params.hpp](targets/MKV/NXP_hal/NXP_Params.hpp) | Parametry | Centralne repozytorium wszystkich dostrajalnych parametrów jazdy, filtrów, PID, detekcji przejść/wzorców i flag (`isPatternStopEnabled`, `uartEnabled`). |
| [targets/MKV/NXP_hal/NXP_menu.hpp](targets/MKV/NXP_hal/NXP_menu.hpp) / [NXP_menu.cpp](targets/MKV/NXP_hal/NXP_menu.cpp) | UI | Obsługa 4-przyciskowego menu na wyświetlaczu 7-segmentowym (debounce `175 ms`, podgląd etykiety `800 ms`, opóźnienie startu `3 s`). |
| [targets/MKV/algorithms/camera.hpp](targets/MKV/algorithms/camera.hpp) / [camera.cpp](targets/MKV/algorithms/camera.cpp) | Algorytmy | Klasa `Algorithm`: wyznaczanie jasności i krawędzi linii, filtr EMA pozycji, detekcja przejść (`findCrossings`) oraz rozpoznawanie wzorca korelacją Pearsona (`findPatterns`). |
| [targets/MKV/algorithms/motor.hpp](targets/MKV/algorithms/motor.hpp) / [motor.cpp](targets/MKV/algorithms/motor.cpp) | Algorytmy | Klasa `Differential`: spowalnianie na zakrętach (`brakeAll`), różnicowanie kół (`brakeOne`, `rpmOffset`), pętla PID obu kół oraz dwuetapowe zatrzymanie przed przeszkodą (`distancePID`). |
| [targets/MKV/algorithms/pid.hpp](targets/MKV/algorithms/pid.hpp) / [pid.cpp](targets/MKV/algorithms/pid.cpp) | Algorytmy | Regulator `PID` z całkowaniem metodą trapezów, anty-windup (clamp do `±maxValue`) i różniczkowaniem po pomiarze (`derivative-on-measurement`). |
| [targets/MKV/NXP_hal/NXP_camera.hpp](targets/MKV/NXP_hal/NXP_camera.hpp) / [NXP_camera.cpp](targets/MKV/NXP_hal/NXP_camera.cpp) | Sterownik | Maszyna stanów odczytu 128-pikselowej kamery liniowej napędzana przez `PIT0`, wyzwalanie `HSADC0` i uśrednianie 8 próbek na piksel. |
| [targets/MKV/NXP_hal/NXP_adc.hpp](targets/MKV/NXP_hal/NXP_adc.hpp) / [NXP_adc.cpp](targets/MKV/NXP_hal/NXP_adc.cpp) | Sterownik | Warstwa na `fsl_hsadc` dla przetworników `HSADC0`/`HSADC1` (konwertery A i B, kolejka do 8 próbek na konwerter, obsługa przerwań EOS). |
| [targets/MKV/NXP_hal/NXP_SR04.hpp](targets/MKV/NXP_hal/NXP_SR04.hpp) / [NXP_SR04.cpp](targets/MKV/NXP_hal/NXP_SR04.cpp) | Sterownik | Nieblokująca obsługa dalmierza ultradźwiękowego HC-SR04: impuls Trigger `10 µs` na `PIT3` (`100 kHz`), pomiar Echo na przerwaniu `PORTD`, timeout `40 ms` → `0xFFFF`. |
| [targets/MKV/NXP_hal/NXP_encoder.hpp](targets/MKV/NXP_hal/NXP_encoder.hpp) | Sterownik | Sterownik enkoderów w trybie kwadraturowym / zliczania na `FTM1` i `FTM2` (`40` impulsów/obrót, wyliczanie RPM w ISR `PIT2` @ `50 Hz`). |
| [targets/MKV/NXP_hal/NXP_motor.hpp](targets/MKV/NXP_hal/NXP_motor.hpp) / [NXP_motor.cpp](targets/MKV/NXP_hal/NXP_motor.cpp) | Sterownik | Obsługa dwóch mostków H (`NXP_Motor`, `NXP_Motors`) z pinem `enablePin`, kierunkiem przód/tył realizowanym parą kanałów PWM i clampem `[-1.0, 1.0]`. |
| [targets/MKV/NXP_hal/NXP_servo.hpp](targets/MKV/NXP_hal/NXP_servo.hpp) / [NXP_servo.cpp](targets/MKV/NXP_hal/NXP_servo.cpp) | Sterownik | Sterowanie serwem skrętu (`FTM0`, `200 Hz`, offset `-0.07`, maksymalne wychylenie `35°`, mnożnik `2.0`, clamp `[-0.9, 0.9]`). |
| [targets/MKV/NXP_hal/NXP_pwm.hpp](targets/MKV/NXP_hal/NXP_pwm.hpp) / [NXP_pwm.cpp](targets/MKV/NXP_hal/NXP_pwm.cpp) | Sterownik | Konfiguracja sprzętowego PWM na `FTM0`/`FTM3` z automatycznym doborem preskalera (1..128) oraz pomocniczą klasą `PWM_Filter` (nieużywana w pętli). |
| [targets/MKV/NXP_hal/NXP_PIT.hpp](targets/MKV/NXP_hal/NXP_PIT.hpp) / [NXP_PIT.cpp](targets/MKV/NXP_hal/NXP_PIT.cpp) | Sterownik | Obsługa 4 kanałów `PIT0`–`PIT3`, do 4 callbacków na kanał, dynamiczna zmiana częstotliwości (`setFrequency`). |
| [targets/MKV/NXP_hal/NXP_uart.hpp](targets/MKV/NXP_hal/NXP_uart.hpp) / [NXP_uart.cpp](targets/MKV/NXP_hal/NXP_uart.cpp) | Sterownik | Przerwaniowy sterownik UART (`UART0`–`UART5`) z buforami kołowymi RX (`1024 B`) / TX (`2048 B`), FIFO sprzętowym, przekierowaniem bajtów RX (`redirectHandler`) i opcjonalnym TX DMA. |
| [targets/MKV/NXP_hal/NXP_DMA.h](targets/MKV/NXP_hal/NXP_DMA.h) / [NXP_DMA.cpp](targets/MKV/NXP_hal/NXP_DMA.cpp) | Sterownik | Obsługa `DMAMUX0` + `DMA0` (kanały 0..31) dla transferów `UART TX`. |
| [targets/MKV/NXP_hal/NXP_display.hpp](targets/MKV/NXP_hal/NXP_display.hpp) / [NXP_display.cpp](targets/MKV/NXP_hal/NXP_display.cpp) | Sterownik | Multipleksowany sterownik 4-cyfrowego wyświetlacza 7-segmentowego na `PORTC` z tablicą znaków `0–9`, `-`, spacja, `A–Z` oraz dwiema połówkami szerokiej litery `M`. |
| [targets/MKV/NXP_hal/NXP_gpio.hpp](targets/MKV/NXP_hal/NXP_gpio.hpp) / [NXP_gpio.cpp](targets/MKV/NXP_hal/NXP_gpio.cpp) | Sterownik | Klasy `NXP_GPIO` (wyjście, wejście, przerwanie zboczowe per port) i `NXP_PORT` (konfiguracja `PCR`: MUX, pull-up/down, open-drain, slew rate). |
| [targets/MKV/NXP_hal/NXP_I2C.hpp](targets/MKV/NXP_hal/NXP_I2C.hpp) / [NXP_I2C.cpp](targets/MKV/NXP_hal/NXP_I2C.cpp) | Sterownik | Blokujący wrapper na `fsl_i2c` dla `I2C1` (`400 kHz`), obecnie nieużywany w logice jazdy. |
| [targets/MKV/NXP_hal/NXP_frame.hpp](targets/MKV/NXP_hal/NXP_frame.hpp) | Protokół (legacy) | Starsza ramka debugowa (nagłówek `0xFFFFFFFF` + długość + struktura `__packed__`), obecnie zakomentowana w `NXP_Kitty.hpp`. |
| [targets/MKV/application/uart_frame.hpp](targets/MKV/application/uart_frame.hpp) / [uart_frame.cpp](targets/MKV/application/uart_frame.cpp) | Aplikacja | Deserializer binarny dla `UART4` (nagłówek `FF FF FF FF`, dane, bajt końca `FF`), używany do odbioru 16-bitowego dystansu z dawnej płytki KLZ. |
| [targets/MKV/debug_module/logger.h](targets/MKV/debug_module/logger.h) / `logger.cpp` | Debug | System logowania w stylu syslog (poziomy `EMERGENCY`..`DEBUG`, do 255 kanałów i podkanałów filtrowanych w czasie kompilacji). |
| [targets/MKV/debug_module/printf.c](targets/MKV/debug_module/printf.c) / `ring_buffer.c` | Debug | Lekki `fctprintf` (bez `malloc`) oraz bufor kołowy wykorzystywany przez `NXP_Uart`. |
| [targets/MKV/board/clock_config.c](targets/MKV/board/clock_config.c) | Board | Wygenerowana przez MCUXpresso konfiguracja zegarów `BOARD_BootClockRUN` (tryb `HSRUN`, `PEE`, `240 MHz`). |
| [halina/HALina.hpp](halina/HALina.hpp) | HAL | Główny nagłówek zbierający wszystkie interfejsy HALina oraz makro `delay_ms`. |
| [halina/HALina_display.hpp](halina/HALina_display.hpp) | HAL | Abstrakcja 4-cyfrowego wyświetlacza z formatowaniem tekstów, liczb całkowitych i zmiennoprzecinkowych. |
| [halina/command_terminal/](halina/command_terminal/command_manager.h) | HAL (wyłączony) | Szablon terminala komend tekstowych + parser argumentów + `CyclicBuffer_data` (sam `cyclicBuffer.hpp` jest używany przez `NXP_Uart`). |
| [targets/x86/algorithm_test.cpp](targets/x86/algorithm_test.cpp) | Testy | Szkielet testów GoogleTest dla `Algorithm` z danymi w `line_test_data.hpp` (wymaga aktualizacji do obecnego API). |

---

## Platforma sprzętowa, zegary, pamięć i mapa pinów

### Mikrokontroler i zegary (`BOARD_BootClockRUN`)

- **MCU**: `MKV58F1M0VLQ24` (`MKV58F24`), rdzeń **ARM Cortex-M7**, tryb zasilania **HSRUN**.
- **Rezonator zewnętrzny**: `XTAL0 = 12 MHz`, tryb `MCG = PEE` (`PRDIV = 1`, `VDIV = 40`, `PLL_DIV2`).
- **Zegary wyjściowe**:
  - `Core / System clock`: **240 MHz** (`SIM.OUTDIV1 = 1`)
  - `Bus / Fast peripheral clock`: **120 MHz** (`SIM.OUTDIV2 = 2`)
  - `FlexBus clock`: **60 MHz** (`SIM.OUTDIV3 = 4`)
  - `Flash clock`: **24 MHz** (`SIM.OUTDIV4 = 10`)
  - `LPO clock`: **1 kHz**

### Układ pamięci ([targets/MKV/MKV58F1M0xxx24.ld](targets/MKV/MKV58F1M0xxx24.ld))

| Region | Uprawnienia | Adres początkowy | Rozmiar | Alias |
| :--- | :---: | :--- | :--- | :--- |
| `PROGRAM_FLASH` | `rx` | `0x10000000` | `1024 KB` (`0x100000`) | `Flash` |
| `SRAM_DTC` | `rwx` | `0x20000000` | `128 KB` (`0x20000`) | `RAM` |
| `SRAM_OC` | `rwx` | `0x2F000000` | `64 KB` (`0x10000`) | `RAM2` |
| `SRAM_ITC` | `rwx` | `0x00000000` | `64 KB` (`0x10000`) | `RAM3` |
| `FLEX_RAM` | `rwx` | `0x18000000` | `4 KB` (`0x1000`) | `RAM4` |

### Mapa pinów i peryferiów (`NXP_Kitty.hpp` & `halina_config.hpp`)

| Peryferium | Sygnał / Funkcja | Port / Pin | MUX / Uwagi |
| :--- | :--- | :--- | :--- |
| **Kamera liniowa** | `CLK` | `PTB6` (`GPIOB`) | GPIO Output |
| **Kamera liniowa** | `SI` | `PTB5` (`GPIOB`) | GPIO Output |
| **Kamera 1 (aktywna)** | Analog OUT → `HSADC0` | `PTB1` (`ADC1mux`) | MUX `0`, `B_CH3` (single-ended) |
| **Kamera 2 (zdefiniowana)** | Analog OUT → `HSADC0` | `PTB0` (`ADC0mux`) | MUX `0`, `B_CH2` (nieużywana przy `CAMERA_1`) |
| **Serwo skrętu** | PWM (`FTM0` CH4) | `PTA7` | MUX `3`, `200 Hz`, offset `-0.07`, `±35°`, mnożnik `2.0` |
| **Silniki — Enable** | Wspólny `EN` mostka H | `PTE4` (`GPIOE`) | GPIO Output (aktywny wysoki) |
| **Silnik lewy** | `MLF` / `MLB` (`FTM3` CH0/CH1) | `PTE6` / `PTE5` | MUX `6`, `200 Hz` |
| **Silnik prawy** | `MLF` / `MLB` (`FTM3` CH2/CH3) | `PTE8` / `PTE7` | MUX `6`, `200 Hz` |
| **Enkoder lewy** | `A` / `B` (`FTM1`) | `PTA12` / `PTA13` | MUX `7`, `PullUp` na `A`, `SingleCounter`, `40` imp./obr. |
| **Enkoder prawy** | `A` / `B` (`FTM2`) | `PTB18` / `PTB19` | MUX `6`, `PullUp` na `A`, `SingleCounter`, `40` imp./obr. |
| **HC-SR04** | `TRIG` | `PTD7` (`GPIOD`) | GPIO Output |
| **HC-SR04** | `ECHO` | `PTD8` (`GPIOD`) | GPIO Interrupt (`kPORT_InterruptEitherEdge`) |
| **UART0 (`uartDebug`)** | `RX` / `TX` (+ `DMA0`) | `PTA14` / `PTA15` | MUX `3`, **921 600 bps** — telemetria 191 B, logi i komendy |
| **UART2 (`uartCommunication`)** | `RX` / `TX` | `PTE17` / `PTE16` | MUX `3`, **921 600 bps** — wysyła baner startowy |
| **UART4 (`uartKLZ`)** | `RX` / `TX` | `PTE24` / `PTE25` | MUX `8`, **115 200 bps** — historyczne łącze z KLZ |
| **UART1 (zdefiniowany)** | `RX` / `TX` | `PTC3` / `PTC4` | MUX `3`, nieinstancjonowany |
| **I2C1** | `SDA` / `SCL` | `PTE0` / `PTE1` | MUX `6`, `PullUp`, `OpenDrain`, `400 kHz` (nieużywany w `init()`) |
| **Listwa LED (`LED0`–`LED7`)** | 8 diod sygnalizacyjnych | `PTA16`, `PTA17`, `PTA24`–`PTA29` | GPIO Output (animacja „Knight Rider”) |
| **Przełączniki (`SWITCH0`–`3`)** | 4 przełączniki DIP | `PTB20`–`PTB23` | GPIO Input |
| **Przyciski (`BUTTON0`–`3`)** | `PAGE+`, `VAL+`, `VAL-`, `RUN` | `PTC16`–`PTC19` | GPIO Input, aktywne stanem niskim (`0`) |
| **Wyświetlacz 7-seg** | Cyfry `A1`–`A4` | `PTC0`, `PTC1`, `PTC2`, `PTC5` | GPIO Output (`PORTC`) |
| **Wyświetlacz 7-seg** | Segmenty `A`–`G`, `DP` | `PTC8`–`PTC15` (`A=8, B=9, F=10, C=11, DP=12, E=13, D=14, G=15`) | GPIO Output (`PORTC`), aktywne niskim (`PCOR` = ON) |

---

## Timery, przerwania i przepływ sterowania

Wszystkie okresowe zadania i zdarzenia sprzętowe są rozdzielone pomiędzy 4 kanały `PIT`, zegar `SysTick` oraz przerwania peryferiów:

| Źródło przerwania | Częstotliwość / Zdarzenie | Handler | Rola |
| :--- | :--- | :--- | :--- |
| **`SysTick`** | `1 kHz` (`1 ms`) | `SysTick_Handler` | Inkrementuje `Kitty::milliseconds` (`millis()`) i ustawia `systickTrigger`. |
| **`PIT0`** (`pitCamera`) | domyślnie `50 kHz` (`20 µs`), zmieniane z menu/UART | `NXP_Camera::pitInterruptStatic` | Napędza automat stanów kamery liniowej (`SI`, `CLK`, wyzwalanie ADC). |
| **`PIT1`** (`pitSendCameraData`) | `30 Hz` | `pit_generalHandler` | Ustawia historyczne flagi `algorithmTrigger`, `commandTerminalTrigger`, `frameTrigger`, `pixyTrigger` (nieużywane przez aktualną pętlę `proc()`). |
| **`PIT2`** (`encodersPit`) | `50 Hz` (`20 ms`) | `NXP_Encoder::ISR` (prawy, potem lewy) | Odczytuje i zeruje `FTM->CNT`, przelicza RPM: `(|ticks| / 40) * 50 * 60`. |
| **`PIT3`** (`sr04.pitTimer`) | `100 kHz` (`10 µs`) | `NXP_SR04::pitCallback` | Zlicza `ticks10us`, generuje impuls `TRIG` (`10 µs`), pilnuje timeoutu echa (`40 ms`). |
| **`HSADC0_CCB`** | Koniec skanu (8 próbek) | `HSADC0_CCB_IRQHandler` | Uśrednia 8 próbek z Converter B i zapisuje do `buffer1Data[currentPixelIndex]`. |
| **`PORTD`** | Oba zbocza `PTD8` | `NXP_SR04::echoCallback` | Mierzy szerokość impulsu Echo i przelicza na milimetry. |
| **`UART0_RX_TX`** | RX full / TX empty | `Kitty::uartCallback` | Odbiera jednobajtowe komendy strojenia/sterowania; wysyła ramki telemetryczne i logi. |
| **`UART4_RX_TX`** | RX full / TX empty | `Kitty::uartKLZCallback` | Deserializuje 2-bajtową odległość z historycznego modułu KLZ przez `UART_Frame`. |
| **`DMA0`** | Zakończenie transferu | `NXP_Uart::DMAcallback` | Przekazuje obsługę wysłania reszty bufora TX w przerwaniu `TX_EMPTY`. |

> **Uwaga o wydajności kamery:** przy `PIT0 = 50 kHz` (`20 µs`) pojedynczy odczyt klatki trwa ok. `7` kroków startowych + `128 × 2` kroków taktowania + `2` kroki `WAIT_END_1` ≈ `265–268` tyknięć PIT, co daje efektywnie ok. **186–189 FPS** (wzór użyty w `findPatterns` zakłada skalę `cameraPitFrequency / 268.0f`).

---

## Głęboki opis podsystemów i algorytmów

### Kamera liniowa (`NXP_Camera` + `HSADC0`)

Sterownik [NXP_camera.cpp](targets/MKV/NXP_hal/NXP_camera.cpp) obsługuje 128-pikselową kamerę liniową (typu TSL1401) za pomocą programowego taktowania w przerwaniu `PIT0`. Podczas `init()` do kolejki `HSADC0` (Converter B, kanał `B_CH3`, pin `PTB1`) dopisywanych jest **8 identycznych próbek** — dla każdego piksela sprzętowy skan wykonuje więc 8 konwersji, które w ISR są uśredniane w celu redukcji szumu.

```mermaid
stateDiagram-v2
    [*] --> STOPPED
    STOPPED --> START: camera.start()
    START --> SET_SI_PIN
    SET_SI_PIN --> SET_FIRST_CLOCK_PIN: SIPin = 1
    SET_FIRST_CLOCK_PIN --> RESET_SI_PIN: CLK = 1
    RESET_SI_PIN --> RESET_FIRST_CLOCK_PIN: SIPin = 0
    RESET_FIRST_CLOCK_PIN --> WAIT_1: CLK = 0, idx = -1
    WAIT_1 --> WAIT_2
    WAIT_2 --> SET_CLOCK_PIN
    SET_CLOCK_PIN --> RESET_CLOCK_PIN: idx++ (< 128), CLK = 1
    RESET_CLOCK_PIN --> SET_CLOCK_PIN: adc.startConversion(), CLK = 0
    SET_CLOCK_PIN --> WAIT_END_1: idx == 128 (cameraDataReceived = true)
    WAIT_END_1 --> START: po 2 tickach
```

Pobranie danych w `Kitty::proc()` odbywa się metodą `getData(uint16_t*&)` poprzez krótkie wyłączenie przerwań i przekazanie **wskaźnika bezpośrednio na `buffer1Data`** — unika to kopiowania 256 bajtów w każdej iteracji pętli.

---

### Algorytm śledzenia linii (`Algorithm::calculatePosition`)

Implementacja w [targets/MKV/algorithms/camera.cpp](targets/MKV/algorithms/camera.cpp) realizuje następujący potok przetwarzania dla każdej klatki `data[128]`:

1. **Średnia jasność bieżącej klatki**:
   $$\text{brightness} = \frac{1}{128} \sum_{i=0}^{127} \text{data}[i]$$
2. **Długookresowa średnia jasności (filtr EMA)** używana dalej do detekcji przejść:
   $$\text{brightnessMean}_t = (1 - \alpha_{\text{bm}})\,\text{brightnessMean}_{t-1} + \alpha_{\text{bm}}\,\text{brightness}_t$$
3. **Adaptacyjne wyszukiwanie obu krawędzi linii** wokół połowy poprzedniej pozycji (`position / 2`) z marginesem `lineSearchOffset = 10`:
   - `rightLinePosition`: ostatni indeks `i` z zakresu `[0, position/2 - 10)` spełniający `data[i] < brightness`.
   - `leftLinePosition`: najmniejszy indeks `i` schodzący z zakresu `[127, position/2 + 10)` spełniający `data[i] < brightness`.
4. **Wyznaczenie i wygładzenie odchyłki od środka toru**:
   - `position = leftLinePosition + rightLinePosition` (wartość `0..256`)
   - `adjustedPosition = position / 2.0f - 64` (zakres ok. `[-64, +64]`)
   - Filtr EMA + stały offset korekcyjny:
     $$\text{filteredPosition}_t = (1 - \alpha)\,\text{filteredPosition}_{t-1} + \alpha\,(\text{adjustedPosition} + \text{algorithmOffset})$$
5. **Kierowanie serwem** w `Kitty::proc()`:
   `servoPosition = -(position / servoDivider)` (a w trybie `distanceModeActive` serwo jest prostowane do `0`).

---

### Detekcja przejść i wzorców (`findCrossings` / `findPatterns`)

Przed analizą przejść i wzorców klatka przechodzi przez osobny filtr czasowy EMA (`filteredData[i]`, współczynnik `cameraCrossingFilterAlpha`):

- **Detekcja przejść (`findCrossings`)**:
  - Dynamiczny próg: `brightnessCrossThreshold = brightnessMean * crossingsBrightnessMultiplier`.
  - W oknie `[1 + crossingsCut, 125 - crossingsCut)` zliczane są stabilne zbocza opadające i narastające (wymagane 2 kolejne próbki poniżej progu i 2 powyżej progu, co eliminuje pojedyncze szpilki szumu).
- **Detekcja wzorca (`findPatterns`)**:
  - Po starcie biegu detekcja jest zablokowana przez `patternDetectTimeoutMs` (domyślnie `1500 ms`), przy czym upływ czasu wyznaczany jest na podstawie licznika przetworzonych klatek `patternTimeIterator` i nominalnej częstotliwości `cameraPitFrequency / 268.0f`.
  - Sygnał jest wygładzany 3-punktowym filtrem wagowym: `smoothedData[i] = (data[i-1] + 5*data[i] + data[i+1]) / 7`.
  - Obliczana jest znormalizowana **korelacja Pearsona** pomiędzy `smoothedData[0..127]` a zaszytym 128-elementowym wzorcem referencyjnym `pattern[128]` (statystyki wzorca `meanPattern` i `stdPattern` są wyznaczane jednorazowo).
  - Warunek aktywacji:
    ```cpp
    if (corr > params.getPatternCorrelationThreshold() && crossings >= 5)
    ```
  - W momencie spełnienia warunku `findPatterns()` zwraca `true`, co ustawia `differential.setPatternDetected(true)`.

---

### Dyferencjał, regulatory PID i dwuetapowe hamowanie (`Differential`)

Klasa `Differential` ([targets/MKV/algorithms/motor.cpp](targets/MKV/algorithms/motor.cpp)) działa w dwóch trybach:

#### 1. Tryb wyścigowy (jazda po torze)
- **Redukcja prędkości na zakręcie** (oba koła):
  $$\text{brakeComponent} = \text{clamp}\!\left(1 - \frac{|\text{position}|}{\text{brakeAll}},\; \text{brakeClamp},\; 1.0\right)$$
- **Mechanizm różnicowy** (dodatkowe zwolnienie wewnętrznego koła):
  $$\text{diffComponent} = \text{clamp}\!\left(1 - \frac{|\text{position}|}{\text{brakeOne}},\; \text{diffClamp},\; 1.0\right)$$
- Dla `position >= 0`:
  - `setLeftMotorRPM  = startRPM * brakeComponent`
  - `setRightMotorRPM = startRPM * brakeComponent - rpmOffset * (1 - diffComponent)`
- Dla `position < 0`: odwrotnie.
- Nastawy i pomiary z enkoderów są normalizowane przez `startRPM` i przekazywane do dwóch niezależnych instancji `PID` (`Kp=2.0`, `Ki=0.00659`, `Kd=0.01`, limit `±1.0`).
- **Zabezpieczenie przed rozbieganiem**: gdy którykolwiek enkoder przekroczy `5000 RPM`, moc obu silników jest natychmiast ustawiana na `0.0f` (`emergencyBrake = true`).

#### 2. Tryb dwuetapowego zatrzymania (po wykryciu wzorca, gdy `isPatternStopEnabled == true`)
- **Etap 1 — płynne zwalnianie**:
  Po ustawieniu `patternDetected` wartość `startRPM` jest liniowo zmniejszana:
  `patternRpm = startRPM - (currentMillis - patternDetectedMillis) / 20`, aż osiągnie `450 RPM` (`slowedDown = true`), jednocześnie podnosząc `brakeClamp` i `diffClamp` do `1.0f`.
- **Etap 2 — precyzyjne zatrzymanie na dystans (`distanceModeActive`)**:
  Gdy `sr04Distance < 300 mm` i `patternDetected == true`, włączany jest tryb utrzymywania dystansu z osobnym regulatorem `distancePID` (`Kp = 0.015`, `Ki = 0.0002`, `Kd = 0.012`):
  - Cel: `150 mm` (przełączany na `90 mm`, jeśli aktualny dystans spadnie poniżej `150 mm`).
  - Strefa martwa: `|current - target| < 10 mm` → reset całki `distancePID`, moc `0.0f`. Po utrzymaniu się w strefie martwej przez **`3000 ms`** ustawiana jest flaga `finalStopDone = true` (serwo na `0`, silniki na `0`, koniec jazdy).
  - Poza strefą martwą wyjście `distancePID` jest ograniczane do `[-0.7, 0.05]` (a po `10 s` od startu trybu stopu do `[-0.7, 0.15]`, aby umożliwić delikatne dojechanie).
  - **Zabezpieczenie prądowe/czasowe**: jeżeli `|output| >= 0.5` utrzymuje się przez ponad `1000 ms`, silniki są wyłączane (`0.0f`).

#### Algorytm `PID` ([targets/MKV/algorithms/pid.cpp](targets/MKV/algorithms/pid.cpp))
- Całkowanie metodą trapezów: `integral += Ki * (error + previousError) / 2.0f`, ograniczone do `±maxValue` (anti-windup).
- Człon różniczkujący liczony po wartości mierzonej (`derivative-on-measurement`): `derivative = (current - previousTarget) * Kd`.
- Wyjście nasycane do `[-maxValue, maxValue]`.

---

### Czujnik odległości HC-SR04 (`NXP_SR04`)

Driver [targets/MKV/NXP_hal/NXP_SR04.cpp](targets/MKV/NXP_hal/NXP_SR04.cpp) działa w pełni asynchronicznie bez blokowania CPU:
- `PIT3` pracuje z częstotliwością `100 kHz` (krok `10 µs`).
- Co `5000` tyknięć (**50 ms**) wystawiany jest impuls `TRIG` o długości `1` ticka (**10 µs**).
- Przerwanie zboczowe na `PTD8` (`ECHO`) zapisuje znaczniki czasu `echoStart` i `echoEnd` w jednostkach `10 µs`.
- Krótkie zakłócenia (`delta < 5`, tj. `< 50 µs`) są ignorowane.
- Odległość jest przeliczana stałoprzecinkowo na milimetry: `distanceMm = (us * 10 + 29) / 58`.
- Brak echa przez `40 ms` (`echoTimeotMs = 40`) kończy pomiar wartością `0xFFFF`.

---

### Napęd, serwo i enkodery kwadraturowe

- **Silniki (`NXP_Motor`)**: częstotliwość PWM `200 Hz` na `FTM3`, dwa kanały PWM na silnik (`pwmForward`, `pwmBackward`), wspólny pin `enablePin = PTE4`. Uwaga na polaryzację: wartość **`<= 0.0f`** steruje kierunkiem `FORWARDS` (wpisując `-value` na `pwmForward`), a `> 0.0f` steruje `BACKWARDS` na `pwmBackward`.
- **Serwo (`NXP_Servo`)**: PWM `200 Hz` na `FTM0` CH4. W `init()` wyznaczany jest środek `centerTicks = 1.5 ms`, maksymalne wychylenie ograniczono do `35°` i pomnożono przez `servoMultiplier = 2.0f`. Przed podaniem na PWM wartość jest przesuwana o `offset = -0.07f` i przycinana do `[-0.9, 0.9]`.
- **Enkodery (`NXP_Encoder`)**: `FTM1` (lewy) i `FTM2` (prawy) pracują w trybie `SingleCounter` (`QUADEN = 1`, `QUADMODE = 1`, `40` impulsów na obrót). Co `20 ms` (`PIT2` @ `50 Hz`) licznik `CNT` jest odczytywany jako `int16_t`, zerowany i przeliczany na RPM.

---

### Warstwa abstrakcji `HALina` i system logowania

- **`halina/`**: zestaw czystych interfejsów C++ (pierwotnie współdzielonych między platformami `MKV` i `KLZ`), wykorzystujących `microsoft/GSL`. W `NXP_hal` znajdują się ich konkretne implementacje dla `MKV58F24`.
- **`halina/command_terminal/`**: gotowy szablon parsera komend tekstowych (wyłączony z `CMakeLists.txt`), ale jego nagłówek `cyclicBuffer.hpp` jest aktywnie wykorzystywany przez `NXP_Uart` do kolejkowania pakietów DMA.
- **`debug_module/`**: makro `log_notice`, `log_debug`, `log_error` itd. z poziomem i numerem kanału kontrolowanym przez preprocesor. Wynik formatowania trafia przez funkcję `logWrite()` bezpośrednio na `uartDebug` (`UART0`).

---

## Centralna konfiguracja parametrów (`NXP_Params`)

Wszystkie domyślne wartości zdefiniowane są w [targets/MKV/NXP_hal/NXP_Params.hpp](targets/MKV/NXP_hal/NXP_Params.hpp):

| Parametr | Typ | Wartość domyślna | Znaczenie |
| :--- | :---: | :---: | :--- |
| `servoDivider` | `float` | `19.0f` | Dzielnik pozycji linii dla serwa: `servoPos = -(position / servoDivider)`. |
| `algorithmFilterAlpha` | `float` | `0.7f` | Współczynnik filtra EMA wygładzającego pozycję z kamery. |
| `algorithmOffset` | `float` | `1.7f` | Stałe przesunięcie korygujące pozycję linii (kalibracja montażu kamery). |
| `patternCorrelationThreshold` | `float` | `0.58f` | Minimalny próg korelacji Pearsona do uznania wzorca. |
| `patternDetectTimeoutMs` | `uint32_t` | `1500` | Czas blokady detekcji wzorców po starcie biegu (ms). |
| `isPatternStopEnabled` | `bool` | `true` | Globalne włączenie/wyłączenie zatrzymywania po wykryciu wzorca. |
| `startRPM` | `uint32_t` | `3800` | Bazowa prędkość zadana kół na prostej [RPM]. |
| `rpmOffset` | `uint32_t` | `750` | Maksymalna redukcja obrotów wewnętrznego koła w zakręcie [RPM]. |
| `brakeAll` | `float` | `19.0f` | Dzielnik hamowania obu kół w zakręcie (mniejsza wartość = mocniejsze hamowanie). |
| `brakeOne` | `float` | `19.5f` | Dzielnik różnicowania kół w zakręcie (mniejsza wartość = większa różnica). |
| `brakeClamp` | `float` | `0.55f` | Dolne ograniczenie współczynnika prędkości w zakręcie dla obu kół. |
| `diffClamp` | `float` | `0.0f` | Dolne ograniczenie współczynnika różnicowego dla koła wewnętrznego. |
| `pidKp` | `float` | `2.0f` | Wzmocnienie proporcjonalne PID silników. |
| `pidKi` | `float` | `0.00659f` | Wzmocnienie całkujące PID silników. |
| `pidKd` | `float` | `0.01f` | Wzmocnienie różniczkujące PID silników. |
| `crossingsBrightnessMultiplier` | `float` | `1.0f` | Mnożnik średniej jasności wyznaczający próg dla `findCrossings`. |
| `brightnessMeanAlpha` | `float` | `0.3f` | Współczynnik EMA aktualizujący `brightnessMean`. |
| `crossingsCut` | `uint8_t` | `0` | Liczba pikseli obcinanych z lewej i prawej krawędzi klatki w `findCrossings`. |
| `cameraCrossingFilterAlpha` | `float` | `0.5f` | Współczynnik czasowego filtra EMA klatki `filteredData` przed detekcją przejść/wzorca. |
| `cameraPitFrequency` | `uint32_t` | `50000` | Częstotliwość przerwania `PIT0` taktującego kamerę [Hz]. |
| `uartEnabled` | `bool` | `true` | Pozwala zablokować obsługę komend RX w `Kitty::uartCallback`. |

---

## Menu pokładowe na wyświetlaczu 7-segmentowym (`NXP_Menu`)

Po starcie mikrokontrolera wyświetlacz pokazuje **`HEJA`**, a pojazd oczekuje w trybie menu. Do nawigacji służą 4 przyciski (aktywne stanem niskim):

| Przycisk | Pin | Funkcja |
| :---: | :---: | :--- |
| `BUTTON0` (`BUTTON_PAGE`) | `PTC16` | Przejście do następnej strony (po zmianie przez `800 ms` wyświetlana jest nazwa) |
| `BUTTON1` (`BUTTON_VALUE_PLUS`) | `PTC17` | Zwiększenie parametru / `ON` |
| `BUTTON2` (`BUTTON_VALUE_MINUS`) | `PTC18` | Zmniejszenie parametru / `OFF` |
| `BUTTON3` (`BUTTON_RUN`) | `PTC19` | Start przejazdu (`delay_ms(3000)` → wyczyszczenie flag wzorca → `motors.run()` → wygaszenie wyświetlacza) |

Debounce przycisków wynosi `175 ms`. Wyświetlacz używa specjalnej pary znaków `\[` do złożenia szerokiej litery `M` na dwóch sąsiednich cyfrach 7-segmentowych (np. `RP\[` wyświetla się jako `RPM`, `C\[U` jako `CMU`, `TI\[` jako `TIM`).

| Indeks | Enum `MenuPage` | Etykieta | Format na LED | Krok (`+` / `-`) |
| :---: | :--- | :---: | :--- | :--- |
| 0 | `PAGE_STARTRPM` | `RPM` (`RP\[`) | `startRPM` | `±50` |
| 1 | `PAGE_ENABLE_UART` | `UART` | `ON` / `OFF` | `true` / `false` |
| 2 | `PAGE_CORR` | `CORR` | `patternCorrelationThreshold × 100` | `±0.01` |
| 3 | `PAGE_PATTERN_TIMEOUT` | `TIM` (`TI\[`) | `patternDetectTimeoutMs / 100` | `±250 ms` |
| 4 | `PAGE_PATTERN_STOP_ENABLE` | `PATT` | `ON` / `OFF` | `true` / `false` |
| 5 | `PAGE_SERVODIV` | `SDIV` | `servoDivider × 10` | `±0.1` |
| 6 | `PAGE_SERVOALPHA` | `SALP` | `algorithmFilterAlpha × 100` | `±0.05` |
| 7 | `PAGE_PID_KP` | `PIDP` | `pidKp × 100` | `±0.01` |
| 8 | `PAGE_PID_KI` | `PIDI` | `pidKi × 10000` | `±0.0001` |
| 9 | `PAGE_BRAKE_ALL` | `BRKA` | `brakeAll × 10` | `±0.5` |
| 10 | `PAGE_BRAKE_ONE` | `BRK1` | `brakeOne × 10` | `±0.5` |
| 11 | `PAGE_BRAKE_CLAMP` | `BCLA` | `brakeClamp × 100` | `±0.05` |
| 12 | `PAGE_RPMOFFSET` | `ROFF` | `rpmOffset` | `±50` |
| 13 | `PAGE_DIFFCLAMP` | `DCLA` | `diffClamp × 100` | `±0.05` |
| 14 | `PAGE_CROSSCUT` | `CCUT` | `crossingsCut` | `±1` |
| 15 | `PAGE_BRIGHTNESSALPHA` | `BALP` | `brightnessMeanAlpha × 100` | `±0.05` |
| 16 | `PAGE_CROSSING_MULT` | `CMU` (`C\[U`) | `crossingsBrightnessMultiplier × 100` | `±0.05` |
| 17 | `PAGE_CROSSINGALPHA` | `CALP` | `cameraCrossingFilterAlpha × 100` | `±0.05` |
| 18 | `PAGE_CAMFREQ` | `CFRE` | `cameraPitFrequency / 1000` | `±1000 Hz` |
| 19 | `PAGE_ALGORITHM_OFFSET` | `AOFF` | `algorithmOffset × 100` | `±0.1` |
| 20 | `PAGE_0RPM` | `TEST` | `----` (wyłącza silniki) | *nieosiągalna — patrz [Znane niuanse](#znane-niuanse-usterki-i-dług-techniczny)* |

---

## Telemetria binarna i zdalne sterowanie przez UART

### Ramka telemetryczna 191 bajtów (`UART0`)

W [NXP_Kitty.cpp](targets/MKV/NXP_hal/NXP_Kitty.cpp) co druga klatka kamery wysyła przez `uartDebug` (`UART0`, **921 600 bps**, 8N1) binarną ramkę o stałej długości `FRAME_SIZE = 191` bajtów. Wszystkie wartości wielobajtowe zapisywane są w kolejności **big-endian** (MSB najpierw).

| Bajty (indeksy) | Typ | Pole | Skalowanie / Uwagi |
| :---: | :---: | :--- | :--- |
| `0..3` | `uint8[4]` | Nagłówek synchronizacyjny | Stałe bajty: `0x00, 0xFF, 0x00, 0xFF` |
| `4..131` | `uint8[128]` | Dane z kamery liniowej | `buffer[i] / 110` |
| `132` | `uint8` | Pozycja linii | `uint8_t(position + 63)` |
| `133` | `uint8` | *Nieprzypisany (rezerwa)* | Wartość zawsze `0` |
| `134..135` | `uint16` | `encoderLeft.getRPM()` | [RPM] |
| `136..137` | `uint16` | `encoderRight.getRPM()` | [RPM] |
| `138..139` | `uint16` | `startRPM` | [RPM] |
| `140..141` | `uint16` | `sr04Distance` | [mm] (`0xFFFF` = timeout) |
| `142..143` | `uint16` | `differential.getLeft()` | `(val + 1) × 100` (`[-1, 1]` → `[0, 200]`) |
| `144..145` | `uint16` | `differential.getRight()` | `(val + 1) × 100` (`[-1, 1]` → `[0, 200]`) |
| `146` | `uint8` | `menuActive` | `0x01` = menu aktywne, `0x00` = jazda |
| `147` | `uint8` | `isPatternDetected` | `0x01` = wykryto wzorzec |
| `148..149` | `uint16` | `servoDivider` | `val × 100` |
| `150..151` | `uint16` | `algorithmFilterAlpha` | `val × 1000` |
| `152..153` | `uint16` | `patternCorrelationThreshold` | `val × 1000` |
| `154..155` | `uint16` | `pidKp` | `val × 1000` |
| `156..157` | `uint16` | `pidKi` | `val × 100000` |
| `158..159` | `uint16` | `brakeAll` | `val × 1000` |
| `160..161` | `uint16` | `brakeOne` | `val × 1000` |
| `162..163` | `uint16` | `brakeClamp` | `val × 1000` |
| `164..165` | `uint16` | `diffClamp` | `val × 1000` |
| `166..167` | `uint16` | `rpmOffset` | [RPM] |
| `168..169` | `uint16` | `brightness` | `getBrightness() / 110` |
| `170..171` | `uint16` | `leftLinePosition` | indeks `[0..127]` |
| `172..173` | `uint16` | `rightLinePosition` | indeks `[0..127]` |
| `174` | `uint8` | `crossings` | liczba wykrytych zboczy |
| `175..176` | `uint16` | `crossingsBrightnessMultiplier` | `val × 1000` |
| `177..178` | `uint16` | `brightnessMeanAlpha` | `val × 1000` |
| `179` | `uint8` | `crossingsCut` | margines brzegowy w pikselach |
| `180..181` | `uint16` | `cameraCrossingFilterAlpha` | `val × 1000` |
| `182..183` | `uint16` | `brightnessCrossThreshold` | `val / 110` |
| `184` | `uint8` | `cameraPitFrequency` | `val / 1000` [kHz] |
| `185..186` | `uint16` | `algorithmOffset` | `val × 1000` |
| `187..188` | `uint16` | `patternDetectTimeoutMs` | [ms] |
| `189..190` | `uint16` | `pidKd` | `val × 1000` |

### Komendy jednobajtowe (`Kitty::uartCallback`)

Gdy `params.getUartEnabled()` jest `true`, pojedyncze znaki ASCII wysłane na `UART0` (`921 600 bps`) wykonują poniższe akcje (idealne do strojenia na żywo z terminala lub panelu w Pythonie):

| Znak(i) | Akcja |
| :---: | :--- |
| `r` | Start jazdy z poziomu UART (wyłącza menu, włącza silniki, resetuje flagi wzorców i PID, inicjalizuje serwo) |
| `s` | Zatrzymanie silników (`motors.setEnabled(false)`) |
| `x` | Programowy reset MCU (`NVIC_SystemReset()`) |
| `o` | Ustawia `startRPM = 0` (w kodzie wywołane `setStartRPM(0.3)` na `uint32_t`) |
| `+` / `-` | `startRPM` `±100` |
| `a` / `b` | `brakeOne` `±0.5` |
| `c` / `d` | `brakeAll` `±0.5` |
| `e` / `f` | `servoDivider` `±0.5` |
| `g` / `h` | `pidKp` `±0.05` (aktualizuje oba regulatory PID) |
| `i` / `j` | `pidKi` `±0.0001` (aktualizuje oba regulatory PID) |
| `,` / `.` | `pidKd` `±0.005` (aktualizuje oba regulatory PID) |
| `k` / `l` | `algorithmFilterAlpha` `±0.05` |
| `m` / `n` | `brakeClamp` `±0.05` |
| `5` / `6` | `diffClamp` `±0.05` |
| `7` / `8` | `rpmOffset` `±50` |
| `9` / `0` | `patternCorrelationThreshold` `±0.01` |
| `!` / `@` | `crossingsBrightnessMultiplier` `±0.05` |
| `#` / `$` | `crossingsCut` `±1` |
| `%` / `^` | `brightnessMeanAlpha` `±0.05` |
| `&` / `*` | `cameraCrossingFilterAlpha` `±0.05` |
| `(` / `)` | `cameraPitFrequency` `±1000 Hz` (natychmiast aktualizuje `PIT0`) |
| `{` / `}` | `algorithmOffset` `±0.1` |
| `[` / `]` | `patternDetectTimeoutMs` `±250 ms` |
| `:` / `;` | Włączenie (`true`) / wyłączenie (`false`) `isPatternStopEnabled` |
| `1` / `2` | Ręczny napęd: przód / tył (krok `±0.1`, clamp `[-0.2, 0.3]` / `[-0.3, 0.3]`) |
| `3` / `4` | Ręczne sterowanie serwem: `±0.2` |

### Protokół ramkowy `UART_Frame` (`UART4` / historyczny KLZ)

Na porcie `UART4` (`115 200 bps`) nadal podpięty jest deserializer [uart_frame.cpp](targets/MKV/application/uart_frame.cpp) obsługujący ramkę:

```text
[ 0xFF 0xFF 0xFF 0xFF ] [ MSB ] [ LSB ] [ 0xFF ]
       nagłówek         2 bajty danych   koniec
```

Odebrana wartość `uint16_t` (big-endian) przekazywana jest do `differential.setKlzDistance(distance)`. Po zastąpieniu płytki KLZ lokalnym czujnikiem `HC-SR04` wartość `klzDistance` nie jest już używana w sterowaniu.

---

## Budowanie, wgrywanie i formatowanie kodu

### Wymagania

- **CMake** `>= 3.24`
- **GNU Arm Embedded Toolchain** (`arm-none-eabi-gcc`, `arm-none-eabi-g++`, `arm-none-eabi-objcopy`, `arm-none-eabi-size`)
- **Make** (lub Ninja)
- **Git** i dostęp do internetu podczas pierwszej konfiguracji (pobieranie [microsoft/GSL](https://github.com/microsoft/GSL) przez `ExternalProject_Add`)
- **OpenOCD** (dla programatora **ST-Link**) lub **SEGGER J-Link**
- *(Opcjonalnie)* **clang-format** do formatowania źródeł

### Kompilacja firmware'u (`MKV`)

Domyślnie `CMakeLists.txt` buduje target `MKV` i tworzy artefakty w `build/build/MKV/bin/`: `MKV`, `MKV.elf` oraz `MKV.hex`.

```powershell
# Windows (PowerShell)
cmake -B build -G "MinGW Makefiles"
cmake --build build -j
```

```bash
# Linux / macOS / MSYS2
cmake -B build
cmake --build build -j$(nproc)
```

Kluczowe flagi kompilacji i linkowania:
- C: `-std=gnu11 -Wall -Wstrict-prototypes -Wextra -fomit-frame-pointer -ffunction-sections -fdata-sections -mcpu=cortex-m7 -mthumb`
- C++: `-std=gnu++2a -fconcepts -fno-exceptions -fno-rtti -Wall -Wextra ...`
- Globalne (nadpisują `CMAKE_BUILD_TYPE`): `-Ofast -g0 -DNDEBUG -flto -DLOG_LEVEL=LOG_LEVEL_ALL`
- Linker: `-T MKV58F1M0xxx24.ld -flto -Wl,--gc-sections -specs=nano.specs -specs=nosys.specs -lc`

### Wgrywanie na płytkę

**ST-Link + OpenOCD** (cel zdefiniowany przez `target_stlink_flash(MKV)` w `functions.cmake`, korzysta z [targets/MKV/openocd.cfg](targets/MKV/openocd.cfg)):

```bash
cmake --build build --target MKV.flash_stlink
```

Lub ręcznie:

```bash
openocd -f targets/MKV/openocd.cfg -c "program build/build/MKV/bin/MKV.elf verify reset exit"
```

**SEGGER J-Link:** w [jlink/flash.jlink.template](jlink/flash.jlink.template) znajduje się gotowy szablon komend (funkcja `target_jlink_flash` w `functions.cmake` nie jest aktualnie wywoływana w `targets/MKV/target.cmake`).

---

## Testy jednostkowe (`targets/x86`)

Katalog `targets/x86/` zawiera konfigurację CMake pobierającą **GoogleTest `release-1.12.0`** oraz trzy testy w [algorithm_test.cpp](targets/x86/algorithm_test.cpp) (`findThreshold`, `LeftSide`, `RightSide`) oparte o dane testowe z `line_test_data.hpp`.

> **Status aktualny:** target `x86` **nie kompiluje się bez aktualizacji** względem obecnego kodu w `targets/MKV/algorithms/`. Klasa `Algorithm` wymaga teraz w konstruktorze referencji (`encoderLeft`, `encoderRight`, `differential`, `params`), a metoda `calculatePosition()` przyjmuje dodatkowy argument `currentMillis`. Ponadto w `targets/x86/target.cmake` brakuje linkowania z `motor.cpp` i `pid.cpp` lub wydzielenia czystej logiki przetwarzania obrazu bez zależności sprzętowych.

---

## Znane niuanse, usterki i dług techniczny

Poniższa lista pochodzi bezpośrednio z analizy aktualnego kodu źródłowego i ma pomóc osobom przejmującym lub debugującym projekt:

1. **Zamienione kanały sprzężenia zwrotnego enkoderów w `Differential::proc()`** ([motor.cpp](targets/MKV/algorithms/motor.cpp)): `pidOutLeft` otrzymuje jako pomiar `encoderRight.getRPM()`, a `pidOutRight` otrzymuje `encoderLeft.getRPM()`. Warto zweryfikować to na sprzęcie (może kompensować odwrotne podłączenie enkoderów albo powodować krzyżowe sprzężenie w zakrętach).
2. **Niedostępna strona `PAGE_0RPM` w menu** ([NXP_menu.cpp](targets/MKV/NXP_hal/NXP_menu.cpp)): warunek `if (currentMenuPage > 19) currentMenuPage = PAGE_STARTRPM;` zawija licznik przed indeksem `20`, przez co strona `TEST` (`PAGE_0RPM`) jest nieosiągalna. Dodatkowo w `PAGE_PATTERN_TIMEOUT` i `PAGE_ENABLE_UART` występuje literówka `!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get() / 100.0f` (działa przez konwersję `bool` → `float`, ale powinna zostać poprawiona).
3. **Konflikt kanału `UART0` (`uartDebug`)**: na tym samym porcie jednocześnie wysyłane są surowe binarne ramki 191 B oraz tekstowe logi `log_notice`/`fctprintf` (np. po odebraniu ramki KLZ lub resetu), co może wymagać ostrożnego parsera po stronie PC.
4. **Kolejność inicjalizacji pól w `Kitty`** ([NXP_Kitty.hpp](targets/MKV/NXP_hal/NXP_Kitty.hpp)): pole `newAlgorithm` jest zadeklarowane **przed** `differential`, choć przyjmuje do niego referencję w konstruktorze. Z kolei w `Kitty::init()` metody `menu.init()` i `camera.start()` są wywoływane dwukrotnie, a `motors.setValue(0.2, 0.2)` jest wywoływane przy zablokowanym mostku H.
5. **Komenda `'o'` w `Kitty::uartCallback()`**: wywołuje `setStartRPM(0.3)`, co przy typie parametru `uint32_t` obcina wartość do `0`.
6. **Odwrócone nazewnictwo stron w `Algorithm::calculatePosition()`**: `rightLinePosition` skanuje indeksy od `0` wzwyż (lewa część obrazu), a `leftLinePosition` od `127` w dół (prawa część obrazu). Jest to spójne ze znakiem minus w `servoPosition = -(position / servoDivider)`. Dodatkowo `findCrossings()` zawsze zwraca `false` (wynik przekazuje przez pole `crossings`).
7. **Nieprecyzyjne czyszczenie flag `HSADC`** ([NXP_adc.cpp](targets/MKV/NXP_hal/NXP_adc.cpp)): wszystkie handlery `HSADC0_CCA`, `HSADC0_CCB`, `HSADC1_CCA`, `HSADC1_CCB` czyszczą flagę `HSADC0->STAT |= HSADC_STAT_EOSIB_MASK` (zawsze konwerter B na `HSADC0`).
8. **Błąd w callbacku `DMA`** ([NXP_DMA.cpp](targets/MKV/NXP_hal/NXP_DMA.cpp)): w gałęzi `else if (DMA0->INT & (1u << cal2))` przekazywany jest `dmaHandlers[cal1]->args` zamiast `dmaHandlers[cal2]->args`.
9. **Komentarze vs kod w `NXP_SR04.cpp`**: komentarz mówi o interwale `30 ms`, podczas gdy `delayTicks >= 5000` przy tyknięciu `10 µs` daje `50 ms`; komentarz o timeoutcie podaje `25 ms`, podczas gdy `echoTimeotMs = 40` ms.
10. **Martwe / nieużywane elementy kodu**:
    - bajt `133` w ramce telemetrycznej 191 B jest nieprzypisany;
    - `NXP_camera.cpp` ustawia `cameraState = STOPPED` i w następnej linii od razu nadpisuje na `WAIT_END_1`;
    - `CMakeLists.txt` nadal ma fallback `set(TARGET KLZ)` mimo usunięcia katalogu `targets/KLZ` oraz wymusza flagi Release (`-Ofast -g0 -DNDEBUG -flto`) niezależnie od `CMAKE_BUILD_TYPE`;
    - `targets/MKV/README.md` to pozostałość po szablonie STM32CubeMX;
    - `NXP_I2C`, `NXP_frame.hpp`, `commandManager`, `PWM_Filter` oraz `halina/command_terminal/` (poza `cyclicBuffer.hpp`) nie są obecnie używane.
11. **Odwrotna polaryzacja sterowania `NXP_Motor`**: wartości ujemne oznaczają jazdę do przodu (`FORWARDS`), a dodatnie do tyłu (`BACKWARDS`). Warto o tym pamiętać przy analizie wyjść `differential.getLeft()` / `getRight()` i `distancePID`.

---

## Kierunki dalszego rozwoju

- Odseparowanie kanału telemetrii binarnej od logów tekstowych (np. przeniesienie logów na `UART2` lub pełne ustrukturyzowanie w ramce) oraz wysłanie danych przez DMA bez blokowania pętli.
- Rozszerzenie testów jednostkowych `targets/x86` przez wydzielenie czystej logiki `Algorithm` (bez zależności od `NXP_Encoder`/`Differential`) oraz dodanie testów dla `Differential` i `UART_Frame`.
- Poprawka zawijania stron w `NXP_Menu`, literówek `/ 100.0f`, kolejności pól w `NXP_Kitty`, handlerów `HSADC`/`DMA` oraz przeniesienie flag `-Ofast`/`-g0` do `CMAKE_C_FLAGS_RELEASE` / `CMAKE_CXX_FLAGS_RELEASE`.
- Dodanie obsługi `PID Kd` i zapisu parametrów `NXP_Params` do nieulotnej pamięci Flash / `FLEX_RAM`, aby zachować dostrojenia po resecie.
- Dodanie do repozytorium narzędzia hostowego (np. skryptu Python) do odbioru ramki 191 B, wizualizacji sygnału z kamery 128 px i wygodnego strojenia parametrów.
- Wykorzystanie sprzętowej jednostki zmiennoprzecinkowej Cortex-M7 (`-mfloat-abi=hard -mfpu=fpv5-sp-d16`, obecnie `ARMFLOAT` jest zakomentowane w `targets/MKV/target.cmake`).

