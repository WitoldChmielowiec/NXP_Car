# ==============================================================================
# Plik: targets/MKV/drivers/drivers.cmake
# Opis: Automatycznie zbiera i kompiluje sterowniki NXP MCUXpresso SDK (`fsl_*.c`).
#
# W prostych słowach:
# Ten plik znajduje wszystkie gotowe sterowniki producenta NXP leżące w katalogu
# `drivers/` (obsługa UART, ADC, I2C, PWM, DMA, GPIO itp.) i kompiluje je jako
# jedną bibliotekę `drivers` z wyciszonymi ostrzeżeniami (`-w`), żeby nie mieszały
# się z ostrzeżeniami z naszego własnego kodu.
# ==============================================================================

# Wyszukuje rekursywnie wszystkie pliki `.c` z biblioteki NXP SDK.
file(GLOB_RECURSE SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/*.c
)

# Wyciszenie ostrzeżeń kompilatora dla zewnętrznego kodu SDK.
foreach(file ${SOURCES})
    set_source_files_properties(${file} PROPERTIES COMPILE_FLAGS "-w")
endforeach(file)

add_library(drivers STATIC ${SOURCES})
target_include_directories(drivers PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(drivers CMSIS)