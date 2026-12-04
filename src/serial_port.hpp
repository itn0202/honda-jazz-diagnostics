// src/serial_port.hpp
#pragma once
#include <string>

class SerialPort {
public:
    SerialPort() = default;
    ~SerialPort();

    bool openPort(const std::string& device, int baudrate);
    void closePort();
    bool isOpen() const { return fd_ >= 0; }

    bool writeData(const std::string& data);
    std::string readUntilPrompt(char prompt = '>', int timeout_ms = 2500);

private:
    int fd_ = -1;
};