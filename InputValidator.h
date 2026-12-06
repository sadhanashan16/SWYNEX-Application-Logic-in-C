#ifndef INPUT_VALIDATOR_H
#define INPUT_VALIDATOR_H

#include "Task.h"

#include <cstddef>
#include <istream>
#include <string>

/**
 * @brief Centralizes strict input reading, sanitization, and domain validation.
 */
class InputValidator {
public:
    static std::string trim(const std::string& value);

    static int parseInt(const std::string& raw, const std::string& fieldName);
    static int validateMenuChoice(const std::string& raw, int minChoice, int maxChoice);
    static int validatePositiveId(const std::string& raw);
    static int validatePriority(const std::string& raw);
    static void validatePriorityValue(int priority);

    static std::string validateNonEmptyText(const std::string& raw,
                                            const std::string& fieldName,
                                            std::size_t maxLength = 120);
    static std::string validateDate(const std::string& raw);
    static TaskStatus validateStatusInput(const std::string& raw);

    static std::string readLine(std::istream& in, const std::string& prompt);
};

#endif // INPUT_VALIDATOR_H
