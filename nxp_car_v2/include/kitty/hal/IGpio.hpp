/**
 * @file IGpio.hpp
 * @brief Interfejs pojedynczej cyfrowej linii GPIO (wejście/wyjście 0/1).
 *
 * W prostych słowach:
 * Pojedyncza „nóżka” mikrokontrolera, którą można odczytać (przycisk) albo ustawić
 * (dioda LED). Kierunek pracy (wejście czy wyjście) jest ustalany przy tworzeniu obiektu.
 */

#pragma once

namespace kitty {

/**
 * @class IGpio
 * @brief Pojedyncza cyfrowa linia GPIO. Na RT1062 kierunek i podciąganie są ustalone przy konstrukcji.
 *
 * W prostych słowach:
 * Prosty „przełącznik”: można go włączyć (`write(true)`), wyłączyć (`write(false)`),
 * sprawdzić jego stan (`read()`) lub zmienić na przeciwny (`toggle()`).
 */
class IGpio {
public:
    virtual ~IGpio() = default;

    /**
     * @brief Inicjalizuje pin zgodnie z jego konfiguracją (kierunek, podciąganie).
     */
    virtual void init() = 0;

    /**
     * @brief Ustawia stan logiczny linii.
     * @param high `true` = stan wysoki (1), `false` = stan niski (0).
     */
    virtual void write(bool high) = 0;

    /**
     * @brief Odczytuje bieżący stan logiczny linii.
     * @return `true` dla stanu wysokiego (1), `false` dla niskiego (0).
     */
    virtual bool read() = 0;

    /**
     * @brief Zmienia stan linii na przeciwny (0→1 lub 1→0).
     */
    virtual void toggle() = 0;
};

} // namespace kitty
