/**
 * @file NXP_menu.cpp
 * @brief Implementacja menu pokładowego na 4-cyfrowym wyświetlaczu 7-segmentowym.
 *
 * W prostych słowach:
 * Ten plik obsługuje wszystkie cztery przyciski przy ekraniku samochodu. Po naciśnięciu
 * przycisku zmiany strony pokazuje przez chwilę krótki skrót nazwy parametru (np. `SDIV`
 * albo `PIDP`), a potem wyświetla jego wartość i pozwala zwiększać lub zmniejszać ją
 * przyciskami `+` i `-`. Uwaga: para znaków `\[` w napisach rysuje na dwóch cyfrach
 * szeroką literę `M` (np. `RP\[` wyświetla się jako `RPM`).
 */

#include "NXP_menu.hpp"

#include <string>

/**
 * @brief Formatuje liczbę zmiennoprzecinkową jako 4-cyfrowy napis z zerami wiodącymi (0000..9999).
 * @param value Wartość do wyświetlenia (część ułamkowa jest ucinana przez rzutowanie na `int`).
 * @return 4-znakowy ciąg gotowy do przekazania do `display.print()`.
 *
 * W prostych słowach:
 * Ponieważ wyświetlacz ma tylko 4 cyfry i nie pokazuje ułamków dla wszystkich stron,
 * wiele parametrów mnożymy najpierw np. przez 10 albo 100 (jak `1.9` → `0190`), a ta
 * funkcja przycina liczbę do zakresu 0..9999 i dopisuje zera z przodu.
 */
std::string formatString(float value) {
    int intValue = static_cast<int>(value);

    if (intValue > 9999) intValue = 9999;
    if (intValue < 0) intValue = 0;

    char buffer[5];
    snprintf(buffer, sizeof(buffer), "%04d", intValue);
    return std::string(buffer);
}

// MENU BUTTONS MAPPING
// 0       1       2       3
// PAGE+   VAL+    VAL-    RUN

/**
 * @brief Cykliczna obsługa przycisków, podglądu etykiet i odświeżania wyświetlacza.
 * @param currentMillis Aktualny czas systemowy [ms].
 * @return `true`, gdy menu jest nadal aktywne; `false`, gdy przejazd już trwa.
 *
 * W prostych słowach:
 * Najpierw sprawdza, czy nie trzeba odczekać chwili po ostatnim kliknięciu (debounce)
 * albo czy nadal nie wyświetla się nazwa dopiero co wybranej strony. Potem reaguje na
 * przełączenie strony, zmianę wartości wybranego parametru albo naciśnięcie RUN.
 */
bool NXP_Menu::proc(uint32_t currentMillis) {
    // when menu start page is fired, disable menu forever
    if (!initialized || menuTrigger) return false;

    // Debounce: ignoruje drgania styków przez `menuDebounceTimeMs` (175 ms).
    if (currentMillis - menuDebounceTimer < menuDebounceTimeMs) {
        display.update();
        return true;
    }

    // Handle display update when label is shown and do nothing else
    if (currentMillis - menuLabelTimer < menuLabelShowTimeMs) {
        display.update();
        return true;
    }


    // Przycisk PAGE+ (aktywny stanem niskim): przejście do kolejnej strony i pokazanie jej etykiety.
    if (!buttons.at(MenuButton::BUTTON_PAGE).get()) {
        currentMenuPage = static_cast<MenuPage>(currentMenuPage + 1);
        // @warning Zawijanie przy `> 19` pomija stronę `PAGE_0RPM` (indeks 20)!
        if (currentMenuPage > 19) currentMenuPage = MenuPage::PAGE_STARTRPM; // DO THIS!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

        switch (currentMenuPage) {
            case MenuPage::PAGE_STARTRPM:
                display.print("RP\\["); // Wyświetlane jako „RPM” (znaki '\' i '[' tworzą szerokie M)
                break;
                
            case MenuPage::PAGE_PATTERN_STOP_ENABLE: display.print("PATT"); break;
            case MenuPage::PAGE_SERVODIV: display.print("SDIV"); break;
            case MenuPage::PAGE_SERVOALPHA: display.print("SALP"); break;
            case MenuPage::PAGE_CORR: display.print("CORR"); break;
            case MenuPage::PAGE_PID_KP: display.print("PIDP"); break;
            case MenuPage::PAGE_PID_KI: display.print("PIDI"); break;
            case MenuPage::PAGE_BRAKE_ALL: display.print("BRKA"); break;
            case MenuPage::PAGE_BRAKE_ONE: display.print("BRK1"); break;
            case MenuPage::PAGE_BRAKE_CLAMP: display.print("BCLA"); break;
            case MenuPage::PAGE_RPMOFFSET: display.print("ROFF"); break;
            case MenuPage::PAGE_DIFFCLAMP: display.print("DCLA"); break;
            case MenuPage::PAGE_CROSSCUT: display.print("CCUT"); break;
            case MenuPage::PAGE_BRIGHTNESSALPHA: display.print("BALP"); break;
            case MenuPage::PAGE_CROSSING_MULT: display.print("C\\[U"); break; // Wyświetlane jako „CMU”
            case MenuPage::PAGE_CROSSINGALPHA: display.print("CALP"); break;
            case MenuPage::PAGE_CAMFREQ: display.print("CFRE"); break;
            case MenuPage::PAGE_ALGORITHM_OFFSET: display.print("AOFF"); break;
            case MenuPage::PAGE_ENABLE_UART: display.print("UART"); break;
            case MenuPage::PAGE_PATTERN_TIMEOUT: display.print("TI\\["); break; // Wyświetlane jako „TIM”
            case MenuPage::PAGE_0RPM:
                motors.setEnabled(false);
                display.print("TEST");
                break;
            default: break;
        }

        display.update();
        menuDebounceTimer = currentMillis;
        menuLabelTimer    = currentMillis;
        return true;
    }


    // Obsługa wyświetlania wartości i przycisków VAL+/VAL- dla bieżącej strony.
    switch (currentMenuPage) {
        case PAGE_STARTRPM: {
            std::string rpmText = formatString(params.getStartRPM());
            display.print(rpmText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setStartRPM(params.getStartRPM() + 50);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setStartRPM(params.getStartRPM() - 50);
                menuDebounceTimer = currentMillis;
            }

            break;
        }

        case PAGE_PATTERN_STOP_ENABLE: {
            std::string rpmText = params.getIsPatternStopEnabled() ? "ON  " : "OFF ";
            display.print(rpmText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setIsPatternStopEnabled(true);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setIsPatternStopEnabled(false);
                menuDebounceTimer = currentMillis;
            }

            break;
        }

        case MenuPage::PAGE_0RPM: {
            display.print("----");
            break;
        }

        case MenuPage::PAGE_SERVODIV: {
            // Pokazuje wartość pomnożoną przez 10 (np. 19.0 -> 0190).
            std::string servoDivText = formatString(params.getServoDivider() * 10.0f);
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setServoDivider(params.getServoDivider() + 0.1f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setServoDivider(params.getServoDivider() - 0.1f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        case MenuPage::PAGE_SERVOALPHA: {
            // Pokazuje alpha * 100 (np. 0.70 -> 0070).
            std::string brakeDividerText = formatString(params.getAlgorithmFilterAlpha() * 100.0f);
            display.print(brakeDividerText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setAlgorithmFilterAlpha(params.getAlgorithmFilterAlpha() + 0.05f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setAlgorithmFilterAlpha(params.getAlgorithmFilterAlpha() - 0.05f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        case MenuPage::PAGE_CORR: {
            // Pokazuje próg korelacji * 100 (np. 0.58 -> 0058).
            std::string brakeDividerText = formatString(params.getPatternCorrelationThreshold() * 100.0f);
            display.print(brakeDividerText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setPatternCorrelationThreshold(params.getPatternCorrelationThreshold() + 0.01f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setPatternCorrelationThreshold(params.getPatternCorrelationThreshold() - 0.01f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        case MenuPage::PAGE_PID_KP: {
            // Pokazuje Kp * 100 (np. 2.00 -> 0200).
            display.print(formatString(params.getPidKp() * 100).c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setPidKp(params.getPidKp() + 0.01f, differential.getLeftPID(), differential.getRightPID());
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setPidKp(params.getPidKp() - 0.01f, differential.getLeftPID(), differential.getRightPID());
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        case MenuPage::PAGE_PID_KI: {
            // Pokazuje Ki * 10000 (np. 0.00659 -> 0065).
            display.print(formatString(params.getPidKi() * 10000).c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setPidKi(params.getPidKi() + 0.0001f, differential.getLeftPID(), differential.getRightPID());
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setPidKi(params.getPidKi() - 0.0001f, differential.getLeftPID(), differential.getRightPID());
                menuDebounceTimer = currentMillis;
            }
            break;
        }


        case MenuPage::PAGE_BRAKE_ALL: {
            // Pokazuje brakeAll * 10 (np. 19.0 -> 0190).
            std::string servoDivText = formatString(params.getBrakeAll() * 10.0f);
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setBrakeAll(params.getBrakeAll() + 0.5f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setBrakeAll(params.getBrakeAll() - 0.5f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }


        case MenuPage::PAGE_BRAKE_ONE: {
            // Pokazuje brakeOne * 10 (np. 19.5 -> 0195).
            std::string servoDivText = formatString(params.getBrakeOne() * 10.0f);
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setBrakeOne(params.getBrakeOne() + 0.5f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setBrakeOne(params.getBrakeOne() - 0.5f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }


        case MenuPage::PAGE_BRAKE_CLAMP: {
            // Pokazuje brakeClamp * 100 (np. 0.55 -> 0055).
            std::string servoDivText = formatString(params.getBrakeClamp() * 100.0f);
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setBrakeClamp(params.getBrakeClamp() + 0.05f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setBrakeClamp(params.getBrakeClamp() - 0.05f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }



        case MenuPage::PAGE_RPMOFFSET: {
            std::string servoDivText = formatString(params.getRPMOffset());
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setRPMOffset(params.getRPMOffset() + 50);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setRPMOffset(params.getRPMOffset() - 50);
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        
        case MenuPage::PAGE_DIFFCLAMP: {
            std::string servoDivText = formatString(params.getDiffClamp() * 100.0f);
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setDiffClamp(params.getDiffClamp() + 0.05f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setDiffClamp(params.getDiffClamp() - 0.05f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }


        case MenuPage::PAGE_CROSSCUT: {
            std::string servoDivText = formatString(params.getCrossingsCut());
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setCrossingsCut(params.getCrossingsCut() + 1);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setCrossingsCut(params.getCrossingsCut() - 1);
                menuDebounceTimer = currentMillis;
            }
            break;
        }


        case MenuPage::PAGE_BRIGHTNESSALPHA: {
            std::string brakeDividerText = formatString(params.getBrightnessMeanAlpha() * 100.0f);
            display.print(brakeDividerText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setBrightnessMeanAlpha(params.getBrightnessMeanAlpha() + 0.05f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setBrightnessMeanAlpha(params.getBrightnessMeanAlpha() - 0.05f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }


        case MenuPage::PAGE_CROSSING_MULT: {
            display.print(formatString(params.getCrossingsBrightnessMultiplier() * 100).c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setCrossingsBrightnessMultiplier(params.getCrossingsBrightnessMultiplier() + 0.05f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setCrossingsBrightnessMultiplier(params.getCrossingsBrightnessMultiplier() - 0.05f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }


        case MenuPage::PAGE_CROSSINGALPHA: {
            std::string brakeDividerText = formatString(params.getCameraCrossingFilterAlpha() * 100.0f);
            display.print(brakeDividerText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setCameraCrossingFilterAlpha(params.getCameraCrossingFilterAlpha() + 0.05f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setCameraCrossingFilterAlpha(params.getCameraCrossingFilterAlpha() - 0.05f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }


        case MenuPage::PAGE_CAMFREQ: {
            // Pokazuje częstotliwość kamery w kHz (np. 50000 Hz -> 0050).
            std::string servoDivText = formatString(params.getCameraPitFrequency() / 1000.0f);
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setCameraPitFrequency(cameraPit, params.getCameraPitFrequency() + 1000);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setCameraPitFrequency(cameraPit, params.getCameraPitFrequency() - 1000);
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        case MenuPage::PAGE_ALGORITHM_OFFSET: {
            display.print(formatString(params.getAlgorithmOffset() * 100).c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setAlgorithmOffset(params.getAlgorithmOffset() + 0.1f);
                menuDebounceTimer = currentMillis;
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get()) {
                params.setAlgorithmOffset(params.getAlgorithmOffset() - 0.1f);
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        case MenuPage::PAGE_PATTERN_TIMEOUT: {
            // Pokazuje timeout w dziesiątkach sekundy (ms / 100, np. 1500 ms -> 0015).
            std::string servoDivText = formatString(params.getPatternDetectTimeoutMs() / 100.0f);
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setPatternDetectTimeoutMs(params.getPatternDetectTimeoutMs() + 250);
                menuDebounceTimer = currentMillis;
            // @warning Literówka historyczna: `/ 100.0f` jest zbędne (wynik bool/float nadal działa).
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get() / 100.0f) {
                params.setPatternDetectTimeoutMs(params.getPatternDetectTimeoutMs() - 250);
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        case MenuPage::PAGE_ENABLE_UART: {
            std::string servoDivText = params.getUartEnabled() ? "ON  " : "OFF ";
            display.print(servoDivText.c_str());

            if (!buttons.at(MenuButton::BUTTON_VALUE_PLUS).get()) {
                params.setUartEnabled(true);
                menuDebounceTimer = currentMillis;
            // @warning Literówka historyczna: `/ 100.0f` jest zbędne (wynik bool/float nadal działa).
            } else if (!buttons.at(MenuButton::BUTTON_VALUE_MINUS).get() / 100.0f) {
                params.setUartEnabled(false);
                menuDebounceTimer = currentMillis;
            }
            break;
        }

        

        default: break;
    }

    // Przycisk RUN uruchamia odliczanie i start biegu.
    if (!buttons.at(MenuButton::BUTTON_RUN).get()) startRace(currentMillis);

    display.update();

    return true;
}


/**
 * @brief Wykonuje sekwencję startu wyścigu po 3-sekundowym opóźnieniu.
 * @param currentMillis Aktualny czas systemowy [ms].
 *
 * W prostych słowach:
 * Blokuje program na 3 sekundy (czas na ustawienie auta na torze), potem resetuje
 * pamięć o starym wzorcu, załącza mostek H silników, wyłącza menu i gasi ekran.
 */
void NXP_Menu::startRace(uint32_t currentMillis) {
    delay_ms(3000);
    algorithm.clearPatterns(currentMillis);
    algorithm.setAlgorithmStartTime(currentMillis);
    motors.run();
    menuTrigger = true;
    display.disable();
}