# ==============================================================================
# Plik: targets/MKV/NXP_hal/NXP_hal.cmake
# Opis: Definicja statycznej biblioteki `NXP_hal` ze sterownikami peryferiów MKV58.
#
# W prostych słowach:
# Ten plik zbiera w jedną paczkę wszystkie nasze sterowniki napisane specjalnie
# dla mikrokontrolera w bolidzie (kamera, silniki, serwo, wyświetlacz, UART, DMA,
# czujnik odległości, menu oraz główną klasę `Kitty`) i mówi CMake'owi, że
# potrzebują one m.in. SDK NXP, loggera, HALiny, `board` oraz algorytmów.
# ==============================================================================

add_library(NXP_hal STATIC  ${CMAKE_CURRENT_LIST_DIR}/NXP_adc.cpp 
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_camera.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_display.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_DMA.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_gpio.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_I2C.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_Kitty.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_menu.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_motor.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_PIT.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_pwm.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_servo.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_uart.cpp
                            ${CMAKE_CURRENT_LIST_DIR}/NXP_SR04.cpp
                            )
# Udostępnia nagłówki `NXP_hal/*.hpp` innym bibliotekom.
target_include_directories(NXP_hal PUBLIC ${CMAKE_CURRENT_LIST_DIR})
# Zależności wymagane do skompilowania i zlinkowania sterowników `NXP_hal`.
target_link_libraries(NXP_hal drivers debug_module halina board algorithms) 