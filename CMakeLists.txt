# ==============================================================================
# @purpose   NXP_CUP 2021 KnightRider::Kitty
# @brief     Główny skrypt CMake definiujący proces budowania firmware'u NXP_CUP.
#
# W prostych słowach:
# To jest „główny plan budowy” całego repozytorium. Kiedy uruchamiasz `cmake`,
# właśnie ten plik jest czytany jako pierwszy — wybiera docelową platformę (`MKV`),
# ustawia katalogi na pliki wynikowe, ładuje narzędzia pomocnicze oraz konfigurację
# kompilatora i na końcu dołącza bibliotekę abstrakcji `halina`.
# ==============================================================================
cmake_minimum_required(VERSION 3.24)

##################################################################################
# Platform definitions (Wybór platformy docelowej)
##################################################################################
# Dostępne w historii platformy:
# KLZ (usunięta z repozytorium)
# MKV (aktywny firmware na MKV58F1M0VLQ24)
# x86 (szkielet testów jednostkowych GoogleTest)
set(TARGET MKV)
# Uwaga: fallback nadal wskazuje na usunięty katalog `targets/KLZ`.
if(NOT TARGET)
	set(TARGET KLZ)
endif()
set(PLATFORM_PATH ${CMAKE_CURRENT_SOURCE_DIR}/targets/${TARGET})
if(NOT EXISTS ${PLATFORM_PATH})
  message(FATAL_ERROR "Target platform ${TARGET} does not exist")
endif()
message(STATUS "Target platform ${TARGET}")

##################################################################################
# Paths definitions (Katalogi wyjściowe na biblioteki, binaria i raporty)
##################################################################################
set(OUTPUT_PATH ${CMAKE_CURRENT_BINARY_DIR}/build/${TARGET})
set(REPORTS_PATH ${OUTPUT_PATH}/reports)
file(MAKE_DIRECTORY ${OUTPUT_PATH})

##################################################################################
# Global definitions (Wspólne ustawienia CMake)
##################################################################################
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${OUTPUT_PATH}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${OUTPUT_PATH}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_PATH}/bin)

##################################################################################
# Includes (Dołączenie makr, definicji targetu, formatowania i toolchaina)
##################################################################################
include(functions.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/targets/${TARGET}/target.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/code_formatting.cmake)
include(${PLATFORM_PATH}/toolchain.cmake)


##################################################################################
# Supports functions (Uruchomienie konfiguracji clang-format)
##################################################################################
formatting_support()

##################################################################################
# Build definitions (Domyślny typ budowania: Release)
##################################################################################
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

##################################################################################
# Project definition (Deklaracja projektu CMake)
##################################################################################
project(NXP_CUP C CXX ASM)

##################################################################################
# Additional linker / compiler / subirectories
# Flagi optymalizacji i podkatalogi.
# Uwaga: poniższe flagi (`-Ofast -g0 -DNDEBUG -flto`) są wymuszane globalnie
# niezależnie od wartości `CMAKE_BUILD_TYPE` (nawet w trybie Debug).
##################################################################################
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Ofast -g0 -DNDEBUG -flto -DLOG_LEVEL=LOG_LEVEL_ALL")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Ofast -g0 -DNDEBUG -flto -DLOG_LEVEL=LOG_LEVEL_ALL")
add_subdirectory(halina)