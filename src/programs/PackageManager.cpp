#include "programs/PackageManager.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "core/Exceptions.h"
#include "core/StringUtil.h"
#include "fs/FileSystem.h"
#include "users/User.h"
#include "users/UserManager.h"

namespace {
const std::string kGlobal = "GLOBAL";
}

PackageManager& PackageManager::Instance() {
    static PackageManager instance;
    return instance;
}

const std::vector<PackageInfo>& PackageManager::Catalog() const {
    static const std::vector<PackageInfo> catalog = {
        {"pkg", "package manager (always installed)"},
        {"edit", "minimal line-based text editor"},
        {"clock", "live clock with timezone offset"},
        {"status", "system information"},
        {"snake", "classic snake game"},
    };
    return catalog;
}

bool PackageManager::IsKnown(const std::string& program) const {
    const auto& c = Catalog();
    return std::any_of(c.begin(), c.end(), [&](const PackageInfo& p) { return p.name == program; });
}

// packages.dat line format: program,owner|GLOBAL
void PackageManager::Load(const std::filesystem::path& path) {
    file = path;
    entries.clear();
    {
        std::ifstream in(file);  // scoped: Windows can't replace the file below while it is still open
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();  // edited in Notepad
            auto comma = line.find(',');
            if (comma == std::string::npos) continue;
            Entry e{line.substr(0, comma), line.substr(comma + 1)};
            // Users are loaded first (System::Boot), so we can drop entries for unknown users.
            bool knownOwner =
                e.owner == kGlobal || (e.owner == ToLower(e.owner) && UserManager::Instance().Exists(e.owner));
            if (IsKnown(e.program) && knownOwner) entries.push_back(e);
        }
    }
    // The package manager is the first program, installed for everyone on first boot.
    if (!IsGlobal("pkg")) {
        entries.push_back({"pkg", kGlobal});
        Save();
    }
}

void PackageManager::Save() const {
    std::ostringstream out;
    for (const auto& e : entries) out << e.program << ',' << e.owner << '\n';
    FileSystem::WriteAtomic(file, out.str());
}

bool PackageManager::IsGlobal(const std::string& program) const {
    return std::any_of(entries.begin(), entries.end(),
                       [&](const Entry& e) { return e.program == program && e.owner == kGlobal; });
}

bool PackageManager::IsInstalledFor(const std::string& program, const User& user) const {
    return std::any_of(entries.begin(), entries.end(), [&](const Entry& e) {
        return e.program == program && (e.owner == kGlobal || e.owner == user.GetUserName());
    });
}

std::vector<std::string> PackageManager::InstalledFor(const User& user) const {
    std::vector<std::string> out;
    for (const auto& p : Catalog())
        if (IsInstalledFor(p.name, user)) out.push_back(p.name);
    return out;
}

void PackageManager::Install(const std::string& program, const User& user) {
    if (!IsKnown(program)) throw InvalidCommandException("unknown package: " + program + " (see 'pkg list')");
    if (IsInstalledFor(program, user)) throw VirtosException(program + " is already installed");
    entries.push_back({program, user.IsRoot() ? kGlobal : user.GetUserName()});
    Save();
}

void PackageManager::Remove(const std::string& program, const User& user) {
    if (program == "pkg") throw PermissionDeniedException("permission denied: pkg cannot be removed");
    std::string owner = user.IsRoot() ? kGlobal : user.GetUserName();
    auto it = std::find_if(entries.begin(), entries.end(),
                           [&](const Entry& e) { return e.program == program && e.owner == owner; });
    if (it == entries.end()) {
        if (IsGlobal(program))
            throw PermissionDeniedException("permission denied: " + program + " is global; only root can remove it");
        throw ProgramNotInstalledException(program + " is not installed");
    }
    entries.erase(it);
    Save();
}

void PackageManager::RemoveOwner(const std::string& userName) {
    entries.erase(std::remove_if(entries.begin(), entries.end(), [&](const Entry& e) { return e.owner == userName; }),
                  entries.end());
    Save();
}
