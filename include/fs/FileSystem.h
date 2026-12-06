#pragma once
#include <filesystem>
#include <string>
#include <vector>

// Demonstrates: Singleton pattern + Encapsulation (all host-path handling and the sandbox live here).
// User-facing paths are virtual: "/" is virtos_root, "~" is the current user's home.
class FileSystem {
public:
    static FileSystem& Instance();
    FileSystem(const FileSystem&) = delete;
    FileSystem& operator=(const FileSystem&) = delete;
    FileSystem(FileSystem&&) = delete;
    FileSystem& operator=(FileSystem&&) = delete;

    void Init(const std::filesystem::path& rootDir);
    std::filesystem::path HomeOf(const std::string& userName) const { return root / "home" / userName; }

    // Turns user input into a canonical host path; throws if it leaves the sandbox.
    std::filesystem::path Resolve(const std::string& input) const;
    // Per-user rules: own home read/write, "/", "/home", "/public" read-only, root everything.
    void CheckAccess(const std::filesystem::path& p, bool write) const;
    std::filesystem::path ResolveRead(const std::string& input) const;
    std::filesystem::path ResolveWrite(const std::string& input) const;

    std::string ToVirtual(const std::filesystem::path& p) const;
    std::string PromptPath() const;

    void ResetCwd();  // go to the current user's home
    void ChangeDir(const std::string& input);

    std::vector<std::string> List(const std::string& input) const;
    std::vector<std::string> Tree(const std::string& input) const;  // one line per entry, already drawn
    void MakeDir(const std::string& input);
    void Touch(const std::string& input);
    std::string ReadText(const std::string& input) const;
    void WriteText(const std::string& input, const std::string& content);
    void Copy(const std::string& from, const std::string& to);
    void Move(const std::string& from, const std::string& to);
    void Remove(const std::string& input, bool recursive);

    // Throws if p is, or contains, a symlink/junction (they could point outside the sandbox).
    void RejectLinks(const std::filesystem::path& p) const;

    // Write to a temp file then rename, so a crash never leaves a half-written file.
    static void WriteAtomic(const std::filesystem::path& file, const std::string& content);

private:
    FileSystem() = default;
    bool IsInside(const std::filesystem::path& p) const;
    void GuardProtected(const std::filesystem::path& p) const;
    std::filesystem::path Destination(const std::filesystem::path& src, const std::string& to) const;
    void FixCwd();

    std::filesystem::path root;
    std::filesystem::path cwd;
};
