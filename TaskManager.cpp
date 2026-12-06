#include "TaskManager.h"
#include "InputValidator.h"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace {

std::string escapeField(const std::string& input) {
    std::string escaped;
    escaped.reserve(input.size());
    for (std::size_t i = 0; i < input.size(); ++i) {
        const char ch = input[i];
        if (ch == '\\' || ch == '|') {
            escaped.push_back('\\');
        }
        escaped.push_back(ch);
    }
    return escaped;
}

std::vector<std::string> splitEscapedFields(const std::string& line, std::size_t lineNumber) {
    std::vector<std::string> fields;
    std::string current;
    bool escaping = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (escaping) {
            if (ch != '\\' && ch != '|') {
                throw StorageException(
                    "Corrupted escape sequence on line " + std::to_string(lineNumber) + ".");
            }
            current.push_back(ch);
            escaping = false;
        } else if (ch == '\\') {
            escaping = true;
        } else if (ch == '|') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    if (escaping) {
        throw StorageException(
            "Dangling escape character on line " + std::to_string(lineNumber) + ".");
    }

    fields.push_back(current);
    return fields;
}

} // namespace

TaskManager::TaskManager(const std::string& storageFile)
    : storageFile_(storageFile) {}

void TaskManager::validateTaskFields(const Task& task) {
    if (task.id <= 0) {
        throw ValidationException("Task ID must be a positive integer greater than 0.");
    }
    InputValidator::validateNonEmptyText(task.title, "Title");
    InputValidator::validateNonEmptyText(task.description, "Description", 250);
    InputValidator::validatePriorityValue(task.priority);
    InputValidator::validateDate(task.dueDate);
    statusToString(task.status);
}

int TaskManager::findIndexById(int id) const {
    for (std::size_t i = 0; i < tasks_.size(); ++i) {
        if (tasks_[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool TaskManager::hasTask(int id) const {
    return findIndexById(id) != -1;
}

const Task& TaskManager::getTask(int id) const {
    const int idx = findIndexById(id);
    if (idx < 0) {
        throw TaskNotFoundException(id);
    }
    return tasks_[static_cast<std::size_t>(idx)];
}

const std::vector<Task>& TaskManager::getAllTasks() const {
    return tasks_;
}

int TaskManager::suggestNextId() const {
    int maxId = 0;
    for (std::size_t i = 0; i < tasks_.size(); ++i) {
        if (tasks_[i].id > maxId) {
            maxId = tasks_[i].id;
        }
    }
    return maxId + 1;
}

void TaskManager::addTask(const Task& task) {
    validateTaskFields(task);
    if (hasTask(task.id)) {
        throw DuplicateTaskException(task.id);
    }
    tasks_.push_back(task);
}

void TaskManager::updateTaskStatus(int id, TaskStatus newStatus) {
    const int idx = findIndexById(id);
    if (idx < 0) {
        throw TaskNotFoundException(id);
    }
    statusToString(newStatus);
    tasks_[static_cast<std::size_t>(idx)].status = newStatus;
}

void TaskManager::deleteTask(int id) {
    const int idx = findIndexById(id);
    if (idx < 0) {
        throw TaskNotFoundException(id);
    }
    tasks_.erase(tasks_.begin() + idx);
}

std::string TaskManager::serializeTask(const Task& task) {
    std::ostringstream oss;
    oss << task.id << '|'
        << escapeField(task.title) << '|'
        << escapeField(task.description) << '|'
        << task.priority << '|'
        << task.dueDate << '|'
        << static_cast<int>(task.status);
    return oss.str();
}

Task TaskManager::deserializeTask(const std::string& line, std::size_t lineNumber) {
    const std::vector<std::string> fields = splitEscapedFields(line, lineNumber);
    if (fields.size() != 6) {
        throw StorageException(
            "Malformed record on line " + std::to_string(lineNumber) +
            ": expected 6 fields, found " + std::to_string(fields.size()) + ".");
    }

    try {
        const int id = InputValidator::validatePositiveId(fields[0]);
        const std::string title = InputValidator::validateNonEmptyText(fields[1], "Title");
        const std::string description = InputValidator::validateNonEmptyText(fields[2], "Description", 250);
        const int priority = InputValidator::validatePriority(fields[3]);
        const std::string dueDate = InputValidator::validateDate(fields[4]);
        const TaskStatus status = InputValidator::validateStatusInput(fields[5]);

        return Task(id, title, description, priority, dueDate, status);
    } catch (const ValidationException& ex) {
        throw StorageException(
            "Invalid data on line " + std::to_string(lineNumber) + ": " + ex.what());
    }
}

void TaskManager::saveToFile() const {
    std::ofstream out(storageFile_.c_str(), std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        throw StorageException("Unable to open '" + storageFile_ + "' for writing.");
    }

    out << "# SWYNEX Task & Workflow Manager Data (ID|Title|Description|Priority|DueDate|Status)\n";
    for (std::size_t i = 0; i < tasks_.size(); ++i) {
        out << serializeTask(tasks_[i]) << '\n';
    }

    out.flush();
    if (out.fail()) {
        throw StorageException("I/O error occurred while writing to '" + storageFile_ + "'.");
    }
}

void TaskManager::loadFromFile() {
    std::ifstream in(storageFile_.c_str(), std::ios::in);
    if (!in.is_open()) {
        throw StorageException("Unable to open '" + storageFile_ + "' for reading.");
    }

    std::vector<Task> loaded;
    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(in, line)) {
        ++lineNumber;
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.pop_back();
        }
        const std::string trimmed = InputValidator::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }

        Task parsed = deserializeTask(line, lineNumber);
        for (std::size_t i = 0; i < loaded.size(); ++i) {
            if (loaded[i].id == parsed.id) {
                throw StorageException(
                    "Duplicate task ID " + std::to_string(parsed.id) +
                    " found on line " + std::to_string(lineNumber) + ".");
            }
        }
        loaded.push_back(parsed);
    }

    if (in.bad()) {
        throw StorageException("I/O error occurred while reading '" + storageFile_ + "'.");
    }

    tasks_.swap(loaded);
}

void TaskManager::loadIfFileExists() {
    std::ifstream probe(storageFile_.c_str(), std::ios::in);
    if (!probe.is_open()) {
        return;
    }
    probe.close();
    loadFromFile();
}

void TaskManager::saveAndReload() {
    saveToFile();
    loadFromFile();
}

const std::string& TaskManager::getStorageFile() const {
    return storageFile_;
}
