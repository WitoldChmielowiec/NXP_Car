# ==============================================================================
# Plik: targets/MKV/target.cmake
# Opis: Główna definicja celu kompilacji `MKV` (firmware dla MKV58F1M0VLQ24).
#
# W prostych słowach:
# Ten plik to „przepis na złożenie gotowego programu do wgrania na samochód”.
# Mówi CMake'owi, dla jakiego dokładnie procesora kompilujemy kod (Cortex-M7),
# jakie podfoldery z bibliotekami dołączyć, jakich flag użyć dla C/C++, gdzie
# znajduje się mapa pamięci (skrypt linkera) oraz jak na końcu wygenerować pliki
# wynikowe `MKV.elf` i `MKV.hex` gotowe do wgrania przez programator ST-Link.
# ==============================================================================

# Nazwa pliku wykonywalnego i głównego celu CMake.
set(NAME MKV)

# Identyfikator układu dla skryptów flashowania (np. J-Link) i makra preprocesora
# wymagane przez nagłówki NXP MCUXpresso SDK (tryb bare-metal, bez RTOS).
set(DEVICE "CPU_MKV58F1xxx4")
add_compile_definitions(	CPU_MKV58F1M0VLQ24 
							CPU_MKV58F1M0VLQ24_cm7
							CPU_MKV58F1xxx4
							FSL_RTOS_BM
							SDK_OS_BAREMETAL
						)

# Dołączenie definicji wszystkich modułów (bibliotek statycznych) składających się na firmware.
include(${CMAKE_CURRENT_LIST_DIR}/board/board.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/CMSIS/CMSIS.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/debug_module/debug_module.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/drivers.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/NXP_hal/NXP_hal.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/algorithms/algorithms.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/application/application.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/toolchain.cmake)

# Główny plik wejściowy oraz pliki wsparcia środowiska C++/semihostingu.
# `commandManager.cpp` jest zakomentowany (zastąpiony komendami jednobajtowymi w UART0).
set(SOURCES ${CMAKE_CURRENT_LIST_DIR}/source/cpp_config.cpp
			# ${CMAKE_CURRENT_LIST_DIR}/source/commandManager.cpp
			${CMAKE_CURRENT_LIST_DIR}/source/main.cpp
			${CMAKE_CURRENT_LIST_DIR}/source/semihost_hardfault.c)

# Utworzenie docelowego pliku wykonywalnego firmware'u i dodanie katalogu `source/` do include paths.
add_executable(${NAME} ${SOURCES})
include_directories(${CMAKE_CURRENT_LIST_DIR}/source)

# Flagi ostrzeżeń, optymalizacji rozmiaru kodu oraz architektury rdzenia ARM Cortex-M7.
# Uwaga: `ARMFLOAT` (sprzętowe FPU) jest obecnie zakomentowane — kod używa programowego float.
set (CWARN "-Wall -Wstrict-prototypes -Wextra ")
set (CXXWARN "-Wall -Wextra")
set (CTUNING "-fomit-frame-pointer -ffunction-sections -fdata-sections")
#set (ARMFLOAT "-mfloat-abi=hard -mfpu=fpv4-sp-d16")
set (CMCU "-mcpu=cortex-m7 -mthumb")

# Standard języka: C11 (GNU) oraz C++20 (GNU, bez wyjątków i RTTI — oszczędność Flash/RAM w embedded).
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu11 ${CWARN} ${CTUNING} ${CMCU} ${RANDOM_DEFS}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=gnu++2a -fconcepts -fno-exceptions -fno-rtti ${CXXWARN} ${CMCU} ${RANDOM_DEFS}")
# Wyciszenie ostrzeżeń w wygenerowanym pliku `cpp_config.cpp` (Code Red / NXP).
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/source/cpp_config.cpp PROPERTIES COMPILE_FLAGS "-w")

# Skrypt linkera definiujący rozmieszczenie kodu i danych w pamięci Flash/SRAM oraz flagi linkowania:
# - `--gc-sections` usuwa nieużywane funkcje i dane,
# - `nano.specs` / `nosys.specs` wybierają lekką bibliotekę standardową newlib-nano,
# - `-flto` włącza optymalizację podczas linkowania (Link-Time Optimization).
set(PLATFORM_LINKER_SCRIPT ${CMAKE_CURRENT_LIST_DIR}/MKV58F1M0xxx24.ld)
set_target_properties(${NAME} PROPERTIES LINK_FLAGS "-T ${PLATFORM_LINKER_SCRIPT} ${ARMFLOAT} -flto -Wl,--gc-sections -specs=nano.specs -specs=nosys.specs -flto -lc")

# Połączenie wszystkich bibliotek statycznych w jeden firmware.
target_link_libraries(${NAME} halina board CMSIS debug_module drivers NXP_hal application)


# Krok post-build: automatyczne wygenerowanie `MKV.hex` (Intel HEX) i `MKV.elf` po udanej kompilacji.
# W prostych słowach: przerabia surowy wynik kompilatora na pliki, które rozumieją programatory.
add_custom_command(TARGET ${NAME}
        POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -v -O ihex "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${NAME}" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${NAME}.hex"
        COMMAND ${CMAKE_OBJCOPY} "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${NAME}" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${NAME}.elf")

# Rejestracja celu pomocniczego `MKV.flash_stlink` do wgrywania firmware'u przez OpenOCD i ST-Link.
target_stlink_flash(${NAME})