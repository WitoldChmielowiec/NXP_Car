# ==============================================================================
# Plik: targets/MKV/algorithms/algorithms.cmake
# Opis: Definicja statycznej biblioteki `algorithms` (kamera, dyferencjał, PID).
#
# W prostych słowach:
# Pakuje w jedną bibliotekę „mózg” samochodu — trzy pliki decydujące o tym, gdzie
# jest linia na torze, jak szybko mają się kręcić koła w zakrętach i jak utrzymywać
# zadaną prędkość lub odległość przed przeszkodą.
# ==============================================================================

add_library(algorithms STATIC   ${CMAKE_CURRENT_LIST_DIR}/camera.cpp 
                                ${CMAKE_CURRENT_LIST_DIR}/motor.cpp
                                ${CMAKE_CURRENT_LIST_DIR}/pid.cpp
                                )
# Katalog nadrzędny `targets/MKV/` pozwala na include'y typu `<algorithms/camera.hpp>`.
target_include_directories(algorithms PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../)
target_link_libraries(algorithms drivers halina NXP_hal)