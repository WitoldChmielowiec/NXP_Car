# ==============================================================================
# Plik: targets/x86/target.cmake
# Opis: Wymuszenie standardu C++20 dla celu testowego `x86` (GoogleTest na PC).
#
# W prostych słowach:
# Mówi kompilatorowi na komputerze, że testy mają być kompilowane w standardzie
# C++20 (tak jak kod na samochód) i nie pozwala na ciche zejście do starszej wersji.
# ==============================================================================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
