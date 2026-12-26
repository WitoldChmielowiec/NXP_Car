# ==============================================================================
# Plik: halina/command_terminal/CMakeLists.txt
# Opis: Definicja biblioteki `command_terminal` (obecnie wyłączona w `halina/CMakeLists.txt`).
#
# W prostych słowach:
# Opisuje małą bibliotekę starego terminala komend tekstowych (parser argumentów
# i bufor cykliczny). Obecnie nie jest dołączana do głównego firmware'u.
# ==============================================================================

set(NAME command_terminal)

add_library(${NAME} STATIC
    Command.h
        argumets_parser.cpp
    command_manager.h
    cyclicBuffer.hpp
)

target_include_directories(${NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})