#ifndef TASK_H
#define TASK_H

#include <sstream>
#include <stdexcept>
#include <string>

/**
 * @brief Custom exception for input and domain validation failures.
 */
class ValidationException : public std::invalid_argument {
public:
    explicit ValidationException(const std::string& message)
        : std::invalid_argument(message) {}
};

/**
 * @brief Custom exception thrown when attempting to add a duplicate task ID.
 */
class DuplicateTaskException : public std::invalid_argument {
public:
    explicit DuplicateTaskException(int id)
        : std::invalid_argument("Task with ID " + std::to_string(id) + " already exists.") {}
};

/**
 * @brief Custom exception thrown when a requested task ID does not exist.
 */
class TaskNotFoundException : public std::runtime_error {
public:
    explicit TaskNotFoundException(int id)
        : std::runtime_error("Task with ID " + std::to_string(id) + " was not found.") {}
};

/**
 * @brief Custom exception thrown when file persistence or parsing fails.
 */
class StorageException : public std::runtime_error {
public:
    explicit StorageException(const std::string& message)
        : std::runtime_error(message) {}
};

/**
 * @brief Custom exception thrown when standard input reaches EOF unexpectedly.
 */
class InputEofException : public std::runtime_error {
public:
    InputEofException()
        : std::runtime_error("Input stream ended (EOF).") {}
};

/**
 * @brief Lifecycle states for a workflow task.
 */
enum class TaskStatus {
    Pending = 1,
    InProgress = 2,
    Completed = 3
};

inline std::string statusToString(TaskStatus status) {
    switch (status) {
        case TaskStatus::Pending:
            return "Pending";
        case TaskStatus::InProgress:
            return "In Progress";
        case TaskStatus::Completed:
            return "Completed";
        default:
            throw ValidationException("Unknown task status value.");
    }
}

inline TaskStatus statusFromInt(int value) {
    switch (value) {
        case 1:
            return TaskStatus::Pending;
        case 2:
            return TaskStatus::InProgress;
        case 3:
            return TaskStatus::Completed;
        default:
            throw ValidationException("Status must be 1 (Pending), 2 (In Progress), or 3 (Completed).");
    }
}

inline TaskStatus statusFromString(const std::string& text) {
    if (text == "Pending" || text == "PENDING" || text == "pending") {
        return TaskStatus::Pending;
    }
    if (text == "In Progress" || text == "IN PROGRESS" || text == "in progress" ||
        text == "InProgress" || text == "in_progress") {
        return TaskStatus::InProgress;
    }
    if (text == "Completed" || text == "COMPLETED" || text == "completed") {
        return TaskStatus::Completed;
    }
    throw ValidationException("Unrecognized status text: '" + text + "'.");
}

inline std::string priorityLabel(int priority) {
    switch (priority) {
        case 1:
            return "1 (Low)";
        case 2:
            return "2 (Normal)";
        case 3:
            return "3 (Medium)";
        case 4:
            return "4 (High)";
        case 5:
            return "5 (Critical)";
        default:
            throw ValidationException("Priority must be between 1 and 5.");
    }
}

/**
 * @brief Represents a single task inside the Task & Workflow Manager.
 */
struct Task {
    int id;
    std::string title;
    std::string description;
    int priority;
    std::string dueDate;
    TaskStatus status;

    Task()
        : id(0), priority(1), status(TaskStatus::Pending) {}

    Task(int taskId,
         const std::string& taskTitle,
         const std::string& taskDescription,
         int taskPriority,
         const std::string& taskDueDate,
         TaskStatus taskStatus)
        : id(taskId),
          title(taskTitle),
          description(taskDescription),
          priority(taskPriority),
          dueDate(taskDueDate),
          status(taskStatus) {}
};

#endif // TASK_H
