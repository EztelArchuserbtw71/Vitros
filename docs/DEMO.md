# VIRTOS 5-minute demo script

Before you start, delete `virtos_root/` next to the exe so the demo begins with a first boot.
Run the demo in a real console window (Windows Terminal or cmd), not an IDE output pane.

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
Log in as `bob`. Point out the `$` prompt.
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
```
- *Say:* "Snake, Clock, Status and the editor are all `PredefinedProgram`s. The base class owns the loop, and each app only overrides `OnUpdate` and `OnRender`."

## 7. Download on a thread (about 20 s)
```
download https://example.com page.html
ls
```
- *Say:* "A worker `std::thread` downloads while the main thread shows the spinner. Errors come back through `std::exception_ptr`."

## 8. Wrap-up (about 15 s)
```
logout
```
Log in as `root` and run `pkg list`. Bob's local `snake` does **not** appear for root. Then run `shutdown`.
