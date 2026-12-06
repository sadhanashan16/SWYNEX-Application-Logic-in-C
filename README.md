# Task & Workflow Manager (C++17)

**Internship Task 3 — Application Logic in C++** (`SWYNEX-Application-Logic-in-C`)

A resilient, modular console **Task & Workflow Manager** written in modern C++17. Extending earlier task scheduling concepts, this application emphasizes strict input validation, structured exception handling, clean modular architecture, and persistent file storage (`tasks_data.txt`).

---

## Features

- **Menu-Driven Console Interface**
  1. **Add Task** — Create a task with a unique positive ID, title, description, priority (`1` Low – `5` Critical), due date (`YYYY-MM-DD`), and status (`Pending`, `In Progress`, `Completed`).
  2. **Update Task Status** — Transition any existing task between `Pending`, `In Progress`, and `Completed`.
  3. **Delete Task** — Remove a task by ID with missing-ID protection.
  4. **View All Tasks** — Render a formatted summary table with per-status totals.
  5. **Save & Reload from File** — Persist tasks to `tasks_data.txt` and reload them with full record validation.
  0. **Exit** — Automatically save current tasks and exit cleanly.

---

## Architecture & File Layout

```text
SWYNEX-Application-Logic-in-C/
├── Task.h               # Task entity, TaskStatus enum, and custom exception hierarchy
├── InputValidator.h     # Declaration of strict input parsing and validation utilities
├── InputValidator.cpp   # Implementation of whitespace, integer, date, text, and stream validation
├── TaskManager.h        # TaskManager class declaration (CRUD + persistence API)
├── TaskManager.cpp      # Implementation of task operations, escaping, and file I/O
├── main.cpp             # Console UI loop, menu dispatch, and top-level exception handling
├── .gitignore           # Ignores compiled binaries and runtime files
└── README.md            # Project documentation and build instructions
```

### Module Responsibilities

- **`Task.h`**: Defines `Task`, `TaskStatus`, formatting helpers (`statusToString`, `statusFromInt`, `statusFromString`, `priorityLabel`), and custom exceptions:
  - `ValidationException` & `DuplicateTaskException` (derive from `std::invalid_argument`)
  - `TaskNotFoundException`, `StorageException`, & `InputEofException` (derive from `std::runtime_error`)
- **`InputValidator`**: Isolates all raw `std::istream` reading and validation logic from business logic.
- **`TaskManager`**: Enforces domain invariants (ID uniqueness, valid task fields) and manages escaped pipe-delimited serialization (`ID|Title|Description|Priority|DueDate|Status`) to `tasks_data.txt`.
- **`main.cpp`**: Drives the interactive menu loop and catches exceptions cleanly so invalid inputs never crash the program.

---

## Input Validation & Error-Handling Strategy

1. **Zero Infinite `std::cin` Loops**:
   All console inputs are read line-by-line via `std::getline` inside `InputValidator::readLine`. Numeric tokens are parsed with `std::stoll` and verified for full-string consumption (rejecting inputs like `"1abc"` or `"2.5"`) and 32-bit `int` bounds. If EOF is reached, `InputEofException` triggers a graceful shutdown.
2. **Strict Domain Validation**:
   - **Menu Choices**: Validated against `[0, 5]`.
   - **Task IDs**: Must be strictly positive integers (`> 0`); duplicates throw `DuplicateTaskException`, and lookups for missing IDs throw `TaskNotFoundException`.
   - **Text Fields (Title / Description)**: Trimmed, checked to reject empty/whitespace-only strings, control characters, and oversized lengths.
   - **Priority**: Restricted to integers `1` through `5`.
   - **Due Dates**: Validated against `YYYY-MM-DD` with year bounds (`1900–2100`), month bounds (`01–12`), and exact calendar days per month including leap-year rules for February.
3. **Structured `try / catch` & Safe File Persistence**:
   - `TaskManager::loadFromFile()` parses and validates every line into a temporary `std::vector<Task>` before swapping state, reporting exact line numbers via `StorageException` if `tasks_data.txt` is malformed.
   - Pipe (`|`) and backslash (`\`) characters inside task titles or descriptions are escaped on write and unescaped on read.

---

## Build & Run

Compile all `.cpp` source files with strict compiler warnings enabled:

```bash
g++ -std=c++17 -Wall -Wextra -Werror main.cpp InputValidator.cpp TaskManager.cpp -o task_manager.exe
```

Run on **Windows (PowerShell / CMD)**:

```powershell
.\task_manager.exe
```

Run on **Linux / macOS**:

```bash
g++ -std=c++17 -Wall -Wextra -Werror main.cpp InputValidator.cpp TaskManager.cpp -o task_manager
./task_manager
```
