#pragma once
#include <string>

enum class Lang { EN = 0, BG = 1 };

struct TextPack {
    const char* app_title;
    const char* tab_connect;
    const char* tab_live;
    const char* tab_dtc;
    const char* tab_systems;

    const char* language_label;
    const char* port_label;
    const char* baud_label;
    const char* btn_connect;
    const char* btn_disconnect;
    const char* status_connected;
    const char* status_disconnected;
    const char* protocol_hint;

    const char* live_note;
    const char* btn_read_dtc;
    const char* btn_clear_dtc;
    const char* clear_warn;
    const char* no_dtc;
    const char* help_btn;
    const char* help_popup_title;
    const char* close_btn;
    const char* not_connected_msg;

    const char* systems_info;
};

inline const TextPack TEXT_EN = {
    "Honda Jazz GE3/GD (L13A6 1.4 i-DSI) Diagnostics",
    "1. Connection",
    "2. Live Engine Data",
    "3. Error Codes (DTC)",
    "4. Car Systems",

    "Language:",
    "Serial / BT Port (e.g. OBD or /dev/rfcomm0):",
    "Baud Rate (ELM327 usually 38400 or 9600 / 115200):",
    "Connect",
    "Disconnect",
    "Status: CONNECTED",
    "Status: DISCONNECTED",
    "Honda Jazz 2006: Turn key ON (II) or start engine. Pair ELM327 v1.5 (PIC18F25K80) first.",

    "Live ECU data (ignition ON or while driving). Tap [?] for explanation.",
    "Read Error Codes",
    "Clear Error Codes (Turn off Check Engine)",
    "Warning: Clear codes only with ignition ON and engine OFF!",
    "No stored fault codes found.",
    "?",
    "What does this mean?",
    "Close",
    "Not connected! Go to '1. Connection' tab and connect to the car first.",

    "Module Access Overview for Honda Jazz 2006 (L13A6):\n\n"
    "[AVAILABLE NOW] Engine ECU (PGM-FI) via OBD-II (ISO 9141-2 / KWP2000):\n"
    "  - RPM, Coolant Temp, Intake Temp, MAP pressure, Throttle, Fuel Trims, O2 sensor, Fault Codes.\n\n"
    "[NOT IN STANDARD OBD-II] Honda Proprietary Modules (requires Honda K-Line protocol & HDS tables):\n"
    "  - ABS / VSA (Brakes)\n"
    "  - SRS (Airbags)\n"
    "  - EPS (Electric Power Steering)\n"
    "  - Immobilizer / MICU (Body)\n\n"
    "Note: XHORSE HDS J2534 cable has closed Windows-only drivers. For Linux/RPi/Android use\n"
    "reliable Bluetooth ELM327 v1.5 or FTDI KKL USB cable."
};

inline const TextPack TEXT_BG = {
    "Диагностика Honda Jazz (L13A6 1.4 i-DSI 2006)",
    "1. Връзка",
    "2. Живи данни",
    "3. Грешки (DTC)",
    "4. Системи на колата",

    "Език (Language):",
    "Порт / Bluetooth име (напр. OBD или /dev/rfcomm0):",
    "Скорост (ELM327 обикновено 38400 или 9600):",
    "Свържи",
    "Прекъсни",
    "Статус: СВЪРЗАН",
    "Статус: НЯМА ВРЪЗКА",
    "Honda Jazz 2006: Дайте на контакт (II) или запалете. Сдвоете ELM327 v1.5 предварително.",

    "Реални данни от двигателя (на контакт или в движение). Натиснете [?] за обяснение.",
    "Прочети грешките",
    "Изтрий грешките (гаси Check Engine)",
    "Внимание: Трийте грешки само на контакт при ИЗГАСЕН двигател!",
    "Няма записани грешки в компютъра на двигателя.",
    "?",
    "Какво означава това?",
    "Затвори",
    "Няма връзка! Отидете в таб '1. Връзка' и се свържете с колата първо.",

    "Преглед на системите за Honda Jazz 2006 (L13A6):\n\n"
    "[ДОСТЪПНИ СЕГА] Компютър на двигателя (ECU / PGM-FI) през OBD-II (ISO 9141-2):\n"
    "  - Обороти, Температура на антифриз и въздух, MAP налягане, Дросел, Горивни корекции,\n"
    "    Напрежение, Четене и триене на грешки.\n\n"
    "[ЗАТВОРЕНИ СИСТЕМИ НА HONDA] Изискват фирмен Honda протокол (не са в стандартен OBD-II):\n"
    "  - ABS (Спирачки)\n"
    "  - SRS (Въздушни възглавници)\n"
    "  - EPS (Електрически волан)\n"
    "  - Имобилайзер / Електроника на купето (MICU)\n\n"
    "Важно: Кабелът XHORSE HDS няма драйвери за Linux/RPi/Android (само за Windows).\n"
    "За тази програма ползвайте качествен ELM327 v1.5 Bluetooth или FTDI USB кабел."
};

inline const TextPack& getText(Lang l) {
    return (l == Lang::BG) ? TEXT_BG : TEXT_EN;
}
