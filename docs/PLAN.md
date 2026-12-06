# VIRTOS rebuild plan

## Scope
- One Windows console app (C++17, CMake): login screen, then a shell.
- Every shell command is a process: a `BaseProgram` subclass built from a registry and run through a base pointer.
- Interactive apps (`edit`, `clock`, `status`, `snake`) derive from `PredefinedProgram` and use its `OnUpdate`/`OnRender` loop.
- Four singletons: `System`, `UserManager`, `FileSystem`, `PackageManager`.
- Custom exception hierarchy under `VirtosException`; the shell catches everything, so a bad command never crashes VIRTOS.
- Sandboxed file system in `virtos_root/` next to the exe, with per-user permissions.
- Accounts stored as salted SHA-256 (Windows CNG), masked password input, lockout delay after 3 failures.
- Package manager: only `pkg` on first boot; root installs are global, user installs are local.
- `download` over HTTP(S) on a worker thread, with live progress and Ctrl+C cancel.
- All Win32 code lives in `platform/`.

## Classes

| Class | Base | File | Shows |
|---|---|---|---|
| `VirtosException` + 6 subclasses | `std::runtime_error` | `include/core/Exceptions.h` | Exception handling, inheritance |
| `System` | none | `core/System.*` | Singleton, encapsulation |
| `Shell` | none | `core/Shell.*` | Polymorphism (factory registry, `unique_ptr<BaseProgram>`) |
| `User` | none | `users/User.h` | Encapsulation, base for inheritance |
| `RootUser` | `User` | `users/RootUser.h` | Inheritance, polymorphism (`Role()`) |
| `UserManager` | none | `users/UserManager.*` | Singleton, polymorphic storage |
| `FileSystem` | none | `fs/FileSystem.*` | Singleton, encapsulation (sandbox) |
| `BaseProgram` | none (abstract) | `programs/BaseProgram.h` | Abstraction |
| `PredefinedProgram` | `BaseProgram` (abstract) | `programs/PredefinedProgram.*` | Abstraction, inheritance (template method) |
| `PackageManager` | none | `programs/PackageManager.*` | Singleton |
| `Help/History/Clear/Whoami/Logout/ShutdownCommand` | `BaseProgram` | `programs/builtin/ShellCommands.*` | Polymorphism |
| `Pwd/Cd/Ls/Tree/Mkdir/Touch/Cat/Cp/Mv/RmCommand` | `BaseProgram` | `programs/builtin/FileCommands.*` | Polymorphism |
| `Useradd/Userdel/Passwd/Su/Elevate/UsersCommand` | `BaseProgram` | `programs/builtin/UserCommands.*` | Polymorphism, exceptions |
| `DownloadCommand` | `BaseProgram` | `programs/builtin/NetCommands.*` | Polymorphism, threads |
| `PkgCommand` | `BaseProgram` | `programs/builtin/PkgCommand.*` | Polymorphism |
| `TextEditor`, `Clock`, `Status`, `Snake` | `PredefinedProgram` | `programs/apps/*` | Inheritance, polymorphism |
| `Console`, `Crypto`, `Net`, `SysInfo` (namespaces) | none | `platform/*` | Abstraction (platform isolation) |
| `ProgressCallback` | `IBindStatusCallback` (Windows COM) | `src/platform/Net.cpp` | Polymorphism (Windows calls our override) |

## Assumptions and decisions
- **Commands are grouped into 5 builtin files** (`ShellCommands`, `FileCommands`, `UserCommands`, `NetCommands`, `PkgCommand`) instead of one file per command. Each command is still its own class. This avoids about 40 near-empty files.
- **Virtual paths:** `/` is `virtos_root`, `~` is your home. Leading `/` or `\` always means VIRTOS root, never the host drive. Any `:` in a path is rejected, so `C:\...` and `file:stream` are blocked.
- **Permissions:** a normal user can read and write their own home, and can only read `/`, `/home` (to list it) and `/public`. `/system` and other homes are root-only. Root can access everything.
- **Protected paths:** `/`, top-level folders (`/system`, `/home`, `/public`) and home folders cannot be removed or moved, even by root. `userdel` removes a home folder. You also can't remove or move the folder you are in (like Unix refusing `rm -r .`), and an empty path (`""`) is an error.
- **Usernames** are stored lowercase (login is case-insensitive). The rules are 3 to 32 characters: letters, digits or `_`. Windows device names (`con`, `nul`, `com1`, ...) are not allowed, because they can't be folder names.
- **The built-in `root` account** can't be deleted (and there is no demote command), so a root account always exists.
- **Passwords** must be at least 4 characters and are shown as `*` while typed (Backspace works). Stored as `salt$sha256(salt+password)`, with a 16-byte random salt.
- **Lockout:** every 3rd failed login waits 5 seconds.
- **su:** root switches without a password. Other users must enter the target's password. `logout` after `su` goes back to the login screen; sessions are not stacked.
- **login** is an alias for `logout`, and `exit` is an alias for `shutdown`. Any user may shut down.
- **pkg catalog:** `pkg`, `edit`, `clock`, `status`, `snake`. `download` and the file and user commands are built-ins, not packages.
- **Ctrl+C** never kills VIRTOS. In `clock`, `status` and `snake` it quits the app. At a line prompt it cancels the line you are typing. During `download` it cancels the download. At a password prompt it cancels the entry. VIRTOS re-enables Ctrl+C at startup in case the launcher disabled it.
- **Editor:** plain text appends a line. `:a <text>` also appends, `:e <n>` asks for new text, `:d <n>` deletes, `:w` saves atomically, `:q` warns once if there are unsaved changes.
- **Limits:** input lines are at most 1024 characters, paths 512, URLs 2048, 64 arguments, `cat`/`edit` files 1 MB, and the editor 10,000 lines.
- **Links and junctions are refused.** Any path that goes through a symlink or junction inside the sandbox is denied. `cp`, `rm -r` and `userdel` also refuse any folder tree that contains one. MinGW's `std::filesystem` doesn't treat junctions as links, so without this check `rm -r` would delete files outside the sandbox (found in Phase 4 testing; the self-test now covers it).
- **Data files can be hand-edited.** `users.dat` and `packages.dat` accept Windows (CRLF) line endings and skip malformed lines. `packages.dat` entries for unknown programs or users are dropped, and `pkg` is restored if it's missing.
- **Non-English text:** console input is read as Unicode (`ReadConsoleW`, `_getwch`) and stored as UTF-8, so names like `café.txt` or `日本` and passwords like `pässwörd` work.
- **Downloads** show live progress (KB received, and a percentage when the server sends a size). Ctrl+C cancels a download, and anything over 50 MB is stopped. Files download to `<name>.part` and are renamed only on success, so a failed or cancelled download never leaves half a file or damages an existing one.
- **`cat` and the editor** show control characters (such as ESC) as `?`, so a file can't clear the screen or fake a prompt.
- **Download errors** are reported in plain words (no such server, 404, timeout, bad or expired certificate). Invalid certificates are refused.
- **history** keeps up to 100 commands and is cleared at each login, so one user never sees another's commands. Passwords are never in it, because they're typed at separate prompts.
- **tree** applies the same read permissions as `ls` folder by folder (it shows `(permission denied)` instead of descending), never follows links, and stops at 500 entries.
- Skipped optional item: `system/config` (nothing needed configuring).

## Phases
- [x] Phase 1: skeleton, CMake, platform `Console`, exception hierarchy, `System` singleton, folder creation
- [x] Phase 2: `User`, `RootUser`, `UserManager`, `Crypto` (CNG salt + SHA-256 + constant-time compare), `users.dat`, first-launch root, login loop with lockout
- [x] Phase 3: `BaseProgram`, registry/factory, quoted tokenizer, try/catch shell loop, `help`/`clear`/`whoami`/`logout`/`shutdown`, `$`/`#` prompt
- [x] Phase 4: `FileSystem` sandbox + permissions, `pwd cd ls mkdir touch cat cp mv rm [-r]`
- [x] Phase 5: `useradd userdel passwd su elevate users`, root-only checks
- [x] Phase 6: `PackageManager`, `packages.dat`, `pkg list/install/remove`, global vs. local installs
- [x] Phase 7: `PredefinedProgram` loop, then `status`, `clock --tz`, `edit`, `snake`
- [x] Phase 8: `Net` (urlmon + a progress callback), `download` on a worker thread with live progress, Ctrl+C cancel, a 50 MB cap, `.part` files, URL and sandbox checks
- [x] Phase 9: hardening (reserved device names, Ctrl+C handler, protected dirs, input limits, atomic saves, no raw `char[]`, escape-code filtering, OOP notes on every header), the self-test target, and the spec acceptance checklist passing 21/21 on both compilers
- [x] Phase 10: README (command reference, OOP map, exception and class diagrams, troubleshooting), DEMO (5-minute script plus likely defense questions), this plan; added the optional `history` and `tree` commands

## Verification status
- Both compilers build with zero warnings: MinGW-w64 g++ (MSYS2 ucrt64) with `-Wall -Wextra -Wpedantic`, and MSVC 2022 with `/W4 /permissive-`. `virtos_selftest` passes on both.
- The spec's acceptance checklist passes 21/21 on both builds.
- The DEMO script was run end to end in a real console.
- Scripted end-to-end sessions passed: first boot, login, "Not Authorized" plus the delay, the permission matrix, traversal blocking, global vs. local pkg, the editor, an HTTPS download, `su`, and `userdel` self-protection.
- Interactive behavior was tested in a real console window with a key-injection test driver. That covered password stars and Backspace, non-English input, snake (a bot that steers to the food: eating, growing, game over), "any key" exits, download progress and cancel, and Ctrl+C in the shell, the editor, snake, clock and passwd.
