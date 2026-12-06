#include "fs/FileSystem.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iterator>
#include <sstream>

#include "core/Exceptions.h"
#include "core/StringUtil.h"
#include "core/System.h"
#include "platform/SysInfo.h"
#include "users/User.h"

namespace fs = std::filesystem;

namespace {
constexpr size_t kMaxPathInput = 512;
constexpr std::uintmax_t kMaxReadBytes = 1024 * 1024;

// p is inside base (or equal to it) after both are canonical.
bool IsWithin(const fs::path& p, const fs::path& base) {
    fs::path rel = p.lexically_relative(base);
    return !rel.empty() && *rel.begin() != "..";
}

std::vector<std::string> LowerParts(const fs::path& rel) {
    std::vector<std::string> parts;
    for (const auto& part : rel)
        if (!part.empty() && part != ".") parts.push_back(ToLower(part.u8string()));
    return parts;
}
}  // namespace

FileSystem& FileSystem::Instance() {
    static FileSystem instance;
    return instance;
}

void FileSystem::Init(const fs::path& rootDir) {
    root = fs::canonical(rootDir);
    cwd = root;
}

bool FileSystem::IsInside(const fs::path& p) const {
    return IsWithin(p, root);
}

fs::path FileSystem::Resolve(const std::string& input) const {
    if (input.empty()) throw FileSystemException("empty path");
    if (input.size() > kMaxPathInput) throw FileSystemException("path too long");
    for (unsigned char c : input) {
        if (c == ':') throw PermissionDeniedException("permission denied: host paths are not allowed");
        if (c < 0x20 || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|')
            throw FileSystemException("invalid character in path");
    }

    fs::path base = cwd;
    std::string rest = input;
    if (!rest.empty() && (rest[0] == '/' || rest[0] == '\\')) {
        base = root;  // strip the slashes: on Windows root / "/x" would jump to the drive root
        size_t start = rest.find_first_not_of("/\\");
        rest = start == std::string::npos ? "" : rest.substr(start);
    } else if (!rest.empty() && rest[0] == '~' && (rest.size() == 1 || rest[1] == '/' || rest[1] == '\\')) {
        base = HomeOf(System::Instance().CurrentUser().GetUserName());
        rest = rest.size() > 2 ? rest.substr(2) : "";
    }

    fs::path rel;
    try {
        rel = fs::u8path(rest);
    } catch (const std::exception&) {  // bytes that aren't valid UTF-8 (only possible with piped input)
        throw FileSystemException("invalid characters in path");
    }
    if (rel.has_root_name() || rel.has_root_directory())
        throw PermissionDeniedException("permission denied: host paths are not allowed");
    for (const auto& part : rel)
        if (IsReservedDeviceName(part.stem().u8string()))
            throw FileSystemException("reserved device name: " + part.u8string());

    // weakly_canonical resolves "..", "." and links, so traversal tricks show up as "outside root".
    fs::path full = fs::weakly_canonical(base / rel);
    if (!full.has_filename() && full.has_relative_path()) full = full.parent_path();  // drop trailing slash
    if (!IsInside(full)) throw PermissionDeniedException("permission denied: path is outside the VIRTOS sandbox");
    // MinGW's weakly_canonical does not resolve junctions, so check each component ourselves.
    for (fs::path q = full; q != root && q.has_relative_path(); q = q.parent_path())
        if (SysInfo::IsLinkOrJunction(q))
            throw PermissionDeniedException("permission denied: " + ToVirtual(q) + " is a link or junction");
    return full;
}

void FileSystem::CheckAccess(const fs::path& p, bool write) const {
    const User& user = System::Instance().CurrentUser();
    if (user.IsRoot()) return;

    auto parts = LowerParts(p.lexically_relative(root));
    bool ok = false;
    if (parts.empty())
        ok = !write;  // "/"
    else if (parts[0] == "public")
        ok = !write;  // shared, read-only
    else if (parts[0] == "home")
        ok = parts.size() == 1 ? !write : parts[1] == user.GetUserName();
    // everything else (e.g. /system with the password hashes) is root-only
    if (!ok) throw PermissionDeniedException("permission denied: " + ToVirtual(p));
}

fs::path FileSystem::ResolveRead(const std::string& input) const {
    fs::path p = Resolve(input);
    CheckAccess(p, false);
    return p;
}

fs::path FileSystem::ResolveWrite(const std::string& input) const {
    fs::path p = Resolve(input);
    CheckAccess(p, true);
    return p;
}

std::string FileSystem::ToVirtual(const fs::path& p) const {
    fs::path rel = p.lexically_relative(root);
    if (rel.empty() || rel == ".") return "/";
    return "/" + rel.generic_u8string();
}

std::string FileSystem::PromptPath() const {
    fs::path home = HomeOf(System::Instance().CurrentUser().GetUserName());
    if (IsWithin(cwd, home)) {
        fs::path rel = cwd.lexically_relative(home);
        return rel == "." ? "~" : "~/" + rel.generic_u8string();
    }
    return ToVirtual(cwd);
}

void FileSystem::ResetCwd() {
    cwd = HomeOf(System::Instance().CurrentUser().GetUserName());
    fs::create_directories(cwd);
    cwd = fs::canonical(cwd);
}

void FileSystem::FixCwd() {
    if (!fs::exists(cwd)) ResetCwd();
}

void FileSystem::ChangeDir(const std::string& input) {
    if (input.empty()) return ResetCwd();
    fs::path p = ResolveRead(input);
    if (!fs::is_directory(p)) throw FileSystemException("not a directory: " + input);
    cwd = p;
}

std::vector<std::string> FileSystem::List(const std::string& input) const {
    fs::path p = ResolveRead(input.empty() ? "." : input);
    if (!fs::exists(p)) throw FileSystemException("no such file or directory: " + input);
    if (!fs::is_directory(p)) return {p.filename().u8string()};

    std::vector<std::string> names;
    for (const auto& entry : fs::directory_iterator(p))
        names.push_back(entry.path().filename().u8string() + (entry.is_directory() ? "/" : ""));
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<std::string> FileSystem::Tree(const std::string& input) const {
    constexpr std::size_t kMaxLines = 500;
    constexpr int kMaxDepth = 12;
    fs::path start = ResolveRead(input.empty() ? "." : input);
    if (!fs::exists(start)) throw FileSystemException("no such file or directory: " + input);
    if (!fs::is_directory(start)) throw FileSystemException("not a directory: " + input);

    std::vector<std::string> lines{input.empty() ? "." : input};
    std::function<void(const fs::path&, const std::string&, int)> walk = [&](const fs::path& dir,
                                                                             const std::string& indent, int depth) {
        std::vector<fs::directory_entry> entries(fs::directory_iterator(dir), fs::directory_iterator{});
        std::sort(entries.begin(), entries.end(),
                  [](const auto& a, const auto& b) { return a.path().filename() < b.path().filename(); });
        for (std::size_t i = 0; i < entries.size(); ++i) {
            if (lines.size() >= kMaxLines) {
                lines.push_back(indent + "... (stopped after " + std::to_string(kMaxLines) + " entries)");
                return;
            }
            const fs::path& p = entries[i].path();
            bool last = i + 1 == entries.size();
            bool link = SysInfo::IsLinkOrJunction(p);  // listed, never followed: it could lead outside
            bool isDir = !link && entries[i].is_directory();
            bool allowed = true;
            if (isDir) {
                try {
                    CheckAccess(p, false);  // same rules as ls: no peeking into other homes or /system
                } catch (const PermissionDeniedException&) {
                    allowed = false;
                }
            }
            lines.push_back(indent + (last ? "└── " : "├── ") + p.filename().u8string() + (isDir ? "/" : "") +
                            (link ? "  (link, not followed)" : "") + (allowed ? "" : "  (permission denied)"));
            if (isDir && allowed && depth < kMaxDepth) walk(p, indent + (last ? "    " : "│   "), depth + 1);
        }
    };
    walk(start, "", 1);
    return lines;
}

void FileSystem::MakeDir(const std::string& input) {
    fs::path p = ResolveWrite(input);
    if (fs::exists(p)) throw FileSystemException("already exists: " + input);
    fs::create_directories(p);
}

void FileSystem::Touch(const std::string& input) {
    fs::path p = ResolveWrite(input);
    if (fs::exists(p)) {
        fs::last_write_time(p, fs::file_time_type::clock::now());
        return;
    }
    std::ofstream f(p);
    if (!f) throw FileSystemException("cannot create file: " + input);
}

std::string FileSystem::ReadText(const std::string& input) const {
    fs::path p = ResolveRead(input);
    if (!fs::exists(p)) throw FileSystemException("no such file: " + input);
    if (!fs::is_regular_file(p)) throw FileSystemException("not a file: " + input);
    if (fs::file_size(p) > kMaxReadBytes) throw FileSystemException("file too large (max 1 MB)");
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

void FileSystem::WriteText(const std::string& input, const std::string& content) {
    fs::path p = ResolveWrite(input);
    if (fs::is_directory(p)) throw FileSystemException("is a directory: " + input);
    WriteAtomic(p, content);
}

void FileSystem::RejectLinks(const fs::path& p) const {
    auto refuse = [&](const fs::path& link) {
        throw PermissionDeniedException("permission denied: " + ToVirtual(link) + " is a link or junction");
    };
    if (SysInfo::IsLinkOrJunction(p)) refuse(p);
    if (!fs::is_directory(p)) return;
    // We throw on seeing a link, before the iterator could step inside it.
    for (const auto& entry : fs::recursive_directory_iterator(p))
        if (SysInfo::IsLinkOrJunction(entry.path())) refuse(entry.path());
}

// Root, top-level folders and home folders can only go away through userdel.
void FileSystem::GuardProtected(const fs::path& p) const {
    auto parts = LowerParts(p.lexically_relative(root));
    if (parts.size() <= 1 || (parts[0] == "home" && parts.size() == 2))
        throw PermissionDeniedException("permission denied: " + ToVirtual(p) + " is a protected directory");
    if (IsWithin(cwd, p))  // like Unix refusing "rm -r ."
        throw FileSystemException("cannot remove or move the directory you are in (cd out of it first)");
}

fs::path FileSystem::Destination(const fs::path& src, const std::string& to) const {
    fs::path dst = Resolve(to);
    if (fs::is_directory(dst)) dst /= src.filename();
    CheckAccess(dst, true);
    if (fs::is_directory(src) && IsWithin(dst, src))
        throw FileSystemException("cannot copy or move a directory into itself");
    return dst;
}

void FileSystem::Copy(const std::string& from, const std::string& to) {
    fs::path src = ResolveRead(from);
    if (!fs::exists(src)) throw FileSystemException("no such file or directory: " + from);
    fs::path dst = Destination(src, to);
    if (src == dst) throw FileSystemException("source and destination are the same");
    RejectLinks(src);  // copying through a link would read files outside the sandbox
    if (fs::is_directory(src))
        fs::copy(src, dst, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    else
        fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
}

void FileSystem::Move(const std::string& from, const std::string& to) {
    fs::path src = ResolveWrite(from);
    if (!fs::exists(src)) throw FileSystemException("no such file or directory: " + from);
    GuardProtected(src);
    fs::rename(src, Destination(src, to));
    FixCwd();
}

void FileSystem::Remove(const std::string& input, bool recursive) {
    fs::path p = ResolveWrite(input);
    if (!fs::exists(p)) throw FileSystemException("no such file or directory: " + input);
    GuardProtected(p);
    if (fs::is_directory(p) && !recursive) throw FileSystemException("is a directory (use rm -r): " + input);
    if (recursive) {
        RejectLinks(p);  // remove_all through a junction would delete files outside the sandbox
        fs::remove_all(p);
    } else {
        fs::remove(p);
    }
    FixCwd();
}

void FileSystem::WriteAtomic(const fs::path& file, const std::string& content) {
    fs::path tmp = file;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << content;
        if (!out.flush()) throw FileSystemException("cannot write file: " + file.filename().u8string());
    }
    fs::rename(tmp, file);
}
