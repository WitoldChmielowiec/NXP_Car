# ==============================================================================
# Plik: targets/MKV/application/application.cmake
# Opis: Definicja statycznej biblioteki `application` (parser ramek `UART_Frame`).
#
# W prostych słowach:
# Tworzy małą bibliotekę zawierającą odbiornik ramek szeregowych dla historycznej
# komunikacji z dawną płytką KLZ (`uart_frame.cpp`) i udostępnia jego nagłówek.
# ==============================================================================

add_library(application STATIC ${CMAKE_CURRENT_LIST_DIR}/uart_frame.cpp
)

# Katalog nadrzędny `targets/MKV/` pozwala na include'y typu `<application/uart_frame.hpp>`.
target_include_directories(application PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../)