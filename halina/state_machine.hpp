/**
 MIT License

 Copyright (c) 2019 Michał Adamczyk

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.

 Modifications by Arkadiusz Bałys and Jan Macheta. Same license applies
 */

/**
 * @file state_machine.hpp
 * @brief Lekki, typowany w czasie kompilacji automat stanów skończonych (FSM) w C++20.
 *
 * Wykorzystuje koncepty C++20, `std::tuple` oraz `std::variant` bez dynamicznej alokacji
 * pamięci (bez `new`/`malloc`) i bez funkcji wirtualnych.
 *
 * W prostych słowach:
 * To „mózg organizacyjny” trybów pracy naszego bolidu NXP Cup — np. `OCZEKIWANIE`,
 * `JAZDA`, `STOP`, `HAMOWANIE`. Dzięki niemu przejścia między trybami (np. po wciśnięciu
 * przycisku START albo wykryciu linii mety) są czytelne, szybkie i sprawdzane przez
 * kompilator jeszcze zanim program trafi na płytkę.
 *
 * @note Plik wymaga standardu co najmniej C++20 (ze względu na `concept` i `requires`).
 */
#pragma once

#include <type_traits>
#include <tuple>
#include <variant>

namespace fsm {
    /**
     * @brief Koncept określający, że typ zdarzenia `T` musi być klasą/strukturą.
     *
     * W prostych słowach:
     * Zdarzenie (np. `StartPressed`, `FinishDetected`) musi być osobnym typem `struct`/`class`.
     */
    template<class T> concept Event = std::is_class_v<T>;

    /**
     * @brief Koncept określający, że typ stanu `T` musi być klasą/strukturą.
     *
     * W prostych słowach:
     * Każdy stan maszyny (np. `IdleState`, `RunState`) jest reprezentowany jako osobna klasa.
     */
    template<class T> concept State = std::is_class_v<T>;

    /**
     * @brief Koncept sprawdzający, czy typ `T` należy do listy typów `Ts...`.
     *
     * W prostych słowach:
     * Chroni przed pomyłką — kompilator nie pozwoli przełączyć maszyny na stan, którego
     * w niej nie zadeklarowaliśmy.
     */
    template<class T, class ...Ts> concept IsOneOf = std::disjunction_v<std::is_same<T, Ts>...>;

/************ FSM ************/
    /**
     * @struct StateMachine
     * @brief Główna klasa automatu stanów przechowująca wszystkie stany i wskaźnik na aktywny stan.
     * @tparam States Lista wszystkich typów stanów należących do maszyny. Pierwszy stan
     *                na liście jest stanem początkowym.
     *
     * W prostych słowach:
     * Trzyma w środku wszystkie możliwe tryby jazdy samochodu i pamięta, w którym z nich
     * obecnie się znajdujemy. Gdy przychodzi zdarzenie (`handle`), przekazuje je do aktualnego
     * stanu, który decyduje, czy zostać w miejscu, czy przejść do innego stanu.
     *
     * @warning Pole `current` przechowuje surowy wskaźnik do elementu wewnątrz `this->states`.
     *          Domyślne kopiowanie lub przenoszenie obiektu `StateMachine` pozostawi wskaźnik
     *          `current` wskazujący na STARY obiekt (błąd wiszącego/obcego wskaźnika)!
     */
    template<State ...States> struct StateMachine {
    public:
        /**
         * @brief Konstruktor domyślny — tworzy wszystkie stany domyślnie i aktywuje pierwszy.
         *
         * W prostych słowach:
         * Zakłada wszystkie tryby pracy i ustawia maszynę w pierwszym z nich.
         */
        StateMachine() = default;

        /**
         * @brief Konstruktor przekazujący gotowe instancje (lub argumenty) stanów do krotki.
         * @param states_ Obiekty stanów (przekazane z zachowaniem kategorii wartości `std::forward`).
         *
         * W prostych słowach:
         * Pozwala zainicjalizować stany własnymi danymi (np. referencjami do silników i serwa).
         */
        StateMachine(States&&... states_) : states(std::forward<States>(states_)...) {}

        /**
         * @brief Sprawdza, czy maszyna znajduje się aktualnie w stanie typu `S`.
         * @tparam S Sprawdzany typ stanu (musi znajdować się na liście `States...`).
         * @return `true`, jeśli aktywnym stanem jest `S`, w przeciwnym razie `false`.
         *
         * W prostych słowach:
         * Odpowiada na pytanie „czy auto jest teraz w trybie `S`?”.
         */
        template<State S> requires IsOneOf<S, States...> constexpr bool in_state() const noexcept {return std::holds_alternative<S*>(current);}

        /**
         * @brief Dostarcza zdarzenie `e` do aktualnie aktywnego stanu i wykonuje zwróconą akcję.
         * @tparam E Typ zdarzenia spełniający koncept `Event`.
         * @param e Stała referencja do obiektu zdarzenia.
         *
         * W prostych słowach:
         * Mówi automatowi „wydarzyło się `e`!”. `std::visit` odnajduje bieżący stan,
         * woła jego metodę `handle(e)`, a następnie uruchamia akcję przejścia (albo brak przejścia).
         */
        template <Event E> void handle(E const& e) { std::visit([&](auto&& statePtr) {statePtr->handle(e).exec(*this, *statePtr, e);}, current);}

        /**
         * @brief Bezpośrednio przełącza aktywny stan na `S` (bez wywoływania `on_exit`/`on_entry`).
         * @tparam S Docelowy typ stanu (musi znajdować się na liście `States...`).
         * @return Referencja do nowo aktywowanego obiektu stanu `S`.
         *
         * W prostych słowach:
         * Przestawia wewnętrzny wskaźnik na stan `S`. Zwykle używa jej akcja `Transition<To>`,
         * która wcześniej wywołuje `on_exit` i potem `on_entry`.
         */
        template<State S> requires IsOneOf<S, States...> S& switch_to() noexcept {
            S& s = std::get<S>(states);
            current = &s;
            return s;
        }

    private:
        /// Krotka przechowująca bezpośrednio (na stosie/statycznie) wszystkie obiekty stanów.
        std::tuple<States...> states;
        /// Wariant przechowujący wskaźnik do aktualnego stanu (domyślnie pierwszy stan w krotce).
        std::variant<States*...> current{ &std::get<0>(states) };
    };

/************ ACTIONS **********/

/// Defines non-transitional action
    /**
     * @struct NoTransition
     * @brief Akcja oznaczająca pozostanie w bieżącym stanie bez wykonywania przejścia.
     *
     * W prostych słowach:
     * To odpowiednik „zignoruj to zdarzenie, zostań w obecnym trybie jazdy”.
     */
    struct NoTransition {
        /**
         * @brief Pusta operacja wykonawcza (nic nie zmienia).
         * @tparam Machine Typ maszyny stanów.
         * @tparam S Typ bieżącego stanu.
         * @tparam E Typ zdarzenia.
         *
         * W prostych słowach:
         * Nie robi absolutnie nic — stan samochodu pozostaje taki sam.
         */
        template<class Machine, State S, Event E> static void exec(Machine&, S&, E const&) noexcept {}
    };

    /**
     * @brief Koncept sprawdzający, czy stan `S` ma metodę `on_exit(e)` dla zdarzenia `E`.
     *
     * W prostych słowach:
     * Sprawdza, czy dany tryb jazdy ma funkcję „sprzątającą”, którą trzeba wywołać przy wychodzeniu z niego.
     *
     * @warning Koncept testuje wywołanie z nie-stałą referencją `E&`, podczas gdy `Transition::exec`
     *          przekazuje `E const&`. Jeśli `on_exit` przyjmuje `E&`, koncept przejdzie, ale wywołanie
     *          w `Transition::exec` zakończy się błędem kompilacji — bezpieczniej przyjmować `E const&`.
     */
    template <class S, class E> concept HasExitRoutineFor = State<S> && Event<E> && requires (S s, E& e)  {{s.on_exit(e)};};

    /**
     * @brief Koncept sprawdzający, czy stan `S` ma metodę `on_entry(e)` dla zdarzenia `E`.
     *
     * W prostych słowach:
     * Sprawdza, czy nowy tryb jazdy ma funkcję „powitalną”, którą trzeba wywołać przy wchodzeniu do niego.
     *
     * @warning Analogicznie jak w `HasExitRoutineFor`, koncept testuje `E&`, a `Transition::exec`
     *          przekazuje `E const&` — metody `on_entry` powinny przyjmować `E const&`.
     */
    template <class S, class E> concept HasEntryRoutineFor = State<S> &&  Event<E> && requires (S s, E& e)  {{s.on_entry(e)};};

/// Defines transitional action
    /**
     * @struct Transition
     * @brief Akcja wykonująca przejście z bieżącego stanu do stanu docelowego `To`.
     * @tparam To Typ stanu docelowego.
     *
     * W prostych słowach:
     * Realizuje pełną zmianę trybu: wywołuje `on_exit` starego stanu (jeśli istnieje),
     * przełącza maszynę na nowy stan `To`, a na końcu wywołuje `on_entry` nowego stanu (jeśli istnieje).
     */
    template<State To> struct Transition {
        /**
         * @brief Wykonuje sekwencję przejścia: `on_exit` -> `switch_to<To>()` -> `on_entry`.
         * @tparam Machine Typ maszyny stanów.
         * @tparam S Typ dotychczasowego stanu.
         * @tparam E Typ zdarzenia wywołującego przejście.
         * @param machine Referencja do maszyny stanów.
         * @param prevState Referencja do opuszczanego stanu.
         * @param e Zdarzenie, które spowodowało przejście.
         *
         * W prostych słowach:
         * Najpierw „zamyka” stary tryb (np. gasi diodę), potem przełącza tryb i na końcu
         * „otwiera” nowy (np. odblokowuje silniki).
         */
        template <class Machine, State S, Event E> static void exec(Machine& machine, S& prevState, E const& e) {
            // `if constexpr` wybiera wywołanie w czasie kompilacji — zero narzutu w czasie działania.
            if constexpr(HasExitRoutineFor<S,E>) prevState.on_exit(e);
            To& newState = machine.template switch_to<To>();
            if constexpr(HasEntryRoutineFor<To,E>) newState.on_entry(e);
        }
    };

/************ TRANSITION HELPERS ************/
    /**
     * @class On
     * @brief Klasa pomocnicza definiująca pojedynczą regułę przejścia: „na zdarzenie `E` przejdź do `To`”.
     * @tparam E Typ zdarzenia.
     * @tparam To Docelowy typ stanu.
     *
     * W prostych słowach:
     * Pozwala bardzo czytelnie opisywać reguły w stylu `On<StartButton, Driving>`.
     * Można jej używać wyłącznie jako składnika szablonu `Transitions<...>`.
     *
     * @note Zaprzyjaźnienie używa słowa kluczowego `friend struct Transitions`, podczas gdy
     *       `Transitions` jest zadeklarowane jako `class` (poprawne w C++, ale może wywoływać
     *       ostrzeżenie w niektórych kompilatorach).
     */
    template <Event E, State To> class On {
    protected:
        /**
         * @brief Przeciążenie `handle` zwracające akcję przejścia `Transition<To>`.
         * @return Obiekt `Transition<To>`.
         *
         * W prostych słowach:
         * Gdy przyjdzie zdarzenie typu `E`, automatycznie zleca przejście do stanu `To`.
         */
        static Transition<To> handle(E const&) noexcept {return {};}
    private:
        template<typename ...Ts> friend struct Transitions;
        constexpr On() = default; // Allow construction only from class Transitions
    };

/// Defines structure that merges all default-handled actions.
    /**
     * @class Transitions
     * @brief Łączy wiele reguł przejść `On<E, To>` w jedną klasę bazową dla stanu.
     * @tparam Ts Lista klas reguł (najczęściej `On<Zdarzenie, StanDocelowy>`).
     *
     * W prostych słowach:
     * Zamiast pisać w każdym stanie wiele powtarzalnych funkcji `handle`, stan może po
     * prostu odziedziczyć po `Transitions<On<E1, S1>, On<E2, S2>>`. Dla wszystkich innych
     * nieobsłużonych zdarzeń automatycznie zwróci `NoTransition` (nic nie zrobi).
     */
    template<typename ...Ts> class Transitions : Ts... {
    public:
        // Wyciąga wszystkie przeciążenia `handle` z dziedziczonych klas reguł do jednej przestrzeni przeciążeń.
        using Ts::handle...;
        /**
         * @brief Domyślna obsługa nieznanych/nieobsługiwanych zdarzeń — brak przejścia.
         * @tparam E Dowolny typ zdarzenia.
         * @return Obiekt `NoTransition`.
         *
         * W prostych słowach:
         * Zabezpieczenie na wypadek zdarzenia, które w danym stanie nas nie interesuje.
         */
        template<Event E> NoTransition handle(E const&) const noexcept {return {};}
    };

    /**
     * @class OneOf
     * @brief Akcja opakowująca wybór jednej z kilku możliwych akcji w czasie działania (`std::variant`).
     * @tparam Actions Lista dopuszczalnych typów akcji (np. `Transition<A>, Transition<B>, NoTransition`).
     *
     * W prostych słowach:
     * Przydaje się, gdy ten sam stan na to samo zdarzenie może zareagować różnie w zależności
     * od warunku w `if` (np. po błędzie przejdź do `STOP` albo zostań w `JAZDA`).
     */
    template<typename ... Actions> class OneOf {
    public:
        /**
         * @brief Konstruuje obiekt `OneOf` przechowujący jedną konkretną akcję.
         * @tparam T Typ przekazywanej akcji.
         * @param arg Wybrana akcja do wykonania.
         *
         * W prostych słowach:
         * Pakuje decyzję podjętą w `if` do jednego typu, żeby kompilator był zadowolony.
         */
        template<typename T> OneOf(T&& arg) : options(std::forward<T>(arg)) { }

        /**
         * @brief Uruchamia metodę `exec` tej akcji, która aktualnie siedzi w `options`.
         * @tparam Machine Typ maszyny stanów.
         * @tparam State Typ bieżącego stanu.
         * @tparam Event Typ zdarzenia.
         * @param machine Referencja do maszyny stanów.
         * @param state Referencja do bieżącego stanu.
         * @param event Zdarzenie do przekazania wybranej akcji.
         *
         * W prostych słowach:
         * Rozpakowuje pudełko `std::variant` i wykonuje dokładnie tę akcję, którą wybraliśmy.
         */
        template<typename Machine, typename State, typename Event> void exec(Machine& machine, State& state, const Event& event) { std::visit([&machine, &state, &event](auto& action) { action.exec(machine, state, event); }, options); }

    private:
        /// Wariant przechowujący aktualnie wybraną akcję.
        std::variant<Actions...> options;

    };

    /**
     * @struct Maybe
     * @brief Skrót dla `OneOf<Action, NoTransition>` — akcja warunkowa (wykonaj albo nie rób nic).
     * @tparam Action Typ opcjonalnej akcji (np. `Transition<NextState>`).
     *
     * W prostych słowach:
     * Wygodny zapis na sytuację „jeśli warunek jest spełniony, przejdź do nowego stanu,
     * a jeśli nie — zostań tu, gdzie jesteś”.
     */
    template<typename Action> struct Maybe: OneOf<Action, NoTransition> {
        using OneOf<Action, NoTransition>::OneOf;
    };

}

