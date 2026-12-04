#pragma once
#include "serial_port.hpp"
#include "i18n.hpp"
#include <string>
#include <vector>

struct SensorValue {
    std::string id;
    const char* name_en;
    const char* name_bg;
    const char* desc_en;
    const char* desc_bg;
    const char* unit;
    double value = 0.0;
    bool valid = false;
};

struct DtcCode {
    std::string code;
    std::string meaning_en;
    std::string meaning_bg;
};

class ObdClient {
public:
    bool connect(const std::string& port, int baud, Lang lang);
    void disconnect();
    bool isConnected() const { return ecu_connected_ && serial_.isOpen(); }
    const std::string& lastError() const { return last_error_; }

    void pollLiveSensors(std::vector<SensorValue>& sensors);
    std::vector<DtcCode> readDtc();
    bool clearDtc();

    static std::vector<SensorValue> createDefaultSensors();

private:
    SerialPort serial_;
    bool ecu_connected_ = false;
    std::string last_error_;

    std::string sendCommand(const std::string& cmd, int timeout_ms = 2000);
    std::vector<int> parseHexBytes(const std::string& raw, const std::string& expected_header);
    std::string lookupDtcDescription(const std::string& code, Lang lang);
};
