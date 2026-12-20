#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

#include "Nioh3PluginAPI.h"

namespace {

enum class RoundingMode : int {
    Floor = 0,
    Round = 1,
    Ceil = 2,
};

struct Config {
    double globalMultiplier = 2.0;
    double commonMultiplier = 0.0;
    double samuraiMultiplier = 0.0;
    double ninjaMultiplier = 0.0;
    RoundingMode rounding = RoundingMode::Floor;
    bool multiplyPassiveBonus = false;
    bool hotReload = true;
    bool enableLog = true;
};

constexpr const char* kDefaultIniContent =
R"([SkillCapacity]
; Global skill capacity multiplier (e.g. 1.5, 2.0, 3.0)
; 全局技能容量倍率（例如 1.5、2.0、3.0）
Multiplier=2.0

; Optional per-category override multipliers (<= 0 uses Multiplier above)
; 可选：按分类单独设置倍率（<= 0 表示沿用上方全局 Multiplier）
CommonMultiplier=0.0
SamuraiMultiplier=0.0
NinjaMultiplier=0.0

; Rounding mode for fractional results:
;   floor = 向下取整 (27 * 1.5 = 40.5 -> 40)
;   round = 四舍五入 (27 * 1.5 = 40.5 -> 41)
;   ceil  = 向上取整 (27 * 1.5 = 40.5 -> 41)
Rounding=floor

; Whether to also multiply flat passive capacity bonuses (e.g. +3 capacity skills):
;   0 = 只放大基础+传书/手记容量，再叠加 +3 被动（与菜单预览完全一致，推荐）
;   1 = 连同 +3 被动一起按倍率放大
MultiplyPassiveBonus=0

; Auto-reload this ini while the game is running (reopen Skill Management menu to refresh)
; 游戏运行中修改本文件后自动热重载，重新打开技能管理界面即可生效
HotReload=1

; Write diagnostics to logs\SkillCapacityMultiplier.log (1=on, 0=off)
EnableLog=1
)";

HMODULE g_selfModule = nullptr;
std::wstring g_iniPath;
std::wstring g_logPath;
std::mutex g_logMutex;
std::mutex g_cfgMutex;
Config g_cfg;
FILETIME g_lastIniWriteTime{};
std::atomic<uint64_t> g_lastReloadCheckTick{0};

struct ScopedLastError {
    DWORD saved;
    ScopedLastError() : saved(GetLastError()) {}
    ~ScopedLastError() { SetLastError(saved); }
};

using GetCapMaxFn = float(__fastcall*)(void* mgr, int category);
GetCapMaxFn g_origGetCapMax = nullptr;

// Near-module RWX trampoline bump allocator
uint8_t* g_trampBase = nullptr;
size_t g_trampUsed = 0;
size_t g_trampCap = 0;

std::wstring Utf8ToWide(const char* s) {
    if (!s || !*s) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    if (len <= 1) return {};
    std::wstring out(static_cast<size_t>(len - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s, -1, out.data(), len);
    return out;
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), len, nullptr, nullptr);
    return out;
}

void LogLine(const char* fmt, ...) {
    if (!g_cfg.enableLog || g_logPath.empty()) return;

    char msg[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    SYSTEMTIME st{};
    GetLocalTime(&st);

    std::lock_guard<std::mutex> lock(g_logMutex);
    FILE* fp = _wfopen(g_logPath.c_str(), L"ab");
    if (!fp) return;
    fprintf(fp, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] %s\r\n",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, msg);
    fclose(fp);
}

std::string Trim(std::string s) {
    auto isSpace = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (!s.empty() && isSpace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
    while (!s.empty() && isSpace(static_cast<unsigned char>(s.back()))) s.pop_back();
    return s;
}

std::string ToLower(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return s;
}

const char* RoundingName(RoundingMode m) {
    switch (m) {
        case RoundingMode::Round: return "round";
        case RoundingMode::Ceil: return "ceil";
        default: return "floor";
    }
}

void EnsureIniExists() {
    DWORD attr = GetFileAttributesW(g_iniPath.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) return;
    FILE* fp = _wfopen(g_iniPath.c_str(), L"wb");
    if (!fp) return;
    fwrite(kDefaultIniContent, 1, std::strlen(kDefaultIniContent), fp);
    fclose(fp);
}

bool LoadConfigFromIni(bool logResult) {
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(g_iniPath.c_str(), GetFileExInfoStandard, &fad)) {
        return false;
    }

    std::ifstream ifs(g_iniPath, std::ios::binary);
    if (!ifs.is_open()) return false;

    Config next;
    std::string line;
    bool firstLine = true;
    while (std::getline(ifs, line)) {
        if (firstLine) {
            firstLine = false;
            if (line.size() >= 3 &&
                static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        line = Trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = ToLower(Trim(line.substr(0, eq)));
        std::string val = Trim(line.substr(eq + 1));
        size_t commentPos = val.find_first_of(";#");
        if (commentPos != std::string::npos) val = Trim(val.substr(0, commentPos));

        auto parseDouble = [&](double fallback) -> double {
            try {
                size_t idx = 0;
                double v = std::stod(val, &idx);
                if (idx == 0 || !std::isfinite(v)) return fallback;
                return v;
            } catch (...) {
                return fallback;
            }
        };

        if (key == "multiplier") {
            next.globalMultiplier = std::clamp(parseDouble(2.0), 0.1, 100.0);
        } else if (key == "commonmultiplier") {
            next.commonMultiplier = std::clamp(parseDouble(0.0), 0.0, 100.0);
        } else if (key == "samuraimultiplier") {
            next.samuraiMultiplier = std::clamp(parseDouble(0.0), 0.0, 100.0);
        } else if (key == "ninjamultiplier") {
            next.ninjaMultiplier = std::clamp(parseDouble(0.0), 0.0, 100.0);
        } else if (key == "rounding") {
            std::string lv = ToLower(val);
            if (lv == "round" || lv == "nearest") next.rounding = RoundingMode::Round;
            else if (lv == "ceil" || lv == "up") next.rounding = RoundingMode::Ceil;
            else next.rounding = RoundingMode::Floor;
        } else if (key == "multiplypassivebonus") {
            next.multiplyPassiveBonus = (val == "1" || ToLower(val) == "true");
        } else if (key == "hotreload") {
            next.hotReload = !(val == "0" || ToLower(val) == "false");
        } else if (key == "enablelog") {
            next.enableLog = !(val == "0" || ToLower(val) == "false");
        }
    }

    {
        std::lock_guard<std::mutex> lock(g_cfgMutex);
        g_cfg = next;
        g_lastIniWriteTime = fad.ftLastWriteTime;
    }

    if (logResult) {
        LogLine("Config loaded: Multiplier=%.3f (Common=%.3f Samurai=%.3f Ninja=%.3f), Rounding=%s, MultiplyPassiveBonus=%d, HotReload=%d",
                next.globalMultiplier, next.commonMultiplier, next.samuraiMultiplier, next.ninjaMultiplier,
                RoundingName(next.rounding), next.multiplyPassiveBonus ? 1 : 0, next.hotReload ? 1 : 0);
    }
    return true;
}

void MaybeHotReloadConfig() {
    if (!g_cfg.hotReload || g_iniPath.empty()) return;
    uint64_t now = GetTickCount64();
    uint64_t prev = g_lastReloadCheckTick.load(std::memory_order_relaxed);
    if (now - prev < 500) return;
    if (!g_lastReloadCheckTick.compare_exchange_strong(prev, now, std::memory_order_relaxed)) return;

    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(g_iniPath.c_str(), GetFileExInfoStandard, &fad)) return;
    if (CompareFileTime(&fad.ftLastWriteTime, &g_lastIniWriteTime) != 0) {
        LoadConfigFromIni(true);
    }
}

// Matches Nioh3 fn_1149328: 0x15 -> 1 (Samurai), 0x16 -> 2 (Ninja), 0x17/other -> 0 (Common)
inline int CategoryToSlot(int category) {
    if (category == 0x15) return 1;
    if (category == 0x16) return 2;
    return 0;
}

float ApplyMultiplierBySlot(float baseValue, int slot) {
    MaybeHotReloadConfig();

    Config cfg;
    {
        std::lock_guard<std::mutex> lock(g_cfgMutex);
        cfg = g_cfg;
    }

    double mult = cfg.globalMultiplier;
    if (slot == 0 && cfg.commonMultiplier > 0.0) mult = cfg.commonMultiplier;
    else if (slot == 1 && cfg.samuraiMultiplier > 0.0) mult = cfg.samuraiMultiplier;
    else if (slot == 2 && cfg.ninjaMultiplier > 0.0) mult = cfg.ninjaMultiplier;

    if (baseValue <= 0.0f) return baseValue;

    double scaled = static_cast<double>(baseValue) * mult;
    double rounded = scaled;
    switch (cfg.rounding) {
        case RoundingMode::Round:
            rounded = std::floor(scaled + 0.5);
            break;
        case RoundingMode::Ceil:
            rounded = std::ceil(scaled - 1e-6);
            break;
        case RoundingMode::Floor:
        default:
            rounded = std::floor(scaled + 1e-6);
            break;
    }
    if (rounded < 0.0) rounded = 0.0;
    return static_cast<float>(rounded);
}

// Hook 1: GetSkillCapacityMax(PlayerStatusMgr* mgr, int category)
float __fastcall Hook_GetCapMax(void* mgr, int category) {
    float origTotal = g_origGetCapMax(mgr, category);
    int slot = CategoryToSlot(category);

    bool multPassive = false;
    {
        std::lock_guard<std::mutex> lock(g_cfgMutex);
        multPassive = g_cfg.multiplyPassiveBonus;
    }

    if (!mgr || multPassive) {
        return ApplyMultiplierBySlot(origTotal, slot);
    }

    uintptr_t dataPtr = *reinterpret_cast<const uintptr_t*>(mgr);
    if (!dataPtr) {
        return ApplyMultiplierBySlot(origTotal, slot);
    }

    int baseCap = *reinterpret_cast<const int*>(dataPtr + static_cast<size_t>(slot) * 8 + 0x5FF0);
    int addedCap = *reinterpret_cast<const int*>(dataPtr + static_cast<size_t>(slot) * 8 + 0x5FF4);
    int baseTotal = baseCap + addedCap;
    float passiveBonus = origTotal - static_cast<float>(baseTotal);

    return ApplyMultiplierBySlot(static_cast<float>(baseTotal), slot) + passiveBonus;
}

// Helpers for inline cvtsi2ss sites (Sites 2, 3, 4)
float __fastcall Helper_ScaleBySlot(int baseTotal, int slot) {
    return ApplyMultiplierBySlot(static_cast<float>(baseTotal), slot);
}

float __fastcall Helper_ScaleByCategory(int baseTotal, int category) {
    return ApplyMultiplierBySlot(static_cast<float>(baseTotal), CategoryToSlot(category));
}

// --- Memory & Pattern Scanning Utilities ---

bool GetTextSection(HMODULE mod, uint8_t*& outBase, size_t& outSize, uintptr_t& outModuleEnd) {
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(mod);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(reinterpret_cast<const uint8_t*>(mod) + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

    outModuleEnd = reinterpret_cast<uintptr_t>(mod) + nt->OptionalHeader.SizeOfImage;
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (std::memcmp(sec[i].Name, ".text", 5) == 0) {
            outBase = reinterpret_cast<uint8_t*>(mod) + sec[i].VirtualAddress;
            outSize = sec[i].Misc.VirtualSize;
            return true;
        }
    }
    return false;
}

struct PatternByte {
    uint8_t val;
    bool wild;
};

std::vector<PatternByte> ParsePattern(const char* sig) {
    std::vector<PatternByte> pat;
    const char* p = sig;
    while (*p) {
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p) break;
        if (*p == '?') {
            pat.push_back({0, true});
            ++p;
            if (*p == '?') ++p;
        } else {
            char buf[3] = {p[0], p[1], 0};
            pat.push_back({static_cast<uint8_t>(std::strtoul(buf, nullptr, 16)), false});
            p += 2;
        }
    }
    return pat;
}

uint8_t* FindUniquePattern(uint8_t* base, size_t size, const char* sig, size_t* outCount = nullptr) {
    auto pat = ParsePattern(sig);
    if (pat.empty() || size < pat.size()) return nullptr;

    uint8_t* found = nullptr;
    size_t count = 0;
    const size_t limit = size - pat.size();
    const uint8_t first = pat[0].val;
    const bool firstWild = pat[0].wild;

    for (size_t i = 0; i <= limit; ++i) {
        if (!firstWild && base[i] != first) continue;
        bool match = true;
        for (size_t j = 1; j < pat.size(); ++j) {
            if (!pat[j].wild && base[i + j] != pat[j].val) {
                match = false;
                break;
            }
        }
        if (match) {
            found = base + i;
            ++count;
        }
    }
    if (outCount) *outCount = count;
    return count == 1 ? found : nullptr;
}

bool InitTrampolinePool(uintptr_t nearAddr, uintptr_t moduleEnd) {
    constexpr uintptr_t kGranularity = 0x10000;
    constexpr uintptr_t kMaxRange = 0x70000000;

    auto tryAlloc = [](uintptr_t addr) -> uint8_t* {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof(mbi)) == 0) return nullptr;
        if (mbi.State != MEM_FREE) return nullptr;
        void* p = VirtualAlloc(reinterpret_cast<void*>(addr), 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        return static_cast<uint8_t*>(p);
    };

    // Search upward past module end first
    uintptr_t startUp = (moduleEnd + kGranularity - 1) & ~(kGranularity - 1);
    for (uintptr_t off = 0; off < kMaxRange; off += kGranularity) {
        uint8_t* p = tryAlloc(startUp + off);
        if (p) {
            g_trampBase = p;
            g_trampUsed = 0;
            g_trampCap = 0x1000;
            return true;
        }
    }
    // Fallback: search downward below module base
    uintptr_t startDown = nearAddr & ~(kGranularity - 1);
    for (uintptr_t off = kGranularity; off < kMaxRange && startDown > off; off += kGranularity) {
        uint8_t* p = tryAlloc(startDown - off);
        if (p) {
            g_trampBase = p;
            g_trampUsed = 0;
            g_trampCap = 0x1000;
            return true;
        }
    }
    return false;
}

uint8_t* AllocTrampoline(size_t bytes) {
    size_t aligned = (g_trampUsed + 15) & ~static_cast<size_t>(15);
    if (!g_trampBase || aligned + bytes > g_trampCap) return nullptr;
    uint8_t* p = g_trampBase + aligned;
    g_trampUsed = aligned + bytes;
    return p;
}

bool CanUseRel32(uintptr_t fromNextRip, uintptr_t toAddr) {
    intptr_t diff = static_cast<intptr_t>(toAddr) - static_cast<intptr_t>(fromNextRip);
    return diff >= INT32_MIN && diff <= INT32_MAX;
}

bool WriteMemory(uint8_t* dst, const void* src, size_t len) {
    DWORD oldProt = 0;
    if (!VirtualProtect(dst, len, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    std::memcpy(dst, src, len);
    DWORD tmp = 0;
    VirtualProtect(dst, len, oldProt, &tmp);
    FlushInstructionCache(GetCurrentProcess(), dst, len);
    return true;
}

// Install 5-byte E9 hook at function prologue (where first 5 bytes are a single non-RIP-relative instruction)
bool InstallPrologueHook5(uint8_t* target, void* detourFn, void** outOrigTramp) {
    uint8_t* tramp = AllocTrampoline(16);
    uint8_t* relay = AllocTrampoline(16);
    if (!tramp || !relay) return false;

    if (!CanUseRel32(reinterpret_cast<uintptr_t>(target) + 5, reinterpret_cast<uintptr_t>(relay)) ||
        !CanUseRel32(reinterpret_cast<uintptr_t>(tramp) + 10, reinterpret_cast<uintptr_t>(target) + 5)) {
        return false;
    }

    // Trampoline: [orig 5 bytes] + E9 <rel32 back to target+5>
    std::memcpy(tramp, target, 5);
    tramp[5] = 0xE9;
    int32_t backRel = static_cast<int32_t>((reinterpret_cast<uintptr_t>(target) + 5) - (reinterpret_cast<uintptr_t>(tramp) + 10));
    std::memcpy(tramp + 6, &backRel, 4);

    // Relay: FF 25 00 00 00 00 <abs64 detourFn>
    static const uint8_t kJmpAbs[6] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};
    std::memcpy(relay, kJmpAbs, 6);
    uint64_t detourAddr = reinterpret_cast<uint64_t>(detourFn);
    std::memcpy(relay + 6, &detourAddr, 8);

    // Patch target: E9 <rel32 to relay>
    uint8_t patch[5];
    patch[0] = 0xE9;
    int32_t fwdRel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(relay) - (reinterpret_cast<uintptr_t>(target) + 5));
    std::memcpy(patch + 1, &fwdRel, 4);

    if (!WriteMemory(target, patch, 5)) return false;
    *outOrigTramp = tramp;
    return true;
}

enum class Arg2Source {
    FromR8D,  // Site 2: mov edx, r8d
    KeepEDX,  // Site 3: edx already holds category
    FromR9D,  // Site 4: mov edx, r9d
};

enum class OutputXmm {
    Xmm6,  // Site 2
    Xmm7,  // Site 3
    Xmm2,  // Site 4
};

// Replace a 5-byte `cvtsi2ss xmmN, rax` instruction with `E8 <rel32 stub>`
bool InstallInlineScaleCall5(uint8_t* cvtSite, Arg2Source arg2Src, OutputXmm outXmm, void* helperFn) {
    std::vector<uint8_t> code;
    auto emit = [&](std::initializer_list<uint8_t> bytes) {
        code.insert(code.end(), bytes.begin(), bytes.end());
    };

    // Save volatile GPRs + align stack dynamically + save xmm0..xmm5
    emit({
        0x50,                         // push rax
        0x51,                         // push rcx
        0x52,                         // push rdx
        0x41, 0x50,                   // push r8
        0x41, 0x51,                   // push r9
        0x41, 0x52,                   // push r10
        0x41, 0x53,                   // push r11
        0x55,                         // push rbp
        0x48, 0x89, 0xE5,             // mov rbp, rsp
        0x48, 0x83, 0xE4, 0xF0,       // and rsp, -16
        0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00, // sub rsp, 0x80
        0x0F, 0x29, 0x44, 0x24, 0x20, // movaps [rsp+0x20], xmm0
        0x0F, 0x29, 0x4C, 0x24, 0x30, // movaps [rsp+0x30], xmm1
        0x0F, 0x29, 0x54, 0x24, 0x40, // movaps [rsp+0x40], xmm2
        0x0F, 0x29, 0x5C, 0x24, 0x50, // movaps [rsp+0x50], xmm3
        0x0F, 0x29, 0x64, 0x24, 0x60, // movaps [rsp+0x60], xmm4
        0x0F, 0x29, 0x6C, 0x24, 0x70, // movaps [rsp+0x70], xmm5
        0x89, 0xC1,                   // mov ecx, eax
    });

    if (arg2Src == Arg2Source::FromR8D) {
        emit({0x44, 0x89, 0xC2});     // mov edx, r8d
    } else if (arg2Src == Arg2Source::FromR9D) {
        emit({0x44, 0x89, 0xCA});     // mov edx, r9d
    }

    // mov rax, helperFn; call rax
    emit({0x48, 0xB8});
    uint64_t fnAddr = reinterpret_cast<uint64_t>(helperFn);
    for (int i = 0; i < 8; ++i) {
        code.push_back(static_cast<uint8_t>((fnAddr >> (i * 8)) & 0xFF));
    }
    emit({0xFF, 0xD0});               // call rax

    // Place returned float (xmm0) into requested output register
    if (outXmm == OutputXmm::Xmm6) {
        emit({0x0F, 0x28, 0xF0});                 // movaps xmm6, xmm0
    } else if (outXmm == OutputXmm::Xmm7) {
        emit({0x0F, 0x28, 0xF8});                 // movaps xmm7, xmm0
    } else {
        emit({0x0F, 0x29, 0x44, 0x24, 0x40});     // movaps [rsp+0x40], xmm0 (restored into xmm2)
    }

    // Restore xmm0..xmm5, stack, volatile GPRs, ret
    emit({
        0x0F, 0x28, 0x44, 0x24, 0x20, // movaps xmm0, [rsp+0x20]
        0x0F, 0x28, 0x4C, 0x24, 0x30, // movaps xmm1, [rsp+0x30]
        0x0F, 0x28, 0x54, 0x24, 0x40, // movaps xmm2, [rsp+0x40]
        0x0F, 0x28, 0x5C, 0x24, 0x50, // movaps xmm3, [rsp+0x50]
        0x0F, 0x28, 0x64, 0x24, 0x60, // movaps xmm4, [rsp+0x60]
        0x0F, 0x28, 0x6C, 0x24, 0x70, // movaps xmm5, [rsp+0x70]
        0x48, 0x89, 0xEC,             // mov rsp, rbp
        0x5D,                         // pop rbp
        0x41, 0x5B,                   // pop r11
        0x41, 0x5A,                   // pop r10
        0x41, 0x59,                   // pop r9
        0x41, 0x58,                   // pop r8
        0x5A,                         // pop rdx
        0x59,                         // pop rcx
        0x58,                         // pop rax
        0xC3,                         // ret
    });

    uint8_t* stub = AllocTrampoline(code.size());
    if (!stub) return false;
    if (!CanUseRel32(reinterpret_cast<uintptr_t>(cvtSite) + 5, reinterpret_cast<uintptr_t>(stub))) {
        return false;
    }

    std::memcpy(stub, code.data(), code.size());
    FlushInstructionCache(GetCurrentProcess(), stub, code.size());

    uint8_t patch[5];
    patch[0] = 0xE8; // call rel32
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (reinterpret_cast<uintptr_t>(cvtSite) + 5));
    std::memcpy(patch + 1, &rel, 4);
    return WriteMemory(cvtSite, patch, 5);
}

std::wstring GetSelfDirectory() {
    wchar_t buf[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(g_selfModule, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return {};
    std::wstring path(buf, n);
    size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"" : path.substr(0, slash);
}

} // namespace

extern "C" __declspec(dllexport) bool nioh3_plugin_initialize(const Nioh3PluginInitializeParam* param) {
    // NIOH3-Plugin-Loader triggers plugin init inside a CreateMutexA("Nioh3_Mutex") hook.
    // Preserve thread LastError so CreateDirectoryW / fopen(OPEN_ALWAYS) setting
    // ERROR_ALREADY_EXISTS (183) does not trip the game's single-instance check.
    ScopedLastError preserveLastError;

    std::wstring pluginsDir = (param && param->plugins_dir && *param->plugins_dir)
                                  ? Utf8ToWide(param->plugins_dir)
                                  : GetSelfDirectory();
    std::wstring gameRoot = (param && param->game_root_dir && *param->game_root_dir)
                                ? Utf8ToWide(param->game_root_dir)
                                : L"";

    g_iniPath = pluginsDir + L"\\SkillCapacityMultiplier.ini";
    if (!gameRoot.empty()) {
        std::wstring logsDir = gameRoot + L"\\logs";
        CreateDirectoryW(logsDir.c_str(), nullptr);
        g_logPath = logsDir + L"\\SkillCapacityMultiplier.log";
    } else {
        g_logPath = pluginsDir + L"\\SkillCapacityMultiplier.log";
    }

    EnsureIniExists();
    LoadConfigFromIni(false);

    LogLine("========================================");
    LogLine("SkillCapacityMultiplier v1.0.0 initializing (game=%s, ini=%s)",
            (param && param->game_version_string) ? param->game_version_string : "unknown",
            WideToUtf8(g_iniPath).c_str());
    LogLine("Config: Multiplier=%.3f (Common=%.3f Samurai=%.3f Ninja=%.3f), Rounding=%s, MultiplyPassiveBonus=%d, HotReload=%d",
            g_cfg.globalMultiplier, g_cfg.commonMultiplier, g_cfg.samuraiMultiplier, g_cfg.ninjaMultiplier,
            RoundingName(g_cfg.rounding), g_cfg.multiplyPassiveBonus ? 1 : 0, g_cfg.hotReload ? 1 : 0);

    HMODULE gameMod = GetModuleHandleW(nullptr);
    uint8_t* textBase = nullptr;
    size_t textSize = 0;
    uintptr_t moduleEnd = 0;
    if (!GetTextSection(gameMod, textBase, textSize, moduleEnd)) {
        LogLine("[ERROR] Failed to locate Nioh3.exe .text section.");
        return false;
    }

    const uintptr_t exeBase = reinterpret_cast<uintptr_t>(gameMod);
    if (!InitTrampolinePool(exeBase, moduleEnd)) {
        LogLine("[ERROR] Failed to allocate near-module executable trampoline page.");
        return false;
    }
    LogLine("Nioh3.exe base=0x%llX, .text=0x%llX (size=0x%zX), tramp=0x%llX",
            static_cast<unsigned long long>(exeBase),
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(textBase)),
            textSize,
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_trampBase)));

    // 1. Primary hook: GetCapMax_WithBonus (RVA 0x023FCB5C in v3.0.2.0)
    constexpr const char* kSigGetCapMax =
        "48 89 5C 24 08 57 48 83 EC 20 4C 8B C9 E8 ?? ?? ?? ?? "
        "49 8B 39 45 33 C0 8B D8 8D 42 EB 83 F8 01 77 1F 83 FA 15 "
        "B8 C3 33 00 00 B9 0A A9 00 00";
    size_t hits = 0;
    uint8_t* fnGetCapMax = FindUniquePattern(textBase, textSize, kSigGetCapMax, &hits);
    if (!fnGetCapMax) {
        LogLine("[ERROR] Primary AOB (GetCapMax_WithBonus) failed (hits=%zu).", hits);
        return false;
    }
    if (!InstallPrologueHook5(fnGetCapMax, reinterpret_cast<void*>(&Hook_GetCapMax),
                              reinterpret_cast<void**>(&g_origGetCapMax))) {
        LogLine("[ERROR] Failed to patch GetCapMax_WithBonus at RVA 0x%llX.",
                static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(fnGetCapMax) - exeBase));
        return false;
    }
    LogLine("[OK] Hooked GetCapMax_WithBonus at RVA 0x%llX",
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(fnGetCapMax) - exeBase));

    // 2. Optional inline site: Build Preset UI (branch 1: preset preview, cvtsi2ss xmm6, rax at +19)
    constexpr const char* kSigPresetUi1 =
        "42 8B 84 C1 F4 5F 00 00 42 03 84 C1 F0 5F 00 00 48 8B CF F3 48 0F 2A F0";
    if (uint8_t* p = FindUniquePattern(textBase, textSize, kSigPresetUi1, &hits)) {
        uint8_t* cvt = p + 19;
        if (InstallInlineScaleCall5(cvt, Arg2Source::FromR8D, OutputXmm::Xmm6,
                                    reinterpret_cast<void*>(&Helper_ScaleBySlot))) {
            LogLine("[OK] Hooked PresetUI_Site1 at RVA 0x%llX",
                    static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(cvt) - exeBase));
        } else {
            LogLine("[WARN] Failed to patch PresetUI_Site1.");
        }
    } else {
        LogLine("[WARN] PresetUI_Site1 AOB not found uniquely (hits=%zu); continuing.", hits);
    }

    // 3. Optional inline site: Build Preset UI (branch 2: current player, cvtsi2ss xmm7, rax at +16)
    constexpr const char* kSigPresetUi2 =
        "8B 84 D1 F4 5F 00 00 03 84 D1 F0 5F 00 00 8B 13 F3 48 0F 2A F8 E8";
    if (uint8_t* p = FindUniquePattern(textBase, textSize, kSigPresetUi2, &hits)) {
        uint8_t* cvt = p + 16;
        if (InstallInlineScaleCall5(cvt, Arg2Source::KeepEDX, OutputXmm::Xmm7,
                                    reinterpret_cast<void*>(&Helper_ScaleByCategory))) {
            LogLine("[OK] Hooked PresetUI_Site2 at RVA 0x%llX",
                    static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(cvt) - exeBase));
        } else {
            LogLine("[WARN] Failed to patch PresetUI_Site2.");
        }
    } else {
        LogLine("[WARN] PresetUI_Site2 AOB not found uniquely (hits=%zu); continuing.", hits);
    }

    // 4. Optional inline site: Auto-Equip capacity check (cvtsi2ss xmm2, rax at +16)
    constexpr const char* kSigAutoEquip =
        "43 8B 84 C8 F4 5F 00 00 43 03 84 C8 F0 5F 00 00 F3 48 0F 2A D0 E8 ?? ?? ?? ?? F3 0F 5C D0";
    if (uint8_t* p = FindUniquePattern(textBase, textSize, kSigAutoEquip, &hits)) {
        uint8_t* cvt = p + 16;
        if (InstallInlineScaleCall5(cvt, Arg2Source::FromR9D, OutputXmm::Xmm2,
                                    reinterpret_cast<void*>(&Helper_ScaleBySlot))) {
            LogLine("[OK] Hooked AutoEquip_Site at RVA 0x%llX",
                    static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(cvt) - exeBase));
        } else {
            LogLine("[WARN] Failed to patch AutoEquip_Site.");
        }
    } else {
        LogLine("[WARN] AutoEquip_Site AOB not found uniquely (hits=%zu); continuing.", hits);
    }

    LogLine("SkillCapacityMultiplier initialized successfully.");
    return true;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    ScopedLastError preserveLastError;
    if (reason == DLL_PROCESS_ATTACH) {
        g_selfModule = hModule;
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}
