// src/serial_port_linux.cpp
#include "serial_port.hpp"
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#include <cstring>

static speed_t mapBaud(int baud) {
    switch (baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        default: return B38400;
    }
}

SerialPort::~SerialPort() {
    closePort();
}

bool SerialPort::openPort(const std::string& device, int baudrate) {
    closePort();
    fd_ = ::open(device.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd_ < 0) return false;

    struct termios tty{};
    if (tcgetattr(fd_, &tty) != 0) {
        closePort();
        return false;
    }

    speed_t spd = mapBaud(baudrate);
    cfsetospeed(&tty, spd);
    cfsetispeed(&tty, spd);

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | PARODD | CSTOPB | CRTSCTS);

    tty.c_iflag &= ~(IXON | IXOFF | IXANY | IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 1;

    if (tcsetattr(fd_, TCSANOW, &tty) != 0) {
        closePort();
        return false;
    }
    tcflush(fd_, TCIOFLUSH);
    return true;
}

void SerialPort::closePort() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

bool SerialPort::writeData(const std::string& data) {
    if (fd_ < 0) return false;
    ssize_t written = ::write(fd_, data.data(), data.size());
    return written == static_cast<ssize_t>(data.size());
}

std::string SerialPort::readUntilPrompt(char prompt, int timeout_ms) {
    if (fd_ < 0) return "";
    std::string buffer;
    char ch;
    int elapsed = 0;
    const int step_ms = 20;

    while (elapsed < timeout_ms) {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(fd_, &set);

        struct timeval tv{};
        tv.tv_sec = 0;
        tv.tv_usec = step_ms * 1000;

        int rv = select(fd_ + 1, &set, nullptr, nullptr, &tv);
        if (rv > 0) {
            ssize_t n = ::read(fd_, &ch, 1);
            if (n > 0) {
                if (ch == prompt) break;
                buffer.push_back(ch);
            }
        } else {
            elapsed += step_ms;
        }
    }
    return buffer;
}