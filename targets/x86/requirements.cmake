# ==============================================================================
# Plik: targets/x86/requirements.cmake
# Opis: Deklaracja zależności GoogleTest (`release-1.12.0`) przez `FetchContent`.
#
# W prostych słowach:
# Automatycznie pobiera bibliotekę GoogleTest z GitHuba podczas konfiguracji testów
# na komputerze (`x86`), dzięki czemu nie trzeba jej instalować ręcznie.
# ==============================================================================

include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        release-1.12.0
)
