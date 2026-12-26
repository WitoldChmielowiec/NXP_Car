# ==============================================================================
# Plik: targets/MKV/toolchain.cmake
# Opis: Konfiguracja cross-kompilatora GNU Arm Embedded (`arm-none-eabi-*`).
#
# W prostych słowach:
# Zwykły kompilator na laptopie tworzy programy dla procesora PC (x86/x64), które
# nie zadziałają na mikrokontrolerze w samochodzie. Ten plik wskazuje CMake'owi,
# żeby zamiast tego użył specjalnych narzędzi `arm-none-eabi-*` (kompilator,
# linker, konwerter do plików HEX/ELF oraz narzędzie `size` do sprawdzania pamięci).
# ==============================================================================

# Tryb testowego kompilowania CMake jako biblioteki statycznej — wymagane przy
# cross-kompilacji bare-metal, bo bez skryptu linkera nie da się zlinkować pliku `.exe`.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Docelowy system: brak systemu operacyjnego (`Generic`) i architektura ARM.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# Ścieżki / nazwy narzędzi pakietu GNU Arm Embedded Toolchain (szukane w zmiennej PATH).
set(CMAKE_ASM_COMPILER "arm-none-eabi-gcc" CACHE STRING "Assembler selected" FORCE)
set(CMAKE_C_COMPILER "arm-none-eabi-gcc" CACHE STRING "C Compiler selected" FORCE)
set(CMAKE_CXX_COMPILER "arm-none-eabi-g++" CACHE STRING "C++ Compiler selected" FORCE)
set(CMAKE_LINKER "arm-none-eabi-ld" CACHE STRING "Linker selected" FORCE)
SET(CMAKE_RANLIB "arm-none-eabi-gcc-ranlib" CACHE STRING "Ranlib selected" FORCE)
set(CMAKE_AR "arm-none-eabi-gcc-ar" CACHE STRING "Archiver selected" FORCE)
set(CMAKE_NM "arm-none-eabi-gcc-nm" CACHE STRING "NM selected" FORCE)
set(CMAKE_GCOV "arm-none-eabi-gcov" CACHE STRING "gcov selected" FORCE)
set(CMAKE_OBJCOPY "arm-none-eabi-objcopy" CACHE STRING "objcopy selected" FORCE)
set(CMAKE_OBJDUMP "arm-none-eabi-objdump" CACHE STRING "objdump selected" FORCE)
set(CMAKE_MAKE_PROGRAM "make" CACHE STRING "make selected" FORCE)
set(CMAKE_GCC_SIZE "arm-none-eabi-size" CACHE STRING "size selected" FORCE)
set(CC "arm-none-eabi-gcc")
set(CXX "arm-none-eabi-g++")

# Format wyjściowy plików wykonywalnych.
set(CMAKE_EXECUTABLE_FORMAT ELF)

# Narzędzie do automatycznego formatowania kodu źródłowego.
set(CLANG_FORMAT "clang-format")

message(STATUS "Using C compiler from ${CMAKE_C_COMPILER}")
message(STATUS "Using C++ compiler from ${CMAKE_CXX_COMPILER}")