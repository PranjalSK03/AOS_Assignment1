

# Assignment 2 - POSIX Shell Implementation

This project is a **mini-shell implementation** written in C++. It mimics basic UNIX shell functionality including command execution, directory handling, redirection, pipelines, history management, auto-completion, and signal handling.


## 📂 File Structure

```
2025201079_Assignment2/
│── main.cpp               # Entry point of the program
│── headers.h              # Header file with includes & function declarations
│── cmd.cpp                # Core command execution
│── tokenize.cpp           # Splits user input into tokens
│── change_dir.cpp         # Implements 'cd' command
│── list_command.cpp       # Implements 'ls'-like functionality
│── search.cpp             # Implements search inside directories
│── file_handling.cpp      # File utility helpers
│── redirection.cpp        # Input/output redirection handling
│── pipeline.cpp           # Handles command pipelines with '|'
│── history.cpp            # Manages command history
│── history.txt            # Stores persistent history
│── command_completion.cpp # Implements tab auto-completion
│── prog_info.cpp          # Displays shell/program info
│── signal_handlers.cpp    # Handles signals (Ctrl+C, Ctrl+Z, etc.)
│── nonMyShell.cpp         # Executes external (non-built-in) commands
│── makefile               # Build instructions
```

---

## ⚙️ Flow of Execution

1. **Program Start (main.cpp)**

   * Initializes environment (home directory, history loading).
   * Displays the custom shell prompt (user\@system\:cwd\$).
   * Waits for user input.

2. **Tokenization (tokenize.cpp)**

   * Input string is split into tokens (command + arguments).
   * Handles quotes, multiple spaces, etc.

3. **Command Identification (cmd.cpp)**

   * Checks if the command is **built-in** (`cd`, `history`, `ls`, etc.) or **external** (`gcc`, `cat`, etc.).
   * Routes execution to the corresponding module.

4. **Built-in Commands**

   * `cd` → handled by **change\_dir.cpp** (updates current working directory).
   * `ls` → handled by **list\_command.cpp** (lists files with permissions).
   * `history` → handled by **history.cpp** (reads/writes `history.txt`).
   * `search` → handled by **search.cpp** (finds files/directories).
   * `pinfo` → handled by **prog\_info.cpp** (displays program/system details).

5. **External Commands**

   * Passed to **nonMyShell.cpp** → uses `fork() + execvp()` to run system commands.

6. **Redirection & Pipelines**

   * **redirection.cpp** → handles `>`, `<`, `>>`.
   * **pipeline.cpp** → splits commands by `|` and connects them using `pipe()` and multiple `fork()`.

7. **History Management**

   * **history.cpp** logs commands into `history.txt`.
   * On startup, history is loaded, and on exit, updated.

8. **Auto-completion**

   * **command\_completion.cpp** → provides suggestions when pressing `Tab`.

9. **Signal Handling**
    * `Ctrl+D` (EOF) → exits shell

   * **signal\_handlers.cpp** → custom handlers for signals like:

     * `Ctrl+C` (SIGINT) → stops running command but keeps shell alive.
     * `Ctrl+Z` (SIGTSTP) → suspends processes.

---

## 📝 Command-wise Implementation

### 1. `cd [dir]`

* Implemented in **change\_dir.cpp**.
* Uses `chdir()` to update working directory.
* Handles edge cases: `cd` (go to home), `cd -` (previous directory).

### 2. `ls`

* Implemented in **list\_command.cpp**.
* Uses `opendir()` + `readdir()` to list files.
* Displays permissions using `stat()` (like `-rw-r--r--`).

### 3. `history`

* Implemented in **history.cpp**.
* Reads/writes commands from `history.txt`.
* Provides options like clearing history.

### 4. `search <filename>`

* Implemented in **search.cpp**.
* Traverses directories recursively using `opendir()` and `readdir()`.

### 5. Redirection (`>`, `<`, `>>`)

* Implemented in **redirection.cpp**.
* Uses `dup2()` to redirect `stdin`/`stdout` to files.

### 6. Pipelines (`|`)

* Implemented in **pipeline.cpp**.
* Splits commands on `|`.
* Creates multiple processes with `pipe()` and connects outputs to inputs.

### 7. External Commands

* Implemented in **nonMyShell.cpp**.
* Uses `fork()` + `execvp()` to run system commands like `cat`, `grep`, etc.

### 8. Auto-completion (Tab)

* Implemented in **command\_completion.cpp**.
* Uses readline library hooks to suggest possible commands.

### 9. Signal Handling

* Implemented in **signal\_handlers.cpp**.
* Handles interrupts gracefully, prevents shell from closing on Ctrl+C.

### 10. Program Info

* Implemented in **prog\_info.cpp**.
* Prints shell name, author info, etc.

---

## 🔨 Compilation & Run

```bash
make clean    #clean previous files
make          # builds executable (myshell)
./myshell     # run the shell
```

---

## ✅ Features Implemented

* Command parsing & execution.
* Built-in commands (`cd`, `ls`, `search`, `history`).
* Support for external commands (`execvp`).
* Input/output redirection.
* Pipelines (`|`).
* Persistent command history.
* Tab-based auto-completion.
* Signal handling for robustness.

---

