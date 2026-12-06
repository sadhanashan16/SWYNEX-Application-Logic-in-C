#include "InputValidator.h"
#include "Task.h"
#include "TaskManager.h"

#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

template <typename ValidatorFn>
auto promptUntilValid(const std::string& prompt, ValidatorFn validator)
    -> decltype(validator(std::string())) {
    while (true) {
        const std::string raw = InputValidator::readLine(std::cin, prompt);
        try {
            return validator(raw);
        } catch (const ValidationException& ex) {
            std::cout << "[Validation Error] " << ex.what() << " Please try again.\n";
        }
    }
}

std::string fitColumn(const std::string& text, std::size_t width) {
    if (text.size() <= width) {
        return text;
    }
    if (width <= 3) {
        return text.substr(0, width);
    }
    return text.substr(0, width - 3) + "...";
}

void printMenu() {
    std::cout << "\n========================================\n"
              << "      TASK & WORKFLOW MANAGER\n"
              << "========================================\n"
              << "1. Add Task\n"
              << "2. Update Task Status\n"
              << "3. Delete Task\n"
              << "4. View All Tasks\n"
              << "5. Save & Reload from File\n"
              << "0. Exit\n"
              << "----------------------------------------\n";
}

void handleAddTask(TaskManager& manager) {
    std::cout << "\n--- Add New Task ---\n";
    const int suggestedId = manager.suggestNextId();

    const int id = promptUntilValid(
        "Enter Task ID (positive integer, suggested " + std::to_string(suggestedId) + "): ",
        [](const std::string& raw) { return InputValidator::validatePositiveId(raw); });

    if (manager.hasTask(id)) {
        throw DuplicateTaskException(id);
    }

    const std::string title = promptUntilValid(
        "Enter Title: ",
        [](const std::string& raw) {
            return InputValidator::validateNonEmptyText(raw, "Title", 80);
        });

    const std::string description = promptUntilValid(
        "Enter Description: ",
        [](const std::string& raw) {
            return InputValidator::validateNonEmptyText(raw, "Description", 250);
        });

    const int priority = promptUntilValid(
        "Enter Priority (1=Low, 2=Normal, 3=Medium, 4=High, 5=Critical): ",
        [](const std::string& raw) { return InputValidator::validatePriority(raw); });

    const std::string dueDate = promptUntilValid(
        "Enter Due Date (YYYY-MM-DD): ",
        [](const std::string& raw) { return InputValidator::validateDate(raw); });

    const TaskStatus status = promptUntilValid(
        "Enter Initial Status (1=Pending, 2=In Progress, 3=Completed): ",
        [](const std::string& raw) { return InputValidator::validateStatusInput(raw); });

    manager.addTask(Task(id, title, description, priority, dueDate, status));
    std::cout << "[Success] Task #" << id << " ('" << title << "') added.\n";
}

void handleUpdateStatus(TaskManager& manager) {
    std::cout << "\n--- Update Task Status ---\n";
    if (manager.getAllTasks().empty()) {
        std::cout << "No tasks available to update.\n";
        return;
    }

    const int id = promptUntilValid(
        "Enter Task ID to update: ",
        [](const std::string& raw) { return InputValidator::validatePositiveId(raw); });

    const Task& existing = manager.getTask(id);
    std::cout << "Current task: '" << existing.title << "' [Status: "
              << statusToString(existing.status) << "]\n";

    const TaskStatus newStatus = promptUntilValid(
        "Enter New Status (1=Pending, 2=In Progress, 3=Completed): ",
        [](const std::string& raw) { return InputValidator::validateStatusInput(raw); });

    manager.updateTaskStatus(id, newStatus);
    std::cout << "[Success] Task #" << id << " status updated to "
              << statusToString(newStatus) << ".\n";
}

void handleDeleteTask(TaskManager& manager) {
    std::cout << "\n--- Delete Task ---\n";
    if (manager.getAllTasks().empty()) {
        std::cout << "No tasks available to delete.\n";
        return;
    }

    const int id = promptUntilValid(
        "Enter Task ID to delete: ",
        [](const std::string& raw) { return InputValidator::validatePositiveId(raw); });

    manager.deleteTask(id);
    std::cout << "[Success] Task #" << id << " deleted.\n";
}

void handleViewAllTasks(const TaskManager& manager) {
    std::cout << "\n--- All Tasks ---\n";
    const std::vector<Task>& tasks = manager.getAllTasks();
    if (tasks.empty()) {
        std::cout << "No tasks found. Use option 1 to add a task.\n";
        return;
    }

    std::cout << std::left
              << std::setw(6) << "ID"
              << std::setw(14) << "Status"
              << std::setw(14) << "Priority"
              << std::setw(12) << "Due Date"
              << std::setw(24) << "Title"
              << "Description\n";
    std::cout << std::string(96, '-') << '\n';

    int pendingCount = 0;
    int inProgressCount = 0;
    int completedCount = 0;

    for (std::size_t i = 0; i < tasks.size(); ++i) {
        const Task& task = tasks[i];
        switch (task.status) {
            case TaskStatus::Pending:
                ++pendingCount;
                break;
            case TaskStatus::InProgress:
                ++inProgressCount;
                break;
            case TaskStatus::Completed:
                ++completedCount;
                break;
        }

        std::cout << std::left
                  << std::setw(6) << task.id
                  << std::setw(14) << statusToString(task.status)
                  << std::setw(14) << priorityLabel(task.priority)
                  << std::setw(12) << task.dueDate
                  << std::setw(24) << fitColumn(task.title, 22)
                  << fitColumn(task.description, 32) << '\n';
    }

    std::cout << std::string(96, '-') << '\n'
              << "Total: " << tasks.size()
              << " | Pending: " << pendingCount
              << " | In Progress: " << inProgressCount
              << " | Completed: " << completedCount << '\n';
}

void handleSaveAndReload(TaskManager& manager) {
    std::cout << "\n--- Save & Reload ---\n";
    manager.saveAndReload();
    std::cout << "[Success] Saved and reloaded " << manager.getAllTasks().size()
              << " task(s) from '" << manager.getStorageFile() << "'.\n";
}

} // namespace

int main() {
    TaskManager manager("tasks_data.txt");

    try {
        manager.loadIfFileExists();
        if (!manager.getAllTasks().empty()) {
            std::cout << "[Info] Loaded " << manager.getAllTasks().size()
                      << " existing task(s) from '" << manager.getStorageFile() << "'.\n";
        }
    } catch (const StorageException& ex) {
        std::cout << "[Storage Warning] Could not load existing data: " << ex.what()
                  << "\nStarting with an empty task list.\n";
    }

    bool running = true;
    while (running) {
        printMenu();
        try {
            const std::string rawChoice = InputValidator::readLine(std::cin, "Enter your choice (0-5): ");
            const int choice = InputValidator::validateMenuChoice(rawChoice, 0, 5);

            switch (choice) {
                case 1:
                    handleAddTask(manager);
                    break;
                case 2:
                    handleUpdateStatus(manager);
                    break;
                case 3:
                    handleDeleteTask(manager);
                    break;
                case 4:
                    handleViewAllTasks(manager);
                    break;
                case 5:
                    handleSaveAndReload(manager);
                    break;
                case 0:
                    try {
                        manager.saveToFile();
                        std::cout << "[Info] Tasks saved to '" << manager.getStorageFile() << "'.\n";
                    } catch (const StorageException& ex) {
                        std::cout << "[Storage Error] Failed to save on exit: " << ex.what() << '\n';
                    }
                    std::cout << "Exiting Task & Workflow Manager. Goodbye!\n";
                    running = false;
                    break;
            }
        } catch (const InputEofException&) {
            std::cout << "\n[Info] Input stream closed (EOF). Exiting safely.\n";
            running = false;
        } catch (const std::invalid_argument& ex) {
            std::cout << "[Input Error] " << ex.what() << '\n';
        } catch (const std::runtime_error& ex) {
            std::cout << "[Runtime Error] " << ex.what() << '\n';
        } catch (const std::exception& ex) {
            std::cout << "[Unexpected Error] " << ex.what() << '\n';
        }
    }

    return 0;
}
