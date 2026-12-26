# ==============================================================================
# Plik: targets/x86/toolchain.cmake
# Opis: Definicja celu testów jednostkowych `x86` opartego o GoogleTest.
#
# W prostych słowach:
# Przepis na zbudowanie programu testowego uruchamianego na zwykłym komputerze (PC),
# który sprawdza algorytm kamery (`camera.cpp`) na nagranych klatkach bez wgrywania
# kodu na samochód. Uwaga: testy wymagają obecnie aktualizacji do nowego API `Algorithm`.
# ==============================================================================

set(NAME x86)

# Pobranie definicji GoogleTest z `requirements.cmake`.
include(${CMAKE_CURRENT_LIST_DIR}/requirements.cmake)

FetchContent_MakeAvailable(googletest)
enable_testing()
set(ALGORITHMS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/targets/MKV/algorithms)

# Budowa programu testowego łączącego testy i kod algorytmu kamery.
add_executable(
  x86
  # test sources
  ${CMAKE_CURRENT_LIST_DIR}/algorithm_test.cpp
  # project sources
  ${ALGORITHMS_DIR}/camera.cpp
)

target_include_directories(
  x86
  PRIVATE
  ${ALGORITHMS_DIR}/../
)

target_link_libraries(
  x86
  GTest::gtest_main
)

# Automatyczne wykrywanie testów `TEST(...)` przez CTest.
include(GoogleTest)
gtest_discover_tests(x86)
