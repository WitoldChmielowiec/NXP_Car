# ==============================================================================
# Plik: targets/MKV/CMSIS/CMSIS.cmake
# Opis: Definicja biblioteki `CMSIS` z nagłówkami rdzenia ARM i kodem systemowym MKV58F24.
#
# W prostych słowach:
# Dostarcza oficjalne definicje rejestrów mikrokontrolera od ARM i NXP, żeby kod
# mógł odwoływać się do nich po nazwach (np. `PIT`, `FTM3`, `UART0`) zamiast po
# surowych adresach w pamięci.
# ==============================================================================

add_library(CMSIS STATIC ${CMAKE_CURRENT_LIST_DIR}/system_MKV58F24.c)
target_include_directories(CMSIS PUBLIC ${CMAKE_CURRENT_LIST_DIR})

# Uwaga: ta linia nadpisuje (nie dopisuje!) zmienną `CMAKE_CXX_FLAGS` w bieżącym
# zakresie, aby wyciszyć ostrzeżenia o słowie kluczowym `register` w starszych
# nagłówkach CMSIS pod C++20 (efektem ubocznym jest utrata wcześniejszych flag
# globalnych w tym zakresie — patrz główny `CMakeLists.txt`).
set(CMAKE_CXX_FLAGS "-Wno-register")