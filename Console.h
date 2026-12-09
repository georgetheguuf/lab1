#pragma once

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>

struct EndOfInput {};

class Console {
    std::ofstream logFile{"lab2-actions.log", std::ios::app};

public:
    bool ready() const { return logFile.good(); }

    void log(const std::string& message) {
        logFile << message << std::endl;
        if (!logFile) throw std::ios_base::failure("Ошибка записи журнала");
    }

    std::string line(const std::string& prompt) {
        std::cout << prompt;
        std::string value;
        if (!std::getline(std::cin, value)) {
            log("Конец ввода: " + prompt);
            throw EndOfInput{};
        }
        std::ostringstream entry;
        entry << prompt << std::quoted(value);
        log(entry.str());
        return value;
    }

    std::string name(const std::string& prompt) {
        while (true) {
            std::string value = line(prompt);
            if (value.find_first_not_of(" \t\r") != std::string::npos &&
                value.find('\r') == std::string::npos &&
                value.find('\0') == std::string::npos) return value;
            invalid();
        }
    }

    template <typename T>
    T number(const std::string& prompt, T minimum, T maximum) {
        while (true) {
            std::istringstream input(line(prompt));
            input >> std::ws;
            if constexpr (std::is_unsigned_v<T>) {
                if (input.peek() == '-') {
                    invalid();
                    continue;
                }
            }
            T value{};
            if (input >> value && (input >> std::ws).eof() &&
                value >= minimum && value <= maximum) return value;
            invalid();
        }
    }

    void result(const std::string& message) {
        log(message);
        std::cout << message << '\n';
    }

    void invalid() { result("Некорректный ввод. Повторите."); }
};
