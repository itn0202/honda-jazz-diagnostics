// src/obd_protocol.cpp
#include "obd_protocol.hpp"
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>

std::vector<SensorValue> ObdClient::createDefaultSensors() {
    return {
        {"010C", "Engine RPM", "Обороти на двигателя",
         "How fast the engine spins. Normal idle for L13A6: ~700-780 RPM (warm).",
         "Колко бързо се върти двигателят. На празен ход (загрял): ~700-780 об/мин.",
         "RPM"},
        {"010D", "Vehicle Speed", "Скорост на движение",
         "Current car speed from speed sensor.",
         "Текуща скорост на автомобила от датчика.",
         "km/h"},
        {"0105", "Coolant Temperature", "Температура на антифриза",
         "Engine temperature. Normal operating temp: 82 - 96 C. Above 105 C is overheating!",
         "Температура на двигателя. Нормална работна: 82 - 96 C. Над 105 C е прегряване!",
         "C"},
        {"010F", "Intake Air Temp (IAT)", "Температура на входящия въздух",
         "Air temperature entering the engine. Usually 5-25 C above outside temperature.",
         "Температура на въздуха към мотора. Обикновено 5-25 C над външната.",
         "C"},
        {"010B", "Intake Manifold Pressure (MAP)", "Налягане в колектора (MAP)",
         "Honda L13A6 uses MAP instead of MAF. Idle: ~25-35 kPa. Engine OFF: ~100 kPa.",
         "Jazz L13A6 мери вакуум с MAP сензор. На празен ход: ~25-35 kPa. На контакт: ~100 kPa.",
         "kPa"},
        {"0111", "Throttle Position", "Позиция на дросела (газта)",
         "How far the throttle butterfly is open. Idle: ~10-15%. Full gas: ~85-100%.",
         "Колко е отворена дроселовата клапа. Празен ход: ~10-15%. Пълна газ: ~85-100%.",
         "%"},
        {"0104", "Calculated Engine Load", "Натоварване на двигателя",
         "Percentage of available torque currently used.",
         "Колко процента от силата на мотора се ползват в момента.",
         "%"},
        {"0106", "Short Term Fuel Trim (STFT)", "Кратка горивна корекция (STFT)",
         "Live fuel adjustment. Healthy engine: between -10% and +10%.",
         "Моментна корекция на горивото. При здрав мотор е между -10% и +10%.",
         "%"},
        {"0107", "Long Term Fuel Trim (LTFT)", "Дълга горивна корекция (LTFT)",
         "Learned fuel adjustment over time. > +15% often means vacuum leak; < -15% rich mixture.",
         "Натрупана корекция на сместа. Над +15% често значи смучене на въздух; под -15% богата смес.",
         "%"},
        {"010E", "Ignition Timing Advance", "Аванс на запалването",
         "Spark timing before TDC. L13A6 i-DSI fires 2 spark plugs per cylinder!",
         "Предварение на искрата. Моторът L13A6 i-DSI има по 2 свещи на цилиндър!",
         "deg"},
        {"ATRV", "Battery / Alternator Voltage", "Напрежение на акумулатора",
         "Ignition ON (engine off): ~12.2-12.7V. Engine running: ~13.8-14.5V (charging).",
         "Само на контакт: ~12.2-12.7V. При запален двигател: ~13.8-14.5V (алтернаторът зарежда).",
         "V"}
    };
}

bool ObdClient::connect(const std::string& port, int baud, bool demo_mode) {
    disconnect();
    demo_ = demo_mode;
    if (demo_) return true;

    if (!serial_.openPort(port, baud)) return false;

    // Initialize ELM327 (specifically friendly to ISO 9141-2 / Auto)
    sendCommand("ATZ", 1500);
    sendCommand("ATE0", 500); // Echo off
    sendCommand("ATL0", 500); // Linefeeds off
    sendCommand("ATS1", 500); // Spaces on
    sendCommand("ATSP0", 500); // Auto protocol search (tries ISO 9141-2 on Jazz)
    // Wake up bus
    sendCommand("0100", 4000);
    return true;
}

void ObdClient::disconnect() {
    demo_ = false;
    serial_.closePort();
}

std::string ObdClient::sendCommand(const std::string& cmd, int timeout_ms) {
    if (!serial_.isOpen()) return "";
    serial_.writeData(cmd + "\r");
    return serial_.readUntilPrompt('>', timeout_ms);
}

std::vector<int> ObdClient::parseHexBytes(const std::string& raw, const std::string& expected_header) {
    std::vector<int> bytes;
    std::istringstream iss(raw);
    std::string token;
    while (iss >> token) {
        if (token.size() == 2 &&
            std::isxdigit(static_cast<unsigned char>(token[0])) &&
            std::isxdigit(static_cast<unsigned char>(token[1]))) {
            bytes.push_back(std::stoi(token, nullptr, 16));
        }
    }
    if (bytes.size() < 2) return {};

    // Verify response prefix e.g. "410C" -> 0x41 0x0C
    if (expected_header.size() == 4) {
        int h1 = std::stoi(expected_header.substr(0, 2), nullptr, 16);
        int h2 = std::stoi(expected_header.substr(2, 2), nullptr, 16);
        for (size_t i = 0; i + 1 < bytes.size(); ++i) {
            if (bytes[i] == h1 && bytes[i + 1] == h2) {
                return std::vector<int>(bytes.begin() + i + 2, bytes.end());
            }
        }
        return {};
    }
    return bytes;
}

void ObdClient::pollLiveSensors(std::vector<SensorValue>& sensors) {
    if (!isConnected()) return;

    if (demo_) {
        sim_tick_++;
        double wave = std::sin(sim_tick_ * 0.15);
        for (auto& s : sensors) {
            s.valid = true;
            if (s.id == "010C") s.value = 750.0 + 40.0 * wave;
            else if (s.id == "010D") s.value = 0.0;
            else if (s.id == "0105") s.value = 88.0 + 1.5 * wave;
            else if (s.id == "010F") s.value = 28.0;
            else if (s.id == "010B") s.value = 29.0 + 2.0 * wave;
            else if (s.id == "0111") s.value = 12.5;
            else if (s.id == "0104") s.value = 21.0 + 2.0 * wave;
            else if (s.id == "0106") s.value = 1.5 * wave;
            else if (s.id == "0107") s.value = 2.3;
            else if (s.id == "010E") s.value = 10.0 + 2.0 * wave;
            else if (s.id == "ATRV") s.value = 14.2;
        }
        return;
    }

    for (auto& s : sensors) {
        if (s.id == "ATRV") {
            std::string resp = sendCommand("ATRV", 1000);
            try {
                s.value = std::stod(resp);
                s.valid = true;
            } catch (...) {
                s.valid = false;
            }
            continue;
        }

        std::string resp = sendCommand(s.id, 1200);
        std::string hdr = "41" + s.id.substr(2, 2);
        auto b = parseHexBytes(resp, hdr);
        if (b.empty()) {
            s.valid = false;
            continue;
        }

        s.valid = true;
        if (s.id == "010C" && b.size() >= 2) s.value = ((b[0] * 256) + b[1]) / 4.0;
        else if (s.id == "010D") s.value = b[0];
        else if (s.id == "0105") s.value = b[0] - 40.0;
        else if (s.id == "010F") s.value = b[0] - 40.0;
        else if (s.id == "010B") s.value = b[0];
        else if (s.id == "0111") s.value = (b[0] * 100.0) / 255.0;
        else if (s.id == "0104") s.value = (b[0] * 100.0) / 255.0;
        else if (s.id == "0106") s.value = (b[0] - 128) * 100.0 / 128.0;
        else if (s.id == "0107") s.value = (b[0] - 128) * 100.0 / 128.0;
        else if (s.id == "010E") s.value = (b[0] / 2.0) - 64.0;
        else s.valid = false;
    }
}

std::string ObdClient::lookupDtcDescription(const std::string& code, Lang lang) {
    // Common Honda Jazz L13A6 codes + generic fallback
    if (code == "P0135") return lang == Lang::BG ? "Подгрев на първа ламбда сонда (Bank 1 Sensor 1)" : "O2 Sensor Heater Circuit (Bank 1 Sensor 1)";
    if (code == "P0141") return lang == Lang::BG ? "Подгрев на втора ламбда сонда (след катализатора)" : "O2 Sensor Heater Circuit (Bank 1 Sensor 2)";
    if (code == "P0401") return lang == Lang::BG ? "Недостатъчен поток през EGR клапана (често запушени канали при L13A6)" : "EGR Insufficient Flow Detected (common clogged EGR plate on L13A6)";
    if (code == "P0420") return lang == Lang::BG ? "Ниска ефективност на катализатора" : "Catalyst System Efficiency Below Threshold";
    if (code == "P0300") return lang == Lang::BG ? "Случайни прекъсвания на запалването (проверете 8-те бобини и свещи)" : "Random/Multiple Cylinder Misfire (check 8 coils & spark plugs)";
    if (code == "P0301" || code == "P0302" || code == "P0303" || code == "P0304")
        return lang == Lang::BG ? "Прекъсване на запалването в цилиндър (бобина/свещ/дюза)" : "Cylinder Misfire Detected (coil/spark plug/injector)";
    if (code == "P0171") return lang == Lang::BG ? "Бедна горивна смес (проверете за скъсан маркуч/вакуум)" : "System Too Lean (check vacuum leaks / fuel pressure)";

    return lang == Lang::BG
        ? "Стандартен OBD-II код. Проверете кода в сервизна таблица за Honda."
        : "Standard OBD-II fault code. Check Honda service manual.";
}

std::vector<DtcCode> ObdClient::readDtc() {
    std::vector<DtcCode> result;
    if (!isConnected()) return result;

    if (demo_) {
        result.push_back({
            "P0401",
            lookupDtcDescription("P0401", Lang::EN),
            lookupDtcDescription("P0401", Lang::BG)
        });
        return result;
    }

    std::string raw = sendCommand("03", 2500);
    std::istringstream iss(raw);
    std::vector<int> bytes;
    std::string tok;
    while (iss >> tok) {
        if (tok.size() == 2 && std::isxdigit((unsigned char)tok[0]) && std::isxdigit((unsigned char)tok[1])) {
            bytes.push_back(std::stoi(tok, nullptr, 16));
        }
    }

    // Find 0x43 (Mode 03 positive response)
    size_t start = bytes.size();
    for (size_t i = 0; i < bytes.size(); ++i) {
        if (bytes[i] == 0x43) { start = i + 1; break; }
    }

    const char prefixes[4] = {'P', 'C', 'B', 'U'};
    for (size_t i = start; i + 1 < bytes.size(); i += 2) {
        int b1 = bytes[i];
        int b2 = bytes[i + 1];
        if (b1 == 0 && b2 == 0) continue;

        char type = prefixes[(b1 >> 6) & 0x03];
        int d1 = (b1 >> 4) & 0x03;
        int d2 = b1 & 0x0F;
        std::ostringstream cs;
        cs << type << d1 << std::hex << std::uppercase << d2
           << std::setw(2) << std::setfill('0') << b2;
        std::string code = cs.str();

        result.push_back({
            code,
            lookupDtcDescription(code, Lang::EN),
            lookupDtcDescription(code, Lang::BG)
        });
    }
    return result;
}

bool ObdClient::clearDtc() {
    if (!isConnected()) return false;
    if (demo_) return true;
    std::string resp = sendCommand("04", 2500);
    return resp.find("44") != std::string::npos || resp.find("OK") != std::string::npos;
}