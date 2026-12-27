<!-- NEXT -->
- **Stara wersja MKV** — katalog główny repozytorium zawiera stary firmware dla MKV58, który nie został zmieniony; `nxp_car_v2/` to samodzielny projekt.

---

## Architektura systemu

Program opiera się na klasie `Car(IBoard&)`, która jest agnostyczna co do mikrokontrolera. Dwie implementacje interfejsu `IBoard` zapewniają sprzętową warstwę:

- `rt1062::Board` — właściwa płytka na **NXP i.MX RT1062** (stubs platformy, brak kodu producenta).
- `sim::SimBoard` — symulator hostowy do testów bez sprzętu.

Schemat blokowy:

```
+------------------+       +---------------------+
|  main.cpp        | --->  |   rt1062::Board     |
|                  |       |                     |
+------------------+       +----------+----------+
                                      |
+------------------+       +----------v----------+
| Car (IBoard&)    | <---- |  aplikacja:         |
|                  |       |  - Menu             |
| init()           |       |  - Telemetry        |
+------------------+       |  - Car               |
                           +-----------+----------+
                                       |
                          +------------v-----------+
                          | algorytmy (algos/)     |
                          | - LineTracker          |
                          | - PatternDetector      |
                          | - CameraFusion         |
                          | - DriveController      |
                          | - ObstacleStopper      |
                          | - Pid                  |
                          +-----------+------------+
                                       |
                          +------------v-----------+
                          | HAL (include/kitty/hal/)|
                          | IBoard, IPwm, II2c...  |
                          +-------------------------+
```

### Przebieg pojedynczego cyklu sterowania

Główna pętla `Car::proc()` działa w następującej kolejności:

1. **Komendy UART** (`Telemetry::handleCommand()`) — start/stop/reset/zmiana parametrów; jeśli nie ma UART ani telemetrii, pomija ten krok.
2. **Menu OLED** (`Menu::update()`, `Menu::render()`) — aktualizacja stanu wybranych pozycji i rysowanie; odczytanie wciśniętych przycisków.
3. **Kamery** — pobranie klatek z obu kamer liniowych, wykonanie przez `LineTracker` (środek, filtry), przez `PatternDetector` (korelacja, przejścia) oraz fuzja w `CameraFusion`.
4. **Sterowanie jazdą** (`DriveController`) — obliczenie zadanej mocy silnika i kąta serwa na podstawie pozycji toru i stanu wzorca.
5. **Zatrzymywanie się przed przeszkodą** (`ObstacleStopper`) — maszynę stanów dla dwuetapowego zatrzymania (aktywne tylko jeśli ultradźwięki są dostępne).
6. **Telemetria** (`Telemetry::update()`, `Telemetry::sendFrame()`) — budowa i wysłanie 56-bajtowej ramki co `telemetryPeriodMs=20`.

Kolejność ta zapewnia, że komendy zdalne mają priorytet (np. natychmiastowe zatrzymanie), a potem następuje przetwarzanie wizji, sterowanie i wysyłanie danych na zewnątrz.

### Podział bibliotek CMake

CMake generuje trzy oddzielne cele dla modułu `nxp_car_v2`:

- `kitty_core` — sama aplikacja, algorytmy i HAL (nie łączy się automatycznie ze sprzętem).
- `kitty_platform` — implementacje platformy (`rt1062`, `sim`) z zaślepkami peryferiów.
- `nxp_car_v2_object` — skończony program dla danej platformy (po połączeniu artefaktów dwóch poprzednich).

---

## Struktura katalogów i tabela najważniejszych plików

```
nxp_car_v2/
├── CMakeLists.txt              # główny skrypt budowania
├── CMakePresets.json           # host, host-debug, rt1062
├── README.md                   # ten plik
├── cmake/
│   └── arm-none-eabi.cmake     # flagi linkera ARM i ścieżka do toolchaina (opcjonalnie w PATH)
├── docs/
│   └── DRIVERS.md              # instrukcja podłączenia MCUXpresso SDK, sterowników peryferiów i linkera
├── include/kitty/
│   ├── Params.hpp             # wszystkie parametry tunowalne (jazda, kamery, wzorzec, menu, telemetria)
│   ├── Telemetry.hpp          # format ramki wersji 2 + mapa komend UART
│   ├── Menu.hpp               # struktura pozycji, labeli, wybór PAGE/+/−/RUN
│   ├── Car.hpp                # interfejs głównego obiektu samochodu
│   ├── algorithms/            # przenośne algorytmy (LineTracker, PatternDetector, CameraFusion, DriveController, ObstacleStopper, Pid)
│   │   ├── LineTracker.hpp
│   │   ├── PatternDetector.hpp
│   │   ├── CameraFusion.hpp
│   │   ├── DriveController.hpp
│   │   ├── ObstacleStopper.hpp
│   │   └── Pid.hpp
│   └── hal/                   # czyste interfejsy sprzętowe (IBoard, IClock, IGpio, IPwm, II2c, IMotor, IServo, IDisplay, ILineCamera, IUltrasonic, IUart)
├── src/
│   ├── app/                   # implementacja aplikacji
│   │   ├── Car.cpp
│   │   ├── Menu.cpp
│   │   └── Telemetry.cpp
│   ├── algorithms/           # implementacje algorytmów (C++)
│   │   ├── LineTracker.cpp
│   │   ├── PatternDetector.cpp
│   │   ├── CameraFusion.cpp
│   │   ├── DriveController.cpp
│   │   ├── ObstacleStopper.cpp
│   │   └── Pid.cpp
│   └── platform/
│       ├── rt1062/           # zaślepki i implementacja dla NXP i.MX RT1062
│       │   ├── Board.hpp/.cpp
│       │   ├── Pins.hpp       # mapa pinów (OLED potwierdzony, reszta TBD)
│       │   ├── Motor.hpp/.cpp
│       │   └── Servo.hpp/.cpp
│       └── sim/              # symulator hostowy
│           └── SimBoard.hpp/.cpp
├── main.cpp                   # punkt wejścia dla RT1062 (utwórz rt1062::Board, Car; init(); loop(proc()))
├── sim/
│   └── sim_main.cpp           # symulacja na komputerze (6 s toru, testy funkcjonalne)
└── tests/                    # testy jednostkowe i integracyjne
    ├── main.cpp               # uruchomienie ctest (27 przypadków, 397 sprawdzeń)
    ├── TestFramework.hpp     # lekki framework do pisania testów
    ├── AlgoTests.cpp         # algorytmy (LineTracker, PatternDetector, CameraFusion, DriveController, ObstacleStopper, Pid)
    ├── AppTests.cpp          # aplikacja (Car boot/start/stop/reset, Menu rendering/debounce, Telemetry layout/commands)
    └── PlatformTests.cpp     # platforma (Motor truth table, Servo mapping, OLED init/flush/text grid, SystemClock)
```

---

## Platforma sprzętowa, pamięć i mapa pinów

### Mikrokontroler

- **Chip:** NXP MIMXRT1062DVJ6B (Cortex-M7 600 MHz)
- **Pamięć RAM:** 1 MB wbudowana
- **Flash:** zewnętrzny W25Q64 8 MB przez FlexSPI
- **Clock źródłowy:** 96 MHz PLL

### Podpięte peryферie (stan na dziś)

| Peryferium     | Moduł        | Pin GPIO                    | Uwagi                              |
|----------------|--------------|----------------------------|------------------------------------|
| OLED SSD1306   | LPI2C1       | SCL: `GPIO_AD_B1_00`       |                                    |
|                |              | SDA: `GPIO_AD_B1_01`       |                                    |
|                |              | —                          | adres: `0x3C`/`0x3D`              |
| Kamera A       | ADC         | CH 0                       | domyślnie poziomiona (Axis=Horizontal) |
| Kamera B       | ADC         | CH 1                       | domyślnie pionowa (Axis=Vertical)   |
| Motor          | GPIO + PWM  | enable: TBD, forward: TBD | mostek H, PWM 20 kHz               |
| Serwo          | PWM         | TBD                        | zakres `1000–2000 µs`, okres `20000 µs` |
| Przyciski      | GPIO        | 4× active-low, pull-up     |                                    |
| LED status     | GPIO        | TBD                        | active-high                        |
| Ultrasonik HC-SR04 (opcjonalny) | TRIG: GPIO→PWM, ECHO: GPIO   | TBD                       |                                    |

**Uwaga:** plik `include/kitty/platform/rt1062/Pins.hpp` oznacza niewykorzystane piny jako `TBD_*`. Po podłączeniu elektroniki należy zaktualizować tę mapę.

---

## Głęboki opis podsystemów i algorytmów

### Śledzenie linii (`LineTracker`)

Każda kamera dostarcza 128 próbek jasności (kanał ADC). `LineTracker` wykonuje:

- **Wyznaczanie progu krawędzi** — używa średniej jasności obecnego kadru (aktualizacji EMA o `brightnessMeanAlpha=0.3`) jako dynamicznego progu; ciemniejsze fragmenty traktowane jako cień linii.
- **Wyszukiwanie środka** — startuje z poprzedniego centrum ±`kSearchOffset=10` próbek, porusza się wzdłuż linii i aktualizuje `position = center − 64`.
- **Filtrowanie pozycji** — wygładzanie EMA z offsetem montażowym `lineOffset[slot]`; cała klatka filtrowana przez EMA (`frameFilterAlpha=0.5`).
- **Zliczanie przejść** — dwa ciemne + dwa jasne (lub odwrotnie) przy prógu `brightnessMean × crossingsBrightnessMultiplier`, z pominięciem fragmentów poniżej `crossingsCut`.

Wyniki: floats `position`, `filteredPosition`; uint32 `brightness`; uint8 `crossings`, `valid` (0=brak krawędzi, 1=znaleziono tor).

### Detekcja wzorca (`PatternDetector`)

Działa na pełnym 128-elementowym szeregu próbek jasności:

- **Szablon 128 px** — zdefiniowany w `Params::defaultTemplate()`; może być zastąpiony po kalibracji pod nową montażem kamery.
- **Wygładzanie** — średnia ważona `[1,5,1]/7` dla redukcji szumów przed obliczeniem korelacji.
- **Korelacja Pearsona** — normalizowana (0..1); odrzucenie płaskich sygnałów (`kMinNorm`).
- **Warunki aktywowania**: `correlation > patternCorrelationThreshold=0.58` oraz `crossings >= patternMinCrossings=5` (domyślnie) po wygaśnięciu blokady startowej `patternDetectTimeoutMs=1500`.
- **Wyzwalanie zboczem** — każde zdarzenie detekowane tylko na rosnącym/spadającym zboczu sygnału (unikanie „rzędowych" alarmów).

Możliwość obniżenia wymagań: mniejsza wartość `patternMinCrossings` w menu lub ostry hơn szablon wzorca.

### Fuzja kamer (`CameraFusion`)

Logika łączenia dwóch niezależnych śledzi:

- **Preferowana kamera pozioma** — jeśli dostępna i `cameraAxis[0]=Horizontal`, używa jej jako głównej; inaczej spada na drugą, pod warunkiem że ma włączoną kamery.
- **Próbkowanie per oś** — każda oś posiada własne flagi `valid` oraz najnowsze pozycje; zdarzenia wzorca zbierane z obu kamer (logica OR).

### Sterowanie jazdą i dwuetapowe zatrzymanie (`DriveController`, `ObstacleStopper`)

**`DriveController`**:
- **Zadana moc silnika** — gdy brak krawędzi toru: `throttle = 0`; gdy wzorzek aktywny lub nieaktywna funkcja stopu: przejście do `ObstacleStopper`.
- **Kąt serwa** — przy traceniu linii: `steering = clamp(-(position/servoDivider)*steeringGain + steeringTrim, -1, 1)`; zerowy skręt bez toru lub gdy wzorzek aktywny.
- **Zwalnianie w zakrętach** — współczynnik kątów `cornerFactor = clamp(1 - |position|*cornerSpeedGain, minCornerFactor, 1)`, moc gazu = `cornerFactor × targetThrottle` z rampą `throttleRampPerSec=2.0 [sec]`; dt między iteracjami jest doklejany do `[0..0.1 s]`.
- **Wspomaganie zakrętów** — dodatek `position*cornerSpeedGain=0.012` obniża prędkość proporcjonalnie odchyłce.

**`ObstacleStopper`**:
- **Maszyna stanów:** `Inactive → Slowing → Creeping → Stopped`.
- **Aktywacja** — tylko z `Inactive`; po aktywnym wzorcu (lub zawsze, jeśli stopper był włączony).
- **Slowing**: czeka `slowdownMs=800`, chyba że echo ≤ `stopDistanceMm=150` → przechodzi do `Stopped`.
- **Creeping**: powrót z pełzania do zatrzymania po echo ≤ `stopDistanceMm` lub upływie `creepTimeoutMs=3000`; działa również bez czujnika (timeout).
- **Zatrzymanie natychmiastowe** — wejście do `Stopped` ustawia `throttle=0` od razu.

> **Uwaga:** parametr `slowDownDistanceMm` w tym momencie istnieje tylko jako deklaracja w Params i nie jest używany przez stopper (jest to zamienna nazwa dla `stopDistanceMm`). Poza tym `stopDistanceMm` może być dostosowany do geometry toru.

### Regulator `Pid`

Prosty regulator dyskretny z anty-windup:

- Proporcjonalny człon od pomiaru (np. prędkości, jeśli byłaby dostępna).
- Integralnie członek kumuluje błąd i jest klatowany przez `outputLimit`.
- Derewatywny człon różnica pomiarew na bieżącym i poprzednim pomiarze.
- Wyjście klatowane ±limit; metoda `reset()` zeruje licznik integralny.

Obecnie nieużywany w pętli jazdy (brak enkodera), ale gotowy do implementacji sterowania prędkością przy dodaniu czujnika.

### Silnik, serwo i wyświetlacz OLED

**`BrushedMotor`**:
- Wejście ±1: dodatnie → PWM na pinie `forward`, 0 na `backward`; ujemne → odwrotnie.
- Tryb hamowania (brake): oba duty 1.0; zneutralizowany: oba duty 0, enable low.

**`Servo`**:
- Mapa impulsów: zakres `1000–2000 µs` w okresie `20000 µs`; funkcja wygładzania nieprzerwanie między zmianami pozycji.

**`OledI2c`** (SSD1306 128×64 na LPI2C1):
- Pełna sekwencja inicjalizacji (kontrast, rozmiar czcionki 5×7, 6×8 cell).
- Bufor tekstu: obsługa 21×8 znaków z wrap/newline; kursor jest klatowany do 31,7.
- Bufor obrazu: 1024 bajtów; wysyłanie po stronie przez `II2c`.

---

## HAL, platforma RT1062 i symulator

### Interfejsy HAL

Pojedynczy plik nagłówka `include/kitty/hal/I*.hpp` definiuje kontrakty sprzętowe:

- `IBoard` — główny interfejs tworzący peryferia.
- `IClock`, `IGpio`, `IPwm`, `II2c`, `IDisplay`.
- `IMotor`, `IServo` — sterowanie napędem i serwem.
- `IDisplay` — obsługa wyświetlacza OLED.
- `ILineCamera` — pobieranie kadru z kamery liniowej.
- `IUltrasonic` — akwizycja danych czujnika ultradźwiękowego.
- `IUart` — odbieranie/wysyłanie UART.

### Platforma RT1062

Plik nagłówka `include/kitty/platform/rt1062/Board.hpp` tworzy wszystkie peryferia i obiektu czasu. Kod źródłowy w `src/platform/rt1062/Board.cpp` jest zaślepką — nie korzysta z żadnych rejestrów; logika sprzętu jest delegowana do stubbów: `SystemClock`, `Gpio`, `Pwm`, `Uart`, `Lpi2c`, `LineScanCamera`, `Ultrasonic`, `Motor`, `Servo`, `OledI2c`.

### Symulator hostowy

`SimBoard` w katalogu `src/platform/sim/` udaje wszystkie peryferia, generując wymyslane wartości: symulowane klatki kamery z wbudowaną linią i wzorkiem, serwo PWM, czujnik ultradźwiękowy z symulowanym odgłos.

---

## Centralna konfiguracja parametrów (`Params`)

Plik `include/kitty/Params.hpp` zawiera wszystkie tunowalne parametry, podzielone na logiczne grupy:

### Parametry jazdy
- `targetThrottle=0.60` — zadana moc silnika na prostych.
- `creepThrottle=0.25` — moc w trybie pełzania (zaciszenie).
- `cornerSpeedGain=0.012` — wspomaganie zakrętów.
- `minCornerFactor=0.55` — dolna granica mocy gazu w zakręcie.
- `throttleRampPerSec=2.0` — rampa przy zmianie zadanej mocy.

### Parametry serwa
- `servoDivider=19.0` — skok na skrętu (kształt: `angle/servoDivider`).
- `steeringGain=1.0` — wzmacniacz kąta.
- `steeringTrim=0.0` — korekta statyczna (np. luz serwomechanizmu).

### Parametry kamery i linii
- `lineFilterAlpha=0.7` — współczynnik EMA pozycji.
- `lineOffset={1.7, 0.0}` — offset montażowy dla slotu [A,B].
- `brightnessMeanAlpha=0.3` — EMA średniej jasności dla progu krawędzi.
- `frameFilterAlpha=0.5` — wygładzanie całego kadru.
- `crossingsBrightnessMultiplier=1.0` — skalowanie progu przejść przez średnią jasność.
- `crossingsCut=0` — odcięcie minimalna liczba przejść (jeśli ustawione, pomija fragmenty).

### Parametry wzorca
- `patternCorrelationThreshold=0.58` — minimalna korelacja Pearsona.
- `patternDetectTimeoutMs=1500` — blokada startowa po zasilaniu.
- `patternMinCrossings=5` — minimalna liczba przejść przy aktywacji (można obniżyć w menu).
- `patternStopEnabled=true` — czy wzorzek ma uruchamiać sekwencję zatrzymania.

### Parametry zatrzymania
- `slowDownDistanceMm=???` — obecnie nieużywany, zastąpiony przez `stopDistanceMm`.
- `stopDistanceMm=150` — dystans do przeszkody, po którym auto zmienia się na pełzanie/zatrzymanie.
- `slowdownMs=800` — czas na zwolnienie przed pełzaniem (bez czekania na czujnik).
- `creepTimeoutMs=3000` — maksymalny czas trwania próby zatrzymania w trybie pełzania.

### Parametry kamer i telemetrii
- `cameraAxis={Horizontal, Vertical}` — orientacja montażu (A/B).
- `cameraEnabled={true, true}` — czy kamery są aktywne.
- `telemetryPeriodMs=20` — częstotliwość wysyłania ramki.
- `uartEnabled=true`, `telemetryEnabled=true` — włączanie UART i telemetrii.

Wszystkie parametry można zmieniać: w menu (21 pozycje), przez komendy UART lub załadować wartości z zewnętrznej konfiguracji.

---

## Menu pokładowe na wyświetlaczu OLED (`Menu`)

Wyświetlacz OLED ma 21 linii tekstu, podzielonych na 7 podziałek:

- Linie `0..n/2` — separator / tytuł;
- Linia `n/2 + 1` — aktualnie wybrana pozycja (label);
- Linia `n/2 + 2..4` — wartość parametru i przełącznik ON/OFF;
- Linia `7` — przyciski `PAGE`, `+`, `-`, `RUN`.

**21 pozycji menu w kolejności**:

| Id | Label                  | Typ         | Zakres / domyślnie       | Funkcja                                    |
|----|------------------------|-------------|---------------------------|--------------------------------------------|
| 0  | Target throttle        | float       | `0.0..1.0` (0.60)        | zadana moc silnika                         |
| 1  | Creep throttle         | float       | `0.0..0.5` (0.25)        | pełzanie po wzorcu lub bez czujnika        |
| 2  | Corner speed gain      | float       | `0.001..0.05` (0.012)    | wspomaganie zakrętów                      |
| 3  | Min corner factor      | float       | `0.3..0.9` (0.55)        | dolna granica gazu w zakręcie              |
| 4  | Throttle ramp          | float       | `1.0..10.0 [sec⁻¹]` (2.0)| rampa zmiany zadanej mocy                  |
| 5  | Servo divider          | float       | `10..30` (19)            | podział na skrętu (kształt: `angle/d`)     |
| 6  | Steering trim          | float       | `-1.0..+1.0` (0.0)       | statyczna korekta serwomechanizmu          |
| 7  | Steering gain          | float       | `0.5..2.0` (1.0)         | wzmacniacz skrętu                          |
| 8  | Line filter alpha      | float       | `0.4..0.9` (0.7)         | EMA pozycji linii                          |
| 9  | Brightness mean a      | float       | `0.1..0.6` (0.3)         | EMA średniej jasności dla progu krawędzi   |
| 10 | Frame filter alpha     | float       | `0.3..0.8` (0.5)         | wygładzanie całego kadru                   |
| 11 | Crossing mult          | float       | `0.5..2.0` (1.0)         | skalowanie progu przejść                   |
| 12 | Crossings cut          | float       | `0.0..3.0` (0.0)         | odcięcie minimalna liczba przejść          |
| 13 | Pattern corr threshold | float       | `0.40..0.70` (0.58)     | progu korelacji wzorca                     |
| 14 | Pattern timeout ms     | uint16      | `100..5000` (1500)       | blokada startowa wzorca                    |
| 15 | Pattern min crosses    | uint8       | `2..10` (5)              | minimalna liczba przejść przy aktywacji    |
| 16 | Pattern stop           | Bool        |                          | włączanie sekwencji zatrzymania po wzorcu  |
| 17 | Slowdown ms            | uint16      | `200..2000` (800)       | czas na zwolnienie przed pełzaniem         |
| 18 | Creep timeout ms       | uint16      | `500..10000` (3000)     | limit czasu przy pełzaniu                  |
| 19 | Stop distance mm       | uint16      | `50..500` (150)         | dystans do przeszkody                      |
| 20 | Telemetry period ms    | uint16      | `10..100` (20)          | częstotliwość wysyłania ramki              |

**Przyciski**:
- `PAGE` — przełącz pozycji w górę/dół.
- `+` / `-` — zwiększaj lub zmniejszaj wartość (float ±0.05, uint ±1).
- `RUN` — aktywuje parametry i wyłącza tryb edycji menu (w symulatorze można startować jazdę).

Debouncing: 150 ms; po odczycie zmienia wartości w obiekcie `Params` od razu.

---

## Telemetria binarna i zdalne sterowanie przez UART

UART pracuje na 921600 bps (8N1). Odbiera się pojedyncze bajty jako komendy, wysyła się ramki telemetryczne wersja 2 co `telemetryPeriodMs`.

### Ramka telemetryczna wersji 2 (56 bajtów)

Lity-endian, upakowany layout:

| Offset | Typ           | Znaczenie                                                |
|--------|---------------|----------------------------------------------------------|
| 0      | uint8[2]      | sync `0xAA 0x55`                                         |
| 2      | uint8         | version = 2                                              |
| 3      | uint8         | flags: bit0 running, bit1 pattern active, bit2 full stop |
| 4      | uint32        | timestamp (msec od startu)                               |
| 8      | float         | camera A position                                        |
| 12     | float         | camera A filteredPosition                                 |
| 16     | float         | camera A correlation                                     |
| 20     | uint32        | camera A brightness                                      |
| 24     | uint8         | camera A crossings                                       |
| 25     | uint8         | camera A valid (0/1)                                     |
| 26     | float         | camera B position                                        |
| 30     | float         | camera B filteredPosition                                 |
| 34     | float         | camera B correlation                                     |
| 38     | uint32        | camera B brightness                                      |
| 42     | uint8         | camera B crossings                                       |
| 43     | uint8         | camera B valid (0/1)                                     |
| 44     | float         | throttle                                                  |
| 48     | float         | steering                                                  |
| 52     | uint16        | distance mm (`0xFFFF` = brak echa)                       |
| 54     | uint8         | stopStage: 0=Inactive, 1=Slowing, 2=Creeping, 3=Stopped  |

Zarządzanie przez `Telemetry::sendFrame()`; odbiór i analiza przez `Telemetry::handleCommand()`.

### Komendy jednobajtowe

| Bajt | Funkcja                                      |
|------|-----------------------------------------------|
| `r`  | start (set running flag)                     |
| `s`  | stop                                          |
| `x`  | reset params/menu                            |
| `+`  | targetThrottle += 0.05                       |
| `-`  | targetThrottle -= 0.05                       |
| `e`  | servoDivider += 0.5                          |
| `f`  | servoDivider -= 0.5                          |
| `g`  | steeringTrim += 0.05                         |
| `h`  | steeringTrim -= 0.05                         |
| `k`  | lineFilterAlpha += 0.05                      |
| `l`  | lineFilterAlpha -= 0.05                      |
| `a`  | cornerSpeedGain += 0.002                     |
| `b`  | cornerSpeedGain -= 0.002                     |
| `9`  | patternCorrelationThreshold += 0.01          |
| `0`  | patternCorrelationThreshold -= 0.01          |
| `!`  | crossingsBrightnessMultiplier += 0.05        |
| `@`  | crossingsBrightnessMultiplier -= 0.05        |
| `t`  | toggle telemetry                             |

Komendy zmieniają `Params` i mają natychmiastowy efekt na symulatorze (oraz na prawdziwej płytce po implementacji UART).

---

## Budowanie, symulator i cross-kompilacja RT1062

### VS Code (CMake Tools) i presety

Otwórz bezpośrednio folder `nxp_car_v2/`, nie katalogu głównego repozytorium:

- **`host` / `host-debug`**: Native kompilacja w GCC (MinGW lub MSVC), Makefiles; wyniki w `build/host` lub `build/host-debug`.
- **`rt1062`**: Cross-kompilacja dla ARM; obiektowe biblioteki (`kitty_core`, `kitty_platform`) oraz opcjonalny łączony program jeśli `KITTY_LINK_FIRMWARE=ON`. Toolchain: `arm-none-eabi-g++` z PATH (np. `C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.3.1\bin`) lub alternatywna ścieżka w [cmake/arm-none-eabi.cmake](cmake/arm-none-eabi.cmake).

Fallback: jeśli nie masz toolchaina ARM, buduje się tylko na hostzie (`nxp_car_sim` + `kitty_tests`).

### Build hosta, symulator i ręczne polecenia

PowerShell używa `;` jako separatora łańcucha poleceń (nie `&&`). Przykłady:

```powershell
cd nxp_car_v2
cmake --preset host
cmake --build --preset host
ctest --preset host

.\build\host\nxp_car_sim.exe
.\build\host\kitty_tests.exe
```

### Cross-kompilacja na RT1062

Dla prawdziwej płytki:

```powershell
cd nxp_car_v2
cmake --preset rt1062
$KITTY_LINK_FIRMWARE="ON"  # opcjonalne, tylko łączenie artefaktów; domyślnie tylko biblioteki obiektowe
cmake --build --preset rt1062
```

Artefakty: `kitty_core.a`, `kitty_platform.a` (i ewentualnie `nxp_car_v2_object.elf` przy łączeniu). Linkowanie na RT1062 wymaga plików startup, tablicy wektorów i konfiguracji FlexSPI do W25Q64 — są one poza repozytorium, a ich dodanie opisano w [docs/DRIVERS.md](docs/DRIVERS.md).

---

## Testy jednostkowe (host)

Testy znajdują się w `tests/` i uruchamiają polecenie `ctest`. Wyniki: 27 przypadków (`TEST_CASE`), 397 wewnętrznych sprawdzeń, zero niepowodzeń.

**Kategorie testów**:
- **Algorytmy** — `LineTracker`, `PatternDetector`, `CameraFusion`, `DriveController`, `ObstacleStopper`, `Pid`.
- **Aplikacja** — start/stop/reset `Car`, renderowanie i debouncing menu, układ ramki telemetrii + komendy.
- **Platforma** — truth table silnika, mapowanie serwa, inicjalizacja OLED + bufor tekstu/grafiki, symulowany `SystemClock`.

Przykładowy wynik na konsoli:
```text
Test project kitty_tests
Start   1/27 test cases (AlgoTests)     OK: 39 checks
Start   2/27 test cases (AppTests)      OK: 10 checks
...
Start   27/27 test cases (PlatformTests) OK: 397 checks
100% passed.
```

---

## Co jest gotowe, a co jest zaślepione

**Gotowe i pełne funkcjonalnie**:
- Wszystkie algorytmy: śledzenie linii, detekcja wzorca, fuzja kamer, sterowanie jazdą, dwuetapowe zatrzymanie, PID.
- Aplikacja: `Car`, `Menu`, `Telemetry`.
- HAL i platforma symulatora `SimBoard`.
- Sterownik OLED SSD1306 na I2C (inicjalizacja, czcionka 5×7, bufor tekstu i obrazu).
- Logika silnika, serwa, mostek H; UART odbiera komendy (symulowane w hostie).

**Zaślepione**:
- Peryferia RT1062: `SystemClock`, `Gpio`, `Pwm`, `Uart`, `Lpi2c`, `LineScanCamera`, `Ultrasonic`, `Motor`, `Servo`.
- Budowa `Board::init()`; hooki inicjalizacji rejestram i pinów.

**Brakujące elementy sprzętowe**:
- Pliki startup wektora dla RT1062, tablica wektorów przerwań, konfiguracja FlexSPI do W25Q64 oraz skrypt linkera — te pliki pochodzą ze środowiska MCUXpresso i nie są w repozytorium.

Kompletna procedura integracji SDK, podpięcie sterowników peryferiów i utworzenie pliku ELF na RT1062 znajduje się w [docs/DRIVERS.md](docs/DRIVERS.md).

---

## Strojenie i pierwsze uruchomienie

1. **Sprawdź domyślne parametry** — `include/kitty/Params.hpp` zawiera wartości fabryczne; jeśli chcesz od razu inaczej, zmień tam lub przez menu/UART.
2. **Uruchom symulator** — `cmake --preset host && cmake --build --preset host && .\build\host\nxp_car_sim.exe`. Zobacz 6-sekundową jazdę: prosty → sinusowy slalom ±14 px → wzorzek → przeszkoda, na OLED widoczne menu i dane telemetryczne.
3. **Sprawdź testy** — `ctest --preset host` zapewnia poprawność algorytmów bez sprzętu.
4. **Przygotuj płytę RT1062** — czytaj [docs/DRIVERS.md](docs/DRIVERS.md) i podłącz SDK; po dodaniu plików linkera uruchom cross-build `rt1062` (opcjonalnie z łączeniem artefaktów).
5. **Weryfikacja montażu kamer** — na prawdziwej płytce `Params::cameraAxis` wymaga kalibracji pod kątem obrót i odległość kamery; tak samo `lineOffset[slot]` i `servoDivider` może wymagać małej korekty.
6. **Ponowne zapisywanie wzorca** — wbudowany szablon ma 4 przejścia, ale menu ustala `patternMinCrossings=5`; jeśli chcesz korzystać z domyślnego, obniż przez menu pozycję „Pattern min crosses" do 4 albo zaprojektuj ostry szablon wzorca.

---

## Znane niuanse, usterki i dług techniczny

- **Zaślepki RT1062** — nie ma jeszcze plików `startup/`, wektorów i linkera; wszystkie zaślepki kompilują się jako biblioteki obiektowe, ale brak jest gotowego ELF dla RT1062.
- **Brak kodu producenta** — cała warstwa sprzętu to własne implikacje HAL, nie używa żadnych plików generowanych przez Config Tools ani SDK NXP.
- **Wzorzec 4 vs 5 przejść** — domyślny szablon ma 4 przejścia, menu ustawia `patternMinCrossings=5`; jeśli chcesz korzystać z 4 jak w staroście, zmień przez menu albo dodaj własny szablon.
- **Telemetria v2** — zewnętrzne narzędzia do wyświetlania danych muszą przycisnąć 56-bajtową ramkę; stary format MKV nie jest tutaj używany.

---

## Kierunki dalszego rozwoju

- Implementacja peryferiów RT1062 zgodnie z [docs/DRIVERS.md](docs/DRIVERS.md) (startupy, wektory, FlexSPI).
- Dodanie pliku linkera i skryptu generowania ELF dla NXP RT1062.
- Kalibracja montażu kamer (`cameraAxis`, `lineOffset`) i doboru `servoDivider` na prawdziwej płytce.
- Rozwój PID: implementacja sterowania prędkością przy użyciu ewentualnego enkodera lub innej metody pomiaru.
- Możliwość ładowania zewnętrznych szablonów wzorca przez UART lub SD kartę.

---

*Ostatnia zmiana:* ręczna, brak commita — README i pliki C++ są modyfikowane; `.gitignore` i `CMakePresets.json` nie są jeszcze za-commitowane; katalog `build/` został usunięty po ostatnim hostowym kompilowaniu.
