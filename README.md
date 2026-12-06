# VIRTOS

A small console-based **simulated operating system** in C++17, built for an OOP final project
(Group 6, Section C2B: Gary Mendoza Jr. and Ezekiel Emmanuel R. Baroja).

VIRTOS boots, asks you to log in, then gives you a shell. Every command you type is a *process*:
an object derived from `BaseProgram`, created by a factory and run through a base-class pointer.

## Building (Windows 10 or later)

### MSVC (Visual Studio 2022, with the "Desktop development with C++" workload and a Windows SDK)
```bat
cmake -S . -B build-msvc -G "Visual Studio 17 2022" -A x64
cmake --build build-msvc --config Release
build-msvc\Release\virtos.exe
```

### MinGW-w64 (for example, MSYS2 ucrt64)
```bash
cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-mingw
build-mingw/virtos.exe
```

### Self-test
`virtos_selftest` checks SHA-256, password hashing, the tokenizer, username rules, the sandbox (including links and junctions), hand-edited data files, and escape-code filtering:
```bash
ctest --test-dir build-mingw          # or run build-mingw/virtos_selftest.exe
```

VIRTOS keeps its data in a `virtos_root/` folder next to the executable. Delete that folder to start a fresh first boot.

## First run
1. VIRTOS prints its banner and creates `virtos_root/{system,home,public}`.
2. No accounts exist yet, so it asks for the **root** password (twice; each key shows as `*`).
3. The login prompt appears. Log in as `root`.
4. Only `pkg` is installed. Try `pkg list`, then `pkg install snake`.

## Command reference

| Command | Who | What it does |
|---|---|---|
| `help` | all | List the commands *you* can run, plus your installed programs |
| `history` | all | Commands typed since you logged in (cleared at each login) |
| `clear`, `whoami` | all | Clear the screen; show the current user |
| `logout` / `login` | all | End the session and return to the login screen |
| `shutdown` / `exit` | all | Turn VIRTOS off |
| `pwd`, `cd [dir]`, `ls [path]` | all | Navigate (`cd` with no argument goes home) |
| `tree [path]` | all | Draw folders as a tree (never shows what you may not read, never follows links) |
| `mkdir <dir>`, `touch <file>`, `cat <file>` | all | Create a folder, create or update a file, print a file |
| `cp [-r] <src> <dst>`, `mv <src> <dst>`, `rm [-r] <path>` | all | Copy (folders always recursively), move or delete |
| `useradd <name>`, `userdel <name>`, `elevate <name>` | root | Manage accounts |
| `passwd [name]` | all / root | Change your password (root can change anyone's) |
| `su <name>` | all | Switch user (root does not need the target's password) |
| `users` | all | List accounts |
| `download <url> <file>` | all | Download over HTTP(S) into the sandbox, with live progress. Ctrl+C cancels; the limit is 50 MB. |
| `pkg list` / `pkg install <p>` / `pkg remove <p>` | all | Package manager |
| `edit <file>` | if installed | Line editor: typed text appends a line; `:a <text>`, `:e <n>`, `:d <n>`, `:w`, `:q` (asks once if unsaved) |
| `clock [--tz +8]` | if installed | Live clock, local time or a UTC offset from -12 to +14 (e.g. `+5.5`); any key exits |
| `status` | if installed | Host OS, CPU, cores, RAM, uptime, user, programs; any key exits |
| `snake` | if installed | WASD or arrow keys; Q, Esc or Ctrl+C quits |

Put arguments with spaces in double quotes: `touch "my file.txt"`. Non-English names such as `café.txt` work.
Ctrl+C never closes VIRTOS: it quits the running app, cancels a download, or clears the line you are typing.

**Paths:** `/` is the VIRTOS root and `~` is your home. A normal user can read and write only their own `~`, and can only read `/`, `/home` and `/public`.
`/system` (which holds the password hashes) and other users' homes are root-only.
Anything that resolves outside `virtos_root/` (`..\..\..`, `C:\Windows`, links) is denied.

**Packages:** root installs are **global** (every user can run them). A normal user's installs are **local** (only that user can run them).

## Where each concept lives (for the defense)

| Concept | Where to look |
|---|---|
| **Encapsulation** | `User` (`include/users/User.h`): every field is private and reached through getters/setters. `BaseProgram` keeps its PID and name private. `FileSystem` hides all host-path handling behind virtual paths. |
| **Abstraction** | `BaseProgram::Run` is pure virtual. `PredefinedProgram` adds pure virtual `OnUpdate`/`OnRender`, and its `Run()` owns the loop (template method). |
| **Inheritance** | `RootUser : User`. `PredefinedProgram : BaseProgram`. `TextEditor`, `Clock`, `Status`, `Snake : PredefinedProgram`. Every `*Command : BaseProgram`. Every exception derives from `VirtosException : std::runtime_error`. |
| **Polymorphism** | `Shell::Execute` (`src/core/Shell.cpp`) builds a `std::unique_ptr<BaseProgram>` from the registry and calls `Run()` without knowing the real type. `UserManager` stores `User` and `RootUser` objects as `unique_ptr<User>`. `User::Role()` is overridden. `UsersCommand` uses `dynamic_cast`. `ProgressCallback` (`src/platform/Net.cpp`) implements the Windows COM interface `IBindStatusCallback`, so Windows calls our `OnProgress` through its own base pointer. |
| **Singleton** | `System`, `UserManager`, `FileSystem`, `PackageManager`: Meyers singletons (`static T& Instance()`) with copy and move deleted. |
| **Exception handling** | `include/core/Exceptions.h` defines the hierarchy. `Shell::Run` is the try/catch boundary, so no command can crash VIRTOS. The `download` worker thread passes its errors back with `std::exception_ptr`. |
| **Threads** | `DownloadCommand` (`src/programs/builtin/NetCommands.cpp`): a worker `std::thread` downloads while the main thread shows live progress and watches for Ctrl+C, then joins. The two threads share only `std::atomic` values (`Net::Progress`). |
| **Logout as a process** | `LogoutCommand` just calls `System::Logout()`. The shell loop notices and returns to the login screen. The shell has no special case for it. |

## Security notes
- Passwords are stored as `salt$SHA-256(salt + password)`. The salt and hash come from Windows CNG (`BCryptGenRandom`, `BCryptHash`), and hashes are compared in constant time.
- Password input is masked: each key shows as `*` (read key by key with `_getwch`), so the password never appears on screen.
- Every 3rd failed login waits 5 seconds. An unknown username takes as long to reject as a wrong password.
- Every path is canonicalized (`weakly_canonical`) and checked against the sandbox. Windows device names (`CON`, `NUL`, ...) are rejected.
- Usernames are restricted to 3 to 32 characters (`[A-Za-z0-9_]`), so they can't inject paths into `home/<name>`.
- All input is length-limited and uses `std::string`, never raw `char[]` buffers.
- `cat` and the editor show control characters from files as `?`, so file contents can't send escape codes to the terminal.
- Downloads are written to a `.part` file and renamed only on success, so a failed or cancelled download never damages an existing file.
- `users.dat`, `packages.dat` and saved editor files are written to a temp file and then renamed, so a crash never leaves them half-written.

## Exception hierarchy
```mermaid
classDiagram
    class runtime_error["std::runtime_error"]
    runtime_error <|-- VirtosException
    VirtosException <|-- AuthenticationException
    VirtosException <|-- PermissionDeniedException
    VirtosException <|-- FileSystemException
    VirtosException <|-- InvalidCommandException
    VirtosException <|-- ProgramNotInstalledException
    VirtosException <|-- NetworkException
```
Commands throw; `Shell::Run` catches `VirtosException` (and, as a safety net, `std::filesystem::filesystem_error`, `std::exception` and `...`), prints one clean line, and waits for the next command.

## Class diagram
```mermaid
classDiagram
    class User {
        -bool isRoot
        -string userName
        -string pass
        -int userID
        -string homeDir
        +IsRoot() bool
        +GetUserName() string
        +Role() string
    }
    class RootUser {
        +IsPasswordProtected() bool
        +Role() string
    }
    class BaseProgram {
        <<abstract>>
        -int processID
        -string processName
        +Run(args)*
    }
    class PredefinedProgram {
        <<abstract>>
        +Run(args)
        +OnUpdate()*
        +OnRender()*
    }
    User <|-- RootUser
    BaseProgram <|-- PredefinedProgram
    BaseProgram <|-- LsCommand
    BaseProgram <|-- LogoutCommand
    BaseProgram <|-- PkgCommand
    BaseProgram <|-- DownloadCommand
    PredefinedProgram <|-- TextEditor
    PredefinedProgram <|-- Clock
    PredefinedProgram <|-- Status
    PredefinedProgram <|-- Snake
    Shell o-- BaseProgram : creates and runs
    UserManager o-- User : owns
```
Only a few command classes are shown. The rest follow the same `LsCommand` pattern.

## Program flow
```mermaid
flowchart TD
    A([Start]) --> B[System::Boot]
    B --> C{First launch?}
    C -- yes --> D[Create root account]
    C -- no --> E[Ask credentials]
    D --> E
    E --> F{Valid?}
    F -- no --> G[Not Authorized] --> E
    F -- yes --> H[VIRTOS home]
    H --> I[Wait for command]
    I --> J{Valid?}
    J -- no --> K[Invalid command] --> I
    J -- yes --> L[Run process] --> M{Logged out?}
    M -- no --> I
    M -- yes --> E
```

## Project layout
```
VIRTOS/
├── main.cpp                 boot → first launch → login loop → shell
├── CMakeLists.txt
├── include/                 headers (src/ mirrors this tree)
│   ├── core/                System, Shell, Exceptions
│   ├── users/               User, RootUser, UserManager
│   ├── fs/                  FileSystem (sandbox + permissions)
│   ├── programs/            BaseProgram, PredefinedProgram, PackageManager
│   │   ├── builtin/         shell, file, user, network and pkg commands
│   │   └── apps/            TextEditor, Clock, Status, Snake
│   └── platform/            all Win32 code: Console, Crypto, Net, SysInfo
├── src/
├── tests/selftest.cpp
├── docs/                    PLAN.md, DEMO.md
├── .clang-format            one code style for everyone
└── .editorconfig            UTF-8, LF, 4-space indents
```

Code style is set in `.clang-format`. Visual Studio and VS Code apply it on format (Ctrl+K, Ctrl+D in VS).

## Troubleshooting
- **MSVC: "No CMAKE_CXX_COMPILER could be found" or `windows.h` not found.** The Windows SDK is missing. Open the Visual Studio Installer, choose *Modify*, and tick a *Windows 11 SDK* (or Windows 10 SDK) under *Individual components*.
- **MinGW: `BCryptHash` not declared.** Use a current MSYS2 toolchain; CMake already sets `_WIN32_WINNT` to Windows 10.
- **Boxes or `?` instead of `├──` or non-English letters.** Use Windows Terminal, or pick a console font that has those characters (e.g. Cascadia Mono).
- **Start over.** Close VIRTOS and delete `virtos_root/` next to `virtos.exe`; the next start is a first boot.
