#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

#include "Task.h"

#include <string>
#include <vector>

/**
 * @brief Manages task lifecycle operations, uniqueness constraints, and file persistence.
 */
class TaskManager {
public:
    explicit TaskManager(const std::string& storageFile = "tasks_data.txt");

    void addTask(const Task& task);
    void updateTaskStatus(int id, TaskStatus newStatus);
    void deleteTask(int id);

    bool hasTask(int id) const;
    const Task& getTask(int id) const;
    const std::vector<Task>& getAllTasks() const;
    int suggestNextId() const;

    void saveToFile() const;
    void loadFromFile();
    void loadIfFileExists();
    void saveAndReload();

    const std::string& getStorageFile() const;

private:
    std::vector<Task> tasks_;
    std::string storageFile_;

    int findIndexById(int id) const;
    static void validateTaskFields(const Task& task);
    static std::string serializeTask(const Task& task);
    static Task deserializeTask(const std::string& line, std::size_t lineNumber);
};

#endif // TASK_MANAGER_H
