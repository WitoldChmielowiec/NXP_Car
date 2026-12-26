# ==============================================================================
# Plik: halina/CMakeLists.txt
# Opis: Buduje bibliotekę `halina` (warstwa abstrakcji sprzętowej) i dołącza `external/` (GSL).
#
# W prostych słowach:
# Zbiera wszystkie pliki nagłówkowe i źródłowe z katalogu `halina/` w jedną bibliotekę,
# podpina do niej zewnętrzną bibliotekę `microsoft/GSL` i udostępnia nagłówki reszcie
# projektu. Podkatalog `command_terminal` jest celowo zakomentowany (nieużywany).
# ==============================================================================

set(NAME halina)

# Rekurencyjne zebranie plików źródłowych i nagłówkowych w katalogu `halina/`.
file(GLOB_RECURSE SOURCES
	"*.h"
	"*.c"
	"*.cpp"
	"*.hpp"
)

message("SOURCES: ${SOURCES}")

add_library(${NAME}
	${SOURCES})

# Dołączenie interfejsu biblioteki Microsoft GSL (Guideline Support Library).
target_link_libraries(${NAME}
	msftgsl
)

target_include_directories(${NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(external)
# add_subdirectory(command_terminal)
