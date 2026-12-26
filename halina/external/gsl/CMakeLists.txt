# ==============================================================================
# Plik: halina/external/gsl/CMakeLists.txt
# Opis: Pobiera bibliotekę nagłówkową `microsoft/GSL` przez `ExternalProject_Add`
#       i eksportuje ją jako cel `INTERFACE` o nazwie `msftgsl`.
#
# W prostych słowach:
# Zamiast wrzucać cudzą bibliotekę Microsoft GSL na stałe do naszego repozytorium,
# ten skrypt pobiera ją automatycznie z GitHuba podczas pierwszej konfiguracji projektu
# (wymagany internet i git) i przekazuje reszcie kodu ścieżkę do jej nagłówków.
# ==============================================================================

include(ExternalProject)

# Pobranie źródeł GSL bez ich kompilacji (biblioteka header-only).
ExternalProject_Add(gsl_source
  GIT_REPOSITORY https://github.com/microsoft/GSL.git
  GIT_TAG "main"
  PREFIX ${CMAKE_CURRENT_BINARY_DIR}/gsl
  UPDATE_DISCONNECTED 1
  CONFIGURE_COMMAND ""
  INSTALL_COMMAND ""
  BUILD_COMMAND ""
  LOG_CONFIGURE ON
  EXCLUDE_FROM_ALL 1
)

ExternalProject_Get_Property(gsl_source source_dir)

# Funkcja pomocnicza tworząca cel typu INTERFACE (tylko katalog nagłówków + zależność).
function(addExternalLib name dependency include_directory)
    add_library(${name} INTERFACE)
    add_dependencies(${name} ${dependency})
    target_include_directories(${name} INTERFACE "${include_directory}")
endfunction(addExternalLib)

addExternalLib(msftgsl gsl_source "${source_dir}/include")
