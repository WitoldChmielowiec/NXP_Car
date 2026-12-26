# ==============================================================================
# Plik: halina/external/CMakeLists.txt
# Opis: Przekierowanie do zewnętrznych zależności warstwy `halina` (obecnie tylko GSL).
#
# W prostych słowach:
# Prosty „drogowskaz”, który każe CMake'owi wejść do podkatalogu `gsl/` i pobrać
# bibliotekę pomocniczą Microsoft GSL.
# ==============================================================================

add_subdirectory(gsl)