#include "InputValidator.h"

#include <cctype>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) {
    switch (month) {
        case 1:
        case 3:
        case 5:
        case 7:
        case 8:
        case 10:
        case 12:
            return 31;
        case 4:
        case 6:
        case 9:
        case 11:
            return 30;
        case 2:
            return isLeapYear(year) ? 29 : 28;
        default:
            return 0;
    }
}

bool isDigitChar(char ch) {
    return std::isdigit(static_cast<unsigned char>(ch)) != 0;
}

} // namespace

std::string InputValidator::trim(const std::string& value) {
    std::size_t start = 0;
    while (start < value.size() &&
           std::isspace(static_cast<unsigned char>(value[start])) != 0) {
        ++start;
    }

    std::size_t end = value.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        --end;
    }

    return value.substr(start, end - start);
}

int InputValidator::parseInt(const std::string& raw, const std::string& fieldName) {
    const std::string trimmed = trim(raw);
    if (trimmed.empty()) {
        throw ValidationException(fieldName + " cannot be empty.");
    }

    std::size_t parsedChars = 0;
    long long parsedValue = 0;
    try {
        parsedValue = std::stoll(trimmed, &parsedChars, 10);
    } catch (const std::invalid_argument&) {
        throw ValidationException(fieldName + " must be a valid integer (received '" + trimmed + "').");
    } catch (const std::out_of_range&) {
        throw ValidationException(fieldName + " is out of integer range.");
    }

    if (parsedChars != trimmed.size()) {
        throw ValidationException(fieldName + " contains unexpected characters (received '" + trimmed + "').");
    }

    if (parsedValue < std::numeric_limits<int>::min() ||
        parsedValue > std::numeric_limits<int>::max()) {
        throw ValidationException(fieldName + " is outside the supported 32-bit integer range.");
    }

    return static_cast<int>(parsedValue);
}

int InputValidator::validateMenuChoice(const std::string& raw, int minChoice, int maxChoice) {
    const int choice = parseInt(raw, "Menu choice");
    if (choice < minChoice || choice > maxChoice) {
        throw ValidationException(
            "Menu choice must be between " + std::to_string(minChoice) +
            " and " + std::to_string(maxChoice) + ".");
    }
    return choice;
}

int InputValidator::validatePositiveId(const std::string& raw) {
    const int id = parseInt(raw, "Task ID");
    if (id <= 0) {
        throw ValidationException("Task ID must be a positive integer greater than 0.");
    }
    return id;
}

void InputValidator::validatePriorityValue(int priority) {
    if (priority < 1 || priority > 5) {
        throw ValidationException("Priority must be between 1 (Low) and 5 (Critical).");
    }
}

int InputValidator::validatePriority(const std::string& raw) {
    const int priority = parseInt(raw, "Priority");
    validatePriorityValue(priority);
    return priority;
}

std::string InputValidator::validateNonEmptyText(const std::string& raw,
                                                 const std::string& fieldName,
                                                 std::size_t maxLength) {
    const std::string trimmed = trim(raw);
    if (trimmed.empty()) {
        throw ValidationException(fieldName + " cannot be empty.");
    }

    for (std::size_t i = 0; i < trimmed.size(); ++i) {
        if (std::iscntrl(static_cast<unsigned char>(trimmed[i])) != 0) {
            throw ValidationException(fieldName + " contains unsupported control characters.");
        }
    }

    if (trimmed.size() > maxLength) {
        throw ValidationException(
            fieldName + " exceeds maximum length of " + std::to_string(maxLength) + " characters.");
    }

    return trimmed;
}

std::string InputValidator::validateDate(const std::string& raw) {
    const std::string trimmed = trim(raw);
    if (trimmed.empty()) {
        throw ValidationException("Due date cannot be empty. Expected format: YYYY-MM-DD.");
    }

    if (trimmed.size() != 10 || trimmed[4] != '-' || trimmed[7] != '-') {
        throw ValidationException("Invalid date format '" + trimmed + "'. Expected YYYY-MM-DD.");
    }

    for (std::size_t i = 0; i < trimmed.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!isDigitChar(trimmed[i])) {
            throw ValidationException("Date '" + trimmed + "' must contain numeric digits in YYYY-MM-DD format.");
        }
    }

    const int year = std::stoi(trimmed.substr(0, 4));
    const int month = std::stoi(trimmed.substr(5, 2));
    const int day = std::stoi(trimmed.substr(8, 2));

    if (year < 1900 || year > 2100) {
        throw ValidationException("Year must be between 1900 and 2100.");
    }
    if (month < 1 || month > 12) {
        throw ValidationException("Month must be between 01 and 12.");
    }

    const int maxDay = daysInMonth(year, month);
    if (day < 1 || day > maxDay) {
        throw ValidationException(
            "Invalid day " + std::to_string(day) + " for " +
            trimmed.substr(0, 7) + " (valid range: 01-" + std::to_string(maxDay) + ").");
    }

    return trimmed;
}

TaskStatus InputValidator::validateStatusInput(const std::string& raw) {
    const std::string trimmed = trim(raw);
    if (trimmed.empty()) {
        throw ValidationException("Status cannot be empty. Enter 1 (Pending), 2 (In Progress), or 3 (Completed).");
    }

    bool looksNumeric = true;
    for (std::size_t i = 0; i < trimmed.size(); ++i) {
        if (i == 0 && (trimmed[i] == '-' || trimmed[i] == '+') && trimmed.size() > 1) {
            continue;
        }
        if (!isDigitChar(trimmed[i])) {
            looksNumeric = false;
            break;
        }
    }

    if (looksNumeric) {
        const int value = parseInt(trimmed, "Status");
        return statusFromInt(value);
    }

    return statusFromString(trimmed);
}

std::string InputValidator::readLine(std::istream& in, const std::string& prompt) {
    if (!prompt.empty()) {
        std::cout << prompt << std::flush;
    }

    std::string line;
    if (!std::getline(in, line)) {
        if (in.eof()) {
            throw InputEofException();
        }
        in.clear();
        throw std::runtime_error("Stream read error while reading user input.");
    }

    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.pop_back();
    }

    return line;
}
