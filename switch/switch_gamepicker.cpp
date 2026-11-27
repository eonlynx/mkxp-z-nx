#ifdef __SWITCH__

// Avoid pulling in Ruby's assert.h from libnx service.h (see switch_main.cpp)
#define RUBY_ASSERT_H 1

#include <switch.h>
#include <dirent.h>
#include <errno.h>
#include <physfs.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <string>
#include <vector>

#include "switch_pickerui.h"

// Startup game picker, run before SDL takes the display: the home-screen
// style UI (switch_pickerui.cpp), or the libnx text console if that cannot
// start. Games live in GAMES_ROOT/<folder>/ with a Game.ini each; a
// Game.ini directly in GAMES_ROOT is launched as the only game.

#define MKXPZ_ROOT "sdmc:/switch/mkxp-z"
#define GAMES_ROOT MKXPZ_ROOT "/Games"
// Unpacked copies of game ZIPs. Kept outside Games/ so the picker ignores it.
#define ARCHIVE_CACHE_ROOT MKXPZ_ROOT "/cache"
// Folder names, most recently played first
#define HISTORY_FILE MKXPZ_ROOT "/play_history.txt"
// Single last-played folder written by earlier versions
#define LAST_GAME_FILE MKXPZ_ROOT "/last_game.txt"
#define HISTORY_MAX 100

namespace {

struct GameEntry {
    std::string folder;
    std::string title;
    bool archive = false;
};

// The game's directory; folder "" is a game sitting directly in GAMES_ROOT
std::string gamePath(const std::string &folder) {
    return folder.empty() ? std::string(GAMES_ROOT) : GAMES_ROOT "/" + folder;
}

std::string withoutZipExtension(std::string name) {
    if (name.size() > 4 && strcasecmp(name.c_str() + name.size() - 4, ".zip") == 0)
        name.resize(name.size() - 4);
    return name;
}

std::string displayName(const GameEntry &g) {
    if (g.archive) {
        std::string name = withoutZipExtension(g.folder);
        return name.empty() ? "ZIP game" : name + " (ZIP)";
    }
    if (!g.folder.empty())
        return g.folder;
    return g.title.empty() ? "Game" : g.title;
}

bool isFile(const std::string &path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

bool isDirectory(const std::string &path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool isZipFile(const std::string &path) {
    return isFile(path) && path.size() > 4 &&
        strcasecmp(path.c_str() + path.size() - 4, ".zip") == 0;
}

// Path of the folder's Game.ini (any capitalization), or "" if none
std::string findGameIni(const std::string &dir) {
    DIR *d = opendir(dir.c_str());
    if (!d)
        return "";
    std::string ini;
    while (struct dirent *e = readdir(d)) {
        if (strcasecmp(e->d_name, "Game.ini") == 0) {
            ini = dir + "/" + e->d_name;
            break;
        }
    }
    closedir(d);
    return isFile(ini) ? ini : "";
}

std::string physfsError() {
    const char *msg = PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode());
    return msg ? msg : "unknown PhysicsFS error";
}

// Reject absolute paths and ".." so a ZIP cannot write outside its cache.
std::string safeArchiveEntry(const std::string &entry) {
    std::string normalized = entry;
    for (char &c : normalized) {
        if (c == '\\')
            c = '/';
        else if (c == ':')
            return "";
    }

    std::string path;
    size_t pos = 0;
    while (pos <= normalized.size()) {
        size_t next = normalized.find('/', pos);
        std::string part = normalized.substr(pos, next == std::string::npos
            ? std::string::npos : next - pos);
        if (part.empty() || part == "." || part == "..")
            return "";
        if (!path.empty())
            path += '/';
        path += part;
        if (next == std::string::npos)
            break;
        pos = next + 1;
    }
    return path;
}

bool ensureDirectory(const std::string &path) {
    struct stat st;
    if (stat(path.c_str(), &st) == 0)
        return S_ISDIR(st.st_mode);

    for (size_t i = 0; i < path.size(); ++i) {
        if (path[i] == '/' && i > 1) {
            std::string parent = path.substr(0, i);
            mkdir(parent.c_str(), 0777);
        }
    }
    if (mkdir(path.c_str(), 0777) == 0)
        return true;
    return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool ensureParentDirectory(const std::string &path) {
    size_t slash = path.find_last_of('/');
    return slash == std::string::npos || slash <= 1 ||
        ensureDirectory(path.substr(0, slash));
}

std::string archiveStem(const std::string &archivePath) {
    size_t slash = archivePath.find_last_of("/\\");
    std::string name = slash == std::string::npos
        ? archivePath : archivePath.substr(slash + 1);
    name = withoutZipExtension(name);
    for (char &c : name) {
        if (c == ':' || c == '/' || c == '\\')
            c = '_';
    }
    return name.empty() ? "game" : name;
}

std::string archiveTargetDir(const std::string &archivePath) {
    return std::string(GAMES_ROOT) + "/" + archiveStem(archivePath);
}

std::string archiveTempDir(const std::string &archivePath) {
    return std::string(ARCHIVE_CACHE_ROOT) + "/.unzip-" + archiveStem(archivePath);
}

bool removeDirectory(const std::string &path) {
    DIR *d = opendir(path.c_str());
    if (!d)
        return errno == ENOENT;
    bool ok = true;
    while (struct dirent *e = readdir(d)) {
        if (e->d_name[0] == '.')
            continue;
        std::string child = path + "/" + e->d_name;
        struct stat st;
        if (stat(child.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
            ok = removeDirectory(child) && ok;
        else
            ok = remove(child.c_str()) == 0 && ok;
    }
    closedir(d);
    return rmdir(path.c_str()) == 0 && ok;
}

static uint16_t le16(const unsigned char *p) {
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t le64(const unsigned char *p) {
    return (uint64_t)le32(p) | ((uint64_t)le32(p + 4) << 32);
}

// Read the ZIP central directory and sum the uncompressed sizes. This avoids
// a slow PhysicsFS stat walk over tens of thousands of entries before the
// progress bar can show a real total. Falls back to countArchiveBytes() if the
// archive uses a layout this small parser does not understand.
bool zipTotalUncompressed(const std::string &path, unsigned long long &total) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    if (fseeko(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    off_t fileSize = ftello(f);
    if (fileSize < 22) {
        fclose(f);
        return false;
    }

    size_t tailSize = (size_t)((uint64_t)fileSize < 65557 ? (uint64_t)fileSize : 65557);
    std::vector<unsigned char> tail(tailSize);
    if (fseeko(f, fileSize - (off_t)tailSize, SEEK_SET) != 0 ||
        fread(tail.data(), 1, tailSize, f) != tailSize) {
        fclose(f);
        return false;
    }

    int eocd = -1;
    for (int i = (int)tailSize - 22; i >= 0; --i) {
        if (le32(&tail[i]) == 0x06054b50 &&
            (size_t)i + 22 + le16(&tail[i + 20]) <= tailSize) {
            eocd = i;
            break;
        }
    }
    if (eocd < 0) {
        fclose(f);
        return false;
    }

    uint64_t entries = le16(&tail[eocd + 10]);
    uint64_t cdSize = le32(&tail[eocd + 12]);
    uint64_t cdOffset = le32(&tail[eocd + 16]);

    if (entries == 0xFFFF || cdSize == 0xFFFFFFFF || cdOffset == 0xFFFFFFFF) {
        if (eocd < 20 || le32(&tail[eocd - 20]) != 0x07064b50) {
            fclose(f);
            return false;
        }
        uint64_t z64Offset = le64(&tail[eocd - 12]);
        unsigned char z64[56];
        if (fseeko(f, (off_t)z64Offset, SEEK_SET) != 0 ||
            fread(z64, 1, sizeof(z64), f) != sizeof(z64) ||
            le32(z64) != 0x06064b50) {
            fclose(f);
            return false;
        }
        entries = le64(z64 + 32);
        cdSize = le64(z64 + 40);
        cdOffset = le64(z64 + 48);
    }

    const uint64_t maxCentralDir = 64ull * 1024 * 1024;
    if (cdSize > maxCentralDir || cdOffset > (uint64_t)fileSize ||
        cdSize > (uint64_t)fileSize - cdOffset) {
        fclose(f);
        return false;
    }

    std::vector<unsigned char> central((size_t)cdSize);
    if (cdSize && (fseeko(f, (off_t)cdOffset, SEEK_SET) != 0 ||
                   fread(central.data(), 1, central.size(), f) != central.size())) {
        fclose(f);
        return false;
    }

    unsigned long long sum = 0;
    size_t p = 0;
    for (uint64_t i = 0; i < entries; ++i) {
        if (p + 46 > central.size() || le32(&central[p]) != 0x02014b50) {
            fclose(f);
            return false;
        }
        uint16_t nameLen = le16(&central[p + 28]);
        uint16_t extraLen = le16(&central[p + 30]);
        uint16_t commentLen = le16(&central[p + 32]);
        uint32_t uncompressed32 = le32(&central[p + 24]);
        size_t next = p + 46 + nameLen + extraLen + commentLen;
        if (next > central.size()) {
            fclose(f);
            return false;
        }

        uint64_t uncompressed = uncompressed32;
        if (uncompressed32 == 0xFFFFFFFF) {
            size_t extra = p + 46 + nameLen;
            size_t extraEnd = extra + extraLen;
            bool found = false;
            while (extra + 4 <= extraEnd) {
                uint16_t id = le16(&central[extra]);
                uint16_t len = le16(&central[extra + 2]);
                extra += 4;
                if (extra + len > extraEnd)
                    break;
                if (id == 0x0001 && len >= 8) {
                    uncompressed = le64(&central[extra]);
                    found = true;
                    break;
                }
                extra += len;
            }
            if (!found) {
                fclose(f);
                return false;
            }
        }
        sum += uncompressed;
        p = next;
    }

    fclose(f);
    total = sum;
    return true;
}

using ArchiveProgress = void (*)(const char *entry, unsigned long long done,
                                 unsigned long long total, void *user);

bool copyArchiveFile(const std::string &src, const std::string &dest,
                     std::string &error, unsigned long long &done,
                     unsigned long long total, ArchiveProgress progress,
                     void *user, const std::string &entry) {
    PHYSFS_File *in = PHYSFS_openRead(src.c_str());
    if (!in) {
        error = "Could not read '" + src + "' from the ZIP: " + physfsError();
        return false;
    }
    FILE *out = fopen(dest.c_str(), "wb");
    if (!out) {
        PHYSFS_close(in);
        error = "Could not write '" + dest + "'";
        return false;
    }

    char buffer[64 * 1024];
    bool ok = true;
    for (;;) {
        PHYSFS_sint64 n = PHYSFS_readBytes(in, buffer, sizeof(buffer));
        if (n < 0) {
            error = "ZIP read failed for '" + src + "': " + physfsError();
            ok = false;
            break;
        }
        if (n == 0)
            break;
        if (fwrite(buffer, 1, (size_t)n, out) != (size_t)n) {
            error = "SD card write failed for '" + dest + "'";
            ok = false;
            break;
        }
        done += (unsigned long long)n;
        if (progress)
            progress(entry.c_str(), done, total, user);
    }
    if (fclose(out) != 0 && ok) {
        error = "Could not close '" + dest + "'";
        ok = false;
    }
    PHYSFS_close(in);
    if (!ok)
        remove(dest.c_str());
    return ok;
}

using ArchiveScan = void (*)(const char *entry, unsigned long long files,
                             void *user);

bool countArchiveBytes(const std::string &rel, unsigned long long &total,
                       unsigned long long &files, std::string &error,
                       ArchiveScan scan, void *user) {
    char **entries = PHYSFS_enumerateFiles(rel.empty() ? "" : rel.c_str());
    if (!entries) {
        error = "Could not list the ZIP: " + physfsError();
        return false;
    }
    bool ok = true;
    for (char **it = entries; *it; ++it) {
        std::string src = rel.empty() ? *it : rel + "/" + *it;
        PHYSFS_Stat st{};
        if (!PHYSFS_stat(src.c_str(), &st)) {
            error = "Could not stat '" + src + "' in the ZIP: " + physfsError();
            ok = false;
            break;
        }
        if (st.filetype == PHYSFS_FILETYPE_DIRECTORY) {
            ok = countArchiveBytes(src, total, files, error, scan, user);
        } else if (st.filetype == PHYSFS_FILETYPE_REGULAR) {
            if (st.filesize > 0)
                total += (unsigned long long)st.filesize;
            ++files;
            if (scan && (files == 1 || files % 64 == 0))
                scan(src.c_str(), files, user);
        }
        if (!ok)
            break;
    }
    PHYSFS_freeList(entries);
    return ok;
}

bool extractArchiveDir(const std::string &rel, const std::string &outDir,
                       unsigned long long &done, unsigned long long total,
                       std::string &error, ArchiveProgress progress, void *user) {
    char **entries = PHYSFS_enumerateFiles(rel.empty() ? "" : rel.c_str());
    if (!entries) {
        error = "Could not list the ZIP: " + physfsError();
        return false;
    }

    bool ok = true;
    for (char **it = entries; *it; ++it) {
        std::string name = *it;
        std::string src = rel.empty() ? name : rel + "/" + name;
        std::string safe = safeArchiveEntry(src);
        if (safe.empty()) {
            error = "Unsafe path in ZIP: '" + src + "'";
            ok = false;
            break;
        }

        PHYSFS_Stat st{};
        if (!PHYSFS_stat(src.c_str(), &st)) {
            error = "Could not stat '" + src + "' in the ZIP: " + physfsError();
            ok = false;
            break;
        }
        if (st.filetype == PHYSFS_FILETYPE_DIRECTORY) {
            if (!ensureDirectory(outDir + "/" + safe)) {
                error = "Could not create folder '" + safe + "'";
                ok = false;
                break;
            }
            if (!extractArchiveDir(src, outDir, done, total, error, progress, user)) {
                ok = false;
                break;
            }
        } else if (st.filetype == PHYSFS_FILETYPE_REGULAR) {
            std::string dest = outDir + "/" + safe;
            if (!ensureParentDirectory(dest)) {
                error = "Could not create the folder for '" + safe + "'";
                ok = false;
                break;
            }
            if (!copyArchiveFile(src, dest, error, done, total, progress,
                                 user, safe)) {
                ok = false;
                break;
            }
        }
    }
    PHYSFS_freeList(entries);
    return ok;
}

// A ZIP may contain the game directly or one wrapper folder. Search a little
// deeper so both common layouts work, but do not walk an entire Graphics tree.
std::string findGameRootAt(const std::string &dir, int depth) {
    if (!findGameIni(dir).empty())
        return dir;
    if (depth <= 0)
        return "";

    DIR *d = opendir(dir.c_str());
    if (!d)
        return "";
    std::vector<std::string> children;
    while (struct dirent *e = readdir(d)) {
        if (e->d_name[0] == '.')
            continue;
        std::string path = dir + "/" + e->d_name;
        if (isDirectory(path))
            children.push_back(path);
    }
    closedir(d);

    for (const std::string &child : children) {
        std::string found = findGameRootAt(child, depth - 1);
        if (!found.empty())
            return found;
    }
    return "";
}

// Extracts a ZIP, flattens an optional wrapper folder and moves the result to
// Games/<name>/. The original ZIP is deleted only after the folder is complete.
bool prepareArchive(const std::string &archivePath, std::string &gameDir,
                    std::string &error, ArchiveProgress progress,
                    ArchiveScan scan, void *user) {
    struct stat zipStat;
    if (stat(archivePath.c_str(), &zipStat) != 0 || !S_ISREG(zipStat.st_mode)) {
        error = "Could not open ZIP: " + archivePath;
        return false;
    }

    std::string target = archiveTargetDir(archivePath);
    std::string temp = archiveTempDir(archivePath);
    if (isDirectory(target)) {
        error = "A folder named '" + archiveStem(archivePath) +
            "' already exists in Games/";
        return false;
    }
    if (isDirectory(temp) && !removeDirectory(temp)) {
        error = "Could not clear the temporary unzip folder";
        return false;
    }
    if (!ensureDirectory(ARCHIVE_CACHE_ROOT)) {
        error = "Could not create the temporary unzip folder";
        return false;
    }

    // Fast path: read the ZIP central directory directly instead of doing a
    // PhysicsFS stat call for every entry. The scan callback is only used if
    // this small parser cannot understand the archive.
    unsigned long long total = 0;
    bool totalKnown = zipTotalUncompressed(archivePath, total);

    bool alreadyInit = PHYSFS_isInit() != 0;
    if (!alreadyInit && !PHYSFS_init(nullptr)) {
        error = "Could not initialize PhysicsFS: " + physfsError();
        return false;
    }

    bool mounted = PHYSFS_mount(archivePath.c_str(), nullptr, 1) != 0;
    bool ok = false;
    if (!mounted) {
        error = "Could not open ZIP '" + archivePath + "': " + physfsError();
    } else {
        bool countOk = totalKnown;
        if (!totalKnown) {
            unsigned long long files = 0;
            countOk = countArchiveBytes("", total, files, error, scan, user);
        }
        if (countOk) {
            if (progress)
                progress(nullptr, 0, total, user);
            unsigned long long done = 0;
            ok = extractArchiveDir("", temp, done, total, error, progress, user);
        }

        // Close the archive before moving/deleting it on the SD card.
        PHYSFS_unmount(archivePath.c_str());

        if (ok) {
            std::string root = findGameRootAt(temp, 2);
            if (root.empty()) {
                error = "The ZIP has no Game.ini (root or one wrapper folder)";
                ok = false;
            } else if (rename(root.c_str(), target.c_str()) != 0) {
                error = "Could not move the unzipped game to Games/";
                ok = false;
            } else {
                if (root != temp)
                    removeDirectory(temp);
                if (findGameIni(target).empty()) {
                    error = "The unzipped folder has no readable Game.ini";
                    removeDirectory(target);
                    ok = false;
                } else {
                    // The game is already usable; a failed delete only leaves
                    // the ZIP next to it.
                    remove(archivePath.c_str());
                    gameDir = target;
                }
            }
        }
    }
    if (!alreadyInit)
        PHYSFS_deinit();
    if (!ok && isDirectory(temp))
        removeDirectory(temp);
    return ok;
}

// Title= from the [Game] section, or "" if missing
std::string readTitle(const std::string &iniPath) {
    FILE *f = fopen(iniPath.c_str(), "r");
    if (!f)
        return "";
    char line[256];
    std::string title;
    while (fgets(line, sizeof(line), f)) {
        if (strncasecmp(line, "Title=", 6) == 0) {
            title = line + 6;
            title.erase(title.find_last_not_of("\r\n") + 1);
            break;
        }
    }
    fclose(f);
    return title;
}

std::vector<GameEntry> scanGames() {
    std::vector<GameEntry> games;
    DIR *d = opendir(GAMES_ROOT);
    if (!d)
        return games;
    while (struct dirent *e = readdir(d)) {
        if (e->d_name[0] == '.')
            continue;
        std::string path = std::string(GAMES_ROOT "/") + e->d_name;
        if (isDirectory(path)) {
            std::string ini = findGameIni(path);
            if (!ini.empty())
                games.push_back({e->d_name, readTitle(ini), false});
        } else if (isZipFile(path)) {
            games.push_back({e->d_name, "", true});
        }
    }
    closedir(d);
    std::sort(games.begin(), games.end(), [](const GameEntry &a, const GameEntry &b) {
        return strcasecmp(a.folder.c_str(), b.folder.c_str()) < 0;
    });
    return games;
}

std::vector<std::string> readLines(const char *path) {
    std::vector<std::string> lines;
    FILE *f = fopen(path, "r");
    if (!f)
        return lines;
    char buf[512];
    while (fgets(buf, sizeof(buf), f)) {
        std::string s(buf);
        s.erase(s.find_last_not_of("\r\n") + 1);
        if (!s.empty())
            lines.push_back(s);
    }
    fclose(f);
    return lines;
}

std::vector<std::string> readHistory() {
    std::vector<std::string> history = readLines(HISTORY_FILE);
    if (history.empty())
        history = readLines(LAST_GAME_FILE);
    return history;
}

// Moves folder to the front of the play history
void recordPlayed(const std::string &folder) {
    std::vector<std::string> history = readHistory();
    history.erase(std::remove(history.begin(), history.end(), folder), history.end());
    history.insert(history.begin(), folder);
    if (history.size() > HISTORY_MAX)
        history.resize(HISTORY_MAX);
    if (FILE *f = fopen(HISTORY_FILE, "w")) {
        for (const std::string &h : history)
            fprintf(f, "%s\n", h.c_str());
        fclose(f);
    }
}

// Most recently played first, then never-played games alphabetically
void sortByLastPlayed(std::vector<GameEntry> &games) {
    std::vector<std::string> history = readHistory();
    auto rank = [&](const GameEntry &g) {
        auto it = std::find(history.begin(), history.end(), g.folder);
        return it == history.end() ? history.size() : (size_t)(it - history.begin());
    };
    std::stable_sort(games.begin(), games.end(), [&](const GameEntry &a, const GameEntry &b) {
        return rank(a) < rank(b);
    });
}

const int LIST_ROWS = 36;

// Set once the menu was shown, so quitting a game returns to it
bool menuShown = false;

void drawMenu(const std::vector<GameEntry> &games, int sel, int top, const MemoryWarning &warn) {
    consoleClear();
    printf("\x1b[1;2Hmkxp-z - choose a game\n\n");
    for (int row = 0; row < LIST_ROWS && top + row < (int)games.size(); ++row) {
        const GameEntry &g = games[top + row];
        bool cur = (top + row == sel);
        std::string label = displayName(g);
        if (!g.title.empty() && g.title != label)
            label += "  (" + g.title + ")";
        if (label.size() > 74)
            label.resize(74);
        printf("\x1b[%d;2H%s%s%s", 4 + row, cur ? "\x1b[30;47m> " : "  ", label.c_str(), "\x1b[0m");
    }
    if (warn.shown())
        printf("\x1b[41;2H\x1b[33m%s\x1b[42;2H%s\x1b[0m", warn.title.c_str(), warn.hint.c_str());
    printf("\x1b[43;2HUp/Down: select   A: play   B/+: exit to hbmenu");
    printf("\x1b[44;2H%s", GAMES_ROOT "/<game folder>/Game.ini or <game>.zip");
    consoleUpdate(NULL);
}

// Shows a message until + is pressed
void showMessage(PadState &pad, const char *msg) {
    consoleClear();
    printf("\x1b[2;2H%s\x1b[43;2HPress + to exit", msg);
    consoleUpdate(NULL);
    while (appletMainLoop()) {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & HidNpadButton_Plus)
            break;
        consoleUpdate(NULL); // waits for vsync
    }
}

struct ArchiveUiProgress {
    int lastPercent = -1;
    unsigned long long lastTotal = 0;
};

void drawArchiveBar(int percent, const char *detail, const char *sizeLine) {
    if (percent < 0)
        percent = 0;
    if (percent > 100)
        percent = 100;

    char bar[25];
    int fill = percent * 24 / 100;
    for (int i = 0; i < 24; ++i)
        bar[i] = i < fill ? '#' : '-';
    bar[24] = '\0';

    printf("\x1b[3;2H[%s] %3d%%", bar, percent);
    printf("\x1b[4;2H%-72.72s", detail ? detail : "");
    printf("\x1b[6;2H%-72.72s", sizeLine ? sizeLine : "");
    consoleUpdate(NULL);
}

void archiveProgressGui(const char *entry, unsigned long long done,
                        unsigned long long total, void *user) {
    (void)user;
    int percent = total ? 5 + (int)((done * 95) / total) : 100;
    pickerProgressUpdate(percent, entry ? entry : "Unpacking ZIP...");
}

void archiveScanGui(const char *entry, unsigned long long files, void *user) {
    (void)entry;
    (void)user;
    char detail[80];
    snprintf(detail, sizeof(detail), "Scanning ZIP... %llu files", files);
    pickerProgressUpdate(5, detail);
}

void archiveProgress(const char *entry, unsigned long long done,
                     unsigned long long total, void *user) {
    ArchiveUiProgress *ui = static_cast<ArchiveUiProgress *>(user);
    // Reserve the first 5% for reading the ZIP directory and preparing the
    // temporary folder, so the bar never sits at 0% while that work happens.
    int percent = total ? 5 + (int)((done * 95) / total) : 100;
    if (ui && percent == ui->lastPercent && total == ui->lastTotal &&
        done != total)
        return;
    if (ui) {
        ui->lastPercent = percent;
        ui->lastTotal = total;
    }

    char sizeLine[80];
    snprintf(sizeLine, sizeof(sizeLine), "%llu / %llu MB",
             done >> 20, total >> 20);
    drawArchiveBar(percent, entry, sizeLine);
}

// Used only when the fast ZIP-directory parser cannot read the archive and
// the slower PhysicsFS walk is needed. The bar stays at 0% but the file count
// and spinner prove that scanning is still progressing.
void archiveScanProgress(const char *entry, unsigned long long files,
                         void *user) {
    ArchiveUiProgress *ui = static_cast<ArchiveUiProgress *>(user);
    if (ui) {
        ui->lastPercent = 0;
        ui->lastTotal = 0;
    }
    static const char spinner[] = "|/-\\";
    char detail[80];
    snprintf(detail, sizeof(detail), "Scanning ZIP... %c  %llu files",
             spinner[(files / 64) & 3], files);
    drawArchiveBar(5, detail, "");
    (void)entry;
}

// A folder is launched directly. A ZIP is unpacked into Games/<name>/ and the
// ZIP is deleted after the folder is complete, so Ruby's File access and
// ordinary saves work exactly as with a normal game folder.
bool resolvePickedGame(const GameEntry &g, std::string &out, bool consoleOpen) {
    std::string path = gamePath(g.folder);
    if (!g.archive) {
        out = path;
        return true;
    }

    // Prefer the same framebuffer/font look as the picker and the game's
    // "Loading..." screen. Fall back to the libnx console if it cannot start.
    if (!consoleOpen && pickerProgressBegin(withoutZipExtension(g.folder))) {
        ArchiveUiProgress progress;
        pickerProgressUpdate(5, "Scanning ZIP...");
        std::string error;
        bool ok = prepareArchive(path, out, error, archiveProgressGui,
                                 archiveScanGui, &progress);
        if (ok) {
            pickerProgressUpdate(100, "Starting the game...");
            pickerProgressEnd();
            return true;
        }

        pickerProgressEnd();
        consoleInit(NULL);
        PadState pad;
        padInitializeDefault(&pad);
        std::string message = "Could not prepare ZIP:\n\n" + error;
        showMessage(pad, message.c_str());
        consoleExit(NULL);
        return false;
    }

    bool openedConsole = false;
    if (!consoleOpen) {
        consoleInit(NULL);
        openedConsole = true;
    }

    consoleClear();
    printf("\x1b[1;2HPreparing %s", displayName(g).c_str());
    printf("\x1b[2;2HUnzipping into Games/%s/",
           archiveStem(path).c_str());

    ArchiveUiProgress progress;
    archiveScanProgress(nullptr, 0, &progress);

    std::string error;
    bool ok = prepareArchive(path, out, error, archiveProgress,
                             archiveScanProgress, &progress);
    if (!ok) {
        PadState pad;
        padInitializeDefault(&pad);
        std::string message = "Could not prepare ZIP:\n\n" + error;
        showMessage(pad, message.c_str());
    } else {
        printf("\x1b[8;2HDone. Starting the game...");
        consoleUpdate(NULL);
    }

    if (openedConsole)
        consoleExit(NULL);
    return ok;
}

} // namespace

// Writes the chosen game directory to out. Returns false if the user quit.
extern "C" bool switch_pick_game(char *out, size_t outSize) {
    std::vector<GameEntry> games = scanGames();

    // Old layout: the game itself sits directly in GAMES_ROOT. It's listed
    // (folder "") only when no per-game subfolders exist; otherwise a stray
    // Games/Game.ini would hide the real games (TODO #1). The picker is shown
    // even for a single game, so Settings stays reachable.
    if (games.empty()) {
        std::string rootIni = findGameIni(GAMES_ROOT);
        if (!rootIni.empty())
            games.push_back({"", readTitle(rootIni), false});
    }

    menuShown = true;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);

    // The most recently played game comes first and starts selected
    sortByLastPlayed(games);
    int sel = 0;

    if (!games.empty()) {
        std::vector<PickerGame> uiGames;
        for (const GameEntry &g : games)
            uiGames.push_back({gamePath(g.folder), displayName(g)});
        PickerResult r = pickerUiRun(uiGames, sel);
        if (r == PICKER_QUIT)
            return false;
        if (r == PICKER_PICKED) {
            std::string resolved;
            if (!resolvePickedGame(games[sel], resolved, false))
                return false;
            recordPlayed(games[sel].archive
                ? archiveStem(games[sel].folder) : games[sel].folder);
            snprintf(out, outSize, "%s", resolved.c_str());
            return true;
        }
    }

    // Fallback: text console
    PadState pad;
    padInitializeDefault(&pad);
    consoleInit(NULL);

    if (games.empty()) {
        showMessage(pad, "No games found.\n\n Put each game in its own folder or ZIP:\n "
                         GAMES_ROOT "/<game folder>/Game.ini\n "
                         GAMES_ROOT "/<game>.zip");
        consoleExit(NULL);
        return false;
    }

    int top = std::max(0, sel - LIST_ROWS + 1);
    const MemoryWarning warn = pickerMemoryWarning();

    bool picked = false;
    drawMenu(games, sel, top, warn);
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 down = padGetButtonsDown(&pad);
        int prev = sel;

        if (down & (HidNpadButton_Plus | HidNpadButton_B))
            break;
        if (down & HidNpadButton_A) {
            picked = true;
            break;
        }
        if (down & HidNpadButton_AnyUp)
            sel = (sel + (int)games.size() - 1) % (int)games.size();
        if (down & HidNpadButton_AnyDown)
            sel = (sel + 1) % (int)games.size();

        if (sel != prev) {
            if (sel < top)
                top = sel;
            else if (sel >= top + LIST_ROWS)
                top = sel - LIST_ROWS + 1;
            drawMenu(games, sel, top, warn);
        }
        consoleUpdate(NULL); // waits for vsync
    }

    if (!picked) {
        consoleExit(NULL);
        return false;
    }

    std::string resolved;
    if (!resolvePickedGame(games[sel], resolved, true)) {
        consoleExit(NULL);
        return false;
    }
    consoleExit(NULL);

    recordPlayed(games[sel].archive
        ? archiveStem(games[sel].folder) : games[sel].folder);
    snprintf(out, outSize, "%s", resolved.c_str());
    return true;
}

// Call when a game picked from the menu exits. mkxp-z cannot restart Ruby
// in-process, so ask the homebrew loader to start this .nro again, which
// shows the picker. argv0 is this .nro's path as passed by the loader.
extern "C" void switch_return_to_picker(const char *argv0) {
    if (!menuShown)
        return;
    if (!envHasNextLoad()) {
        printf("mkxp-z: loader cannot relaunch, not returning to game picker\n");
        return;
    }
    const char *self = (argv0 && strncmp(argv0, "sdmc:/", 6) == 0)
        ? argv0 : MKXPZ_ROOT "/mkxp-z.nro";
    std::string args = std::string("\"") + self + "\"";
    Result rc = envSetNextLoad(self, args.c_str());
    printf("mkxp-z: relaunch %s for game picker: 0x%x\n", self, rc);
}

#endif // __SWITCH__
