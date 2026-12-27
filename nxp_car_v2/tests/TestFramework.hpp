/**
 * @file TestFramework.hpp
 * @brief Lekki framework testów jednostkowych — rejestracja testów, makra asercji i raportowanie wyników.
 *
 * W prostych słowach:
 * To domowe narzędzie do sprawdzania kodu bez zewnętrznych bibliotek. Makro `TEST_CASE`
 * dopisuje test do listy, makra `CHECK*` sprawdzają warunki i liczą błędy, a `runAll()`
 * uruchamia wszystko i wypisuje raport `[PASS]`/`[FAIL]`.
 */

#pragma once

#include <cmath>
#include <cstdio>
#include <vector>

namespace test {

/**
 * @struct Case
 * @brief Pojedynczy przypadek testowy: nazwa wyświetlana i wskaźnik na funkcję testową.
 *
 * W prostych słowach:
 * Jedna „pozycja na liście testów” — jak się nazywa i którą funkcję trzeba wywołać.
 */
struct Case {
    const char* name; ///< Nazwa przypadku testowego (z makra `TEST_CASE`).
    void (*fn)();     ///< Wskaźnik na funkcję wykonującą test.
};

/**
 * @brief Zwraca globalną listę zarejestrowanych przypadków testowych.
 * @return Referencja do wektora `Case`.
 *
 * W prostych słowach:
 * Trzyma wszystkie testy w jednym miejscu; makro `TEST_CASE` dopisuje do niej kolejne pozycje
 * jeszcze przed uruchomieniem `main()`.
 */
inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

/**
 * @brief Zwraca globalny licznik nieudanych sprawdzeń.
 * @return Referencja do licznika błędów.
 */
inline int& failureCount() {
    static int failures = 0;
    return failures;
}

/**
 * @brief Zwraca globalny licznik wykonanych sprawdzeń.
 * @return Referencja do licznika sprawdzeń.
 */
inline int& checkCount() {
    static int checks = 0;
    return checks;
}

/**
 * @struct Registrar
 * @brief Pomocnik rejestrujący przypadek testowy w momencie tworzenia obiektu statycznego.
 *
 * W prostych słowach:
 * Dzięki temu, że makro `TEST_CASE` tworzy statyczny obiekt tej struktury, test trafia
 * na listę automatycznie, zanim zacznie się `main()`.
 */
struct Registrar {
    /**
     * @brief Dopisuje nowy przypadek testowy do globalnej listy.
     * @param name Nazwa testu (string literał z makra).
     * @param fn Wskaźnik na funkcję testową.
     */
    Registrar(const char* name, void (*fn)()) { registry().push_back({name, fn}); }
};

/**
 * @brief Wypisuje informację o nieudanym sprawdzeniu i zwiększa licznik błędów.
 * @param file Ścieżka do pliku (`__FILE__`).
 * @param line Numer linii (`__LINE__`).
 * @param expr Tekst sprawdzanego warunku (`#cond`).
 *
 * W prostych słowach:
 * Wypisuje w konsoli, który warunek w którym miejscu kodu nie przeszedł, i podbija licznik błędów.
 */
inline void reportFailure(const char* file, int line, const char* expr) {
    std::printf("    FAIL %s:%d: %s\n", file, line, expr);
    ++failureCount();
}

/**
 * @brief Uruchamia wszystkie zarejestrowane testy i wypisuje podsumowanie.
 * @return `0`, jeśli wszystkie sprawdzenia przeszły; `1`, jeśli były błędy.
 *
 * W prostych słowach:
 * Przechodzi po kolei przez każdy test, wypisuje `[PASS]` albo `[FAIL]`,
 * a na końcu pokazuje liczbę testów, sprawdzeń i błędów.
 */
inline int runAll() {
    int failedCases = 0;
    for (const Case& c : registry()) {
        const int before = failureCount();
        c.fn();
        const bool ok = failureCount() == before;
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", c.name);
        if (!ok) ++failedCases;
    }
    std::printf("\n%zu cases, %d checks, %d failures\n", registry().size(), checkCount(),
                failureCount());
    return failureCount() == 0 ? 0 : 1;
}

} // namespace test

/**
 * @brief Definiuje i automatycznie rejestruje nowy przypadek testowy.
 * @param name Nazwa testu (bez cudzysłowów) używana też jako nazwa funkcji i napis w raporcie.
 *
 * W prostych słowach:
 * Zamiast ręcznie dopisywać test do listy, wystarczy napisać `TEST_CASE(moja_nazwa) { ... }`.
 * Makro samo tworzy funkcję i statyczny obiekt rejestrujący ją przed startem programu.
 */
#define TEST_CASE(name)                                       \
    static void name();                                       \
    static ::test::Registrar registrar_##name(#name, name);  \
    static void name()

/**
 * @brief Sprawdza, czy podany warunek jest prawdziwy.
 * @param cond Wyrażenie logiczne do sprawdzenia.
 *
 * W prostych słowach:
 * Zwiększa licznik sprawdzeń i w razie niepowodzenia zapisuje błąd z plikiem i numerem linii,
 * ale nie przerywa testu — wykonują się kolejne asercje.
 */
#define CHECK(cond)                                                              \
    do {                                                                         \
        ++::test::checkCount();                                                  \
        if (!(cond)) ::test::reportFailure(__FILE__, __LINE__, #cond);           \
    } while (0)

/**
 * @brief Sprawdza, czy dwie wartości są równe (`==`).
 * @param a Pierwsza wartość.
 * @param b Druga wartość.
 *
 * W prostych słowach:
 * Jak `CHECK`, ale w razie błędu wypisuje oba porównywane wyrażenia.
 */
#define CHECK_EQ(a, b)                                                              \
    do {                                                                            \
        ++::test::checkCount();                                                     \
        if (!((a) == (b))) ::test::reportFailure(__FILE__, __LINE__, #a " == " #b); \
    } while (0)

/**
 * @brief Sprawdza, czy dwie wartości liczbowe są blisko siebie w granicy `eps`.
 * @param a Pierwsza wartość.
 * @param b Druga wartość.
 * @param eps Maksymalna dopuszczalna różnica bezwzględna.
 *
 * W prostych słowach:
 * Używane do porównywania liczb zmiennoprzecinkowych, gdzie dokładna równość prawie nigdy
 * nie zachodzi — wystarczy, że różnica nie przekracza małego marginesu `eps`.
 */
#define CHECK_NEAR(a, b, eps)                                                              \
    do {                                                                                   \
        ++::test::checkCount();                                                            \
        if (!(std::fabs(static_cast<double>(a) - static_cast<double>(b)) <= (eps)))        \
            ::test::reportFailure(__FILE__, __LINE__, #a " ~= " #b);                       \
    } while (0)
