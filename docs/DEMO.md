# VIRTOS 5-minute demo script

**Before you start**
- Delete `virtos_root/` next to `virtos.exe` so the demo begins with a first boot.
- Run it in Windows Terminal or cmd, not an IDE output pane.
- Have internet for step 7.

## 1. First boot (about 30 s)
```
virtos.exe
```
- Point out the banner and the "First launch detected" message. Set the root password (for example `toor`); each key shows as `*`.
- Log in as `root`. Point out the `#` prompt.
- *Say:* "Boot runs `System::Instance().Boot()`, which is a singleton. The root account is a `RootUser`, which derives from `User`."

## 2. Only `pkg` exists (about 30 s)
```
help
snake                 -> "snake is not installed"   (ProgramNotInstalledException)
pkg list
pkg install status
pkg install clock
status                -> any key exits
```
- *Say:* "Every command is a `BaseProgram`. The shell calls `Run()` through a base pointer, which is polymorphism."

## 3. Create a normal user (about 45 s)
```
useradd bob           (password: pw12)
users
cat /system/users.dat
```
- Show that the file holds only `salt$hash` values and never the password.
- `logout`. Point out that logout is just another process, and we are back at login.

## 4. Permission denied (about 45 s)
Log in as `bob` and point out the `$` prompt. Optionally type a wrong password first to show "Not Authorized".
```
whoami
cat /system/users.dat     -> permission denied
ls /home/root             -> permission denied
cd ..\..\..               -> path is outside the VIRTOS sandbox
cd C:\Windows             -> host paths are not allowed
useradd eve               -> this command requires root
foo                       -> Invalid command
```
- *Say:* "Each of these is a custom exception. The shell catches it, so VIRTOS never crashes."

## 5. Local vs. global installs (about 45 s)
```
pkg list                  -> status and clock show [global] because root installed them
pkg install snake         -> "installed for bob only"
pkg install edit
pkg list                  -> snake and edit show [local]
pkg remove status         -> denied: global, only root can remove it
```

## 6. Apps (about 60 s)
```
snake                     -> play briefly, then Q
clock --tz +8             -> any key exits
edit notes.txt
  hello from VIRTOS
  :w
  :q
cat notes.txt
tree /                    -> root's home and /system show "(permission denied)"
```
- *Say:* "Snake, Clock, Status and the editor are all `PredefinedProgram`s. The base class owns the loop, and each app only overrides `OnUpdate` and `OnRender`."

## 7. Download on a thread (about 30 s)
```
download https://example.com page.html
download https://speed.cloudflare.com/__down?bytes=30000000 big.bin
                          -> live "KB of KB (%)" progress; press Ctrl+C -> "download failed: cancelled"
ls                        -> page.html only: a cancelled download leaves nothing behind
```
- *Say:* "A worker `std::thread` downloads while the main thread shows progress and watches for Ctrl+C. Errors come back through `std::exception_ptr`."

## 8. Wrap-up (about 15 s)
```
history
logout
```
Log in as `root` and run `pkg list`. Bob's local `snake` does **not** appear for root. Then run `shutdown`.

---

## Likely questions at the defense

**Where is polymorphism, exactly?**
`Shell::Execute` in `src/core/Shell.cpp`. It holds a `std::unique_ptr<BaseProgram>` and calls `Run()`, and the real class (`LsCommand`, `Snake`, ...) decides what happens. A second example: `User::Role()` is overridden by `RootUser`.

**Why is `PredefinedProgram` abstract if it already has `Run()`?**
`Run()` is the fixed loop (render, update, sleep); `OnUpdate()` and `OnRender()` are pure virtual. This is the Template Method pattern: the base class owns *when* things happen, and subclasses own *what* happens.

**Why singletons, and how do you stop copies?**
There is exactly one system, user list, file system and package list. Each uses `static T& Instance()` (a Meyers singleton: created on first use, thread-safe since C++11), with the constructor private and copy/move deleted.

**How are passwords stored?**
As `salt$sha256(salt + password)`. The 16-byte salt comes from `BCryptGenRandom` and the hash from `BCryptHash` (Windows CNG), and the comparison takes the same time no matter where the bytes differ (`Crypto::ConstantTimeEquals`). See `src/platform/Crypto.cpp`.

**How does the sandbox stop `..\..\Windows`?**
`FileSystem::Resolve` in `src/fs/FileSystem.cpp` turns every path into a canonical one (`weakly_canonical`) and rejects anything not under `virtos_root`. It also rejects `:` (drive letters), Windows device names like `CON`, and links or junctions.

**What if a command throws something unexpected?**
`Shell::Run` catches `VirtosException`, then `filesystem_error`, then any `std::exception`, then `...`. Every error prints one line and the shell keeps going.

**Is `logout` special?**
No. `LogoutCommand` is an ordinary `BaseProgram` that calls `System::Logout()`. The shell loop sees that no one is logged in and returns to the login screen.

**What does the thread share, and is it safe?**
Only `Net::Progress` (bytes received, total, a cancel flag) and a `done` flag, all `std::atomic`. The main thread `join()`s the worker before reading its result.
