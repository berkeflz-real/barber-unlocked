// Barber Unlocked 1.0.0 - a VISE plugin for GTA VI 1.0.2.1 (story mode).
//  1. Every barber sells all the styles the game has for that kind of barber, signature styles and
//     Lucia's make-up included. Every nail salon sells all the nail styles nail salons have.
//  2. Jason can be clean-shaven: the "Smart Stubble" tile draws no beard, and is named "Shaves".
// It adds no items and loads no NPC styles.
//
// Copyright (C) 2026 berkeflz-real. This program is free software under the GNU General Public License, version 3;
// it comes with ABSOLUTELY NO WARRANTY. See LICENSE.
// Addresses, item lists and helper code: ExtendedShops 1.1.2, Copyright (C) 2026 iMex6K, GPL-3.0.
#include "MinHook.h"
#include "barber_lists.hpp"
#include "game_image.hpp"
#include "vise.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <iterator>

namespace {

struct Ctx { uint64_t* args; uint64_t* result; int32_t arg_count, reserved; };
using Handler = void (*)(Ctx*);

constexpr uint32_t kJasonBarber = 0x50D3744Eu, kLuciaBarber = 0x1546FB62u, kNailSalon = 0x817A7937u;
constexpr uint32_t kSourceRva = 0x03E8E090u; // ITEMDATABASE::_ITEMDATABASE_IS_SOURCE_LIST_ITEM
constexpr uint64_t kSourceHash = 0xD790C2F4B1F419C5ull;
constexpr uint32_t kShaveItem = 0x96D6A1F0u, kShaveKit = 0x6527AF78u; // Smart Stubble and its one part
constexpr uint32_t kShaveBase = 0x6B04D5EEu, kBeardCategory = 0x44D2709Fu;
// The tile's name label, and the game's own "Shaves" label, so the name follows the game's language.
constexpr uint32_t kOldLabel = 0xEF9547B7u;
const uint32_t g_new_label = 0x6683B22Bu;
constexpr uintptr_t kStores = 0x0AB566C0, kKitLookup = 0x00065FB0, kUiDb = 0x0ABB75A0;
constexpr uint8_t kKitLookupCode[] = {0x0F, 0xB6, 0xC1, 0x48, 0x8D, 0x0C, 0x40, 0xC1, 0xE1, 0x04, 0x48, 0x03, 0x0D};

const vise_host_api_v1* g_host = nullptr;
vise_handle_t g_tick{};
uintptr_t g_base = 0;
Handler g_orig = nullptr;
std::atomic<uint32_t> g_opened{0};
std::atomic<uint32_t> g_last{0};
std::atomic<uint32_t> g_nails_asked{0}, g_nails_opened{0};

void say(vise_log_level_t level, const char* text)
{
    char line[220];
    const int n = std::snprintf(line, sizeof line, "barber_unlocked: %s", text);
    g_host->log(g_host->ctx, level, {line, static_cast<decltype(vise_str_view_t::len)>(std::min<int>(n, sizeof line - 1))});
}

// VirtualQuery takes milliseconds in this process. These two are fast, and return false on a bad address instead of crashing.
bool peek(const void* at, void* out, size_t n)
{
    SIZE_T done = 0;
    return at && ReadProcessMemory(GetCurrentProcess(), at, out, n, &done) && done == n;
}
bool poke(void* at, const void* src, size_t n)
{
    SIZE_T done = 0;
    return WriteProcessMemory(GetCurrentProcess(), at, src, n, &done) && done == n;
}

template <size_t N> bool in(const uint32_t (&list)[N], uint32_t v) { return std::binary_search(std::begin(list), std::end(list), v); }

} // namespace

// True when `item` is a style of the kind of shop `list` stands for.
static bool sells(uint32_t item, uint32_t list)
{
    return (list == kJasonBarber && in(kJason, item)) || (list == kLuciaBarber && in(kLucia, item)) ||
           (list == kNailSalon && in(kNails, item));
}

// A beard part's record: +0 part, +4 base part, +8 / +0xC number of pieces, +0x10 pieces, +0x18 category.
// 6527AF78 has no pieces of its own (count 0): it takes them all from its base part 6B04D5EE. Without that link there
// is nothing to draw; the game has empty records like that itself. The base part, which NPCs use too, is not touched.
// 1: changed, 0: empty already, -1: not what we expect.
static int empty_beard(uint8_t* rec)
{
    uint32_t v[7];
    if (!peek(rec, v, sizeof v) || v[0] != kShaveKit || v[2] != 0 || v[3] != 0 || v[6] != kBeardCategory)
        return -1;
    if (v[1] == 0)
        return 0;
    const uint32_t zero = 0;
    return v[1] == kShaveBase && poke(rec + 4, &zero, 4) ? 1 : -1;
}

namespace {

void detour(Ctx* c)
{
    g_orig(c);
    if (c->arg_count < 2 || !c->args || !c->result)
        return;
    const uint32_t item = static_cast<uint32_t>(c->args[0]), list = static_cast<uint32_t>(c->args[1]);
    if (list == kNailSalon)
        g_nails_asked.fetch_add(1, std::memory_order_relaxed);
    if (c->result[0] & 0xFF)
        return;
    if (sells(item, list)) {
        c->result[0] = 1;
        if (list == kNailSalon) {
            g_nails_opened.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        g_last.store(item, std::memory_order_relaxed);
        g_opened.fetch_add(1, std::memory_order_relaxed);
    }
}

void shave_kits()
{
    static uint32_t told = 0;
    const uint8_t* stores = nullptr;
    if (!peek(reinterpret_cast<const void*>(g_base + kStores), &stores, 8) || !stores)
        return;
    using Lookup = uint8_t* (*)(uint32_t, uint32_t);
    for (uint32_t s = 0; s < 32; ++s) {
        uint8_t store[0x30];
        if (!peek(stores + s * 0x30, store, sizeof store) || store[0x28] != 1)
            break;
        uint8_t* rec = reinterpret_cast<Lookup>(g_base + kKitLookup)(s, kShaveKit);
        uint32_t v[7];
        if (!rec || !peek(rec, v, sizeof v))
            continue;
        const int r = empty_beard(rec);
        if (r && !(told & (1u << s))) {
            told |= 1u << s;
            char t[160];
            std::snprintf(t, sizeof t, "clean shave, store %u: %s (part %08X, base %08X, pieces %u, category %08X)", s,
                          r > 0 ? "ready" : "NOT RECOGNISED, left alone", v[0], v[1], v[2], v[6]);
            say(r > 0 ? VISE_LOG_INFO : VISE_LOG_WARN, t);
        }
    }
}

// The tile's name is found in the game's item table (sorted, 0x30 bytes each); only this item is pointed at the new label.
// 1: changed, 0: new already, -1: the table is not ready or not what we expect.
int shave_label()
{
    struct Label { uint32_t type, zero; const uint32_t* values; uint16_t count, cap; uint32_t pad; };
    static_assert(sizeof(Label) == 24);
    const uint8_t *db = nullptr, *arr = nullptr;
    uint16_t n = 0;
    if (!peek(reinterpret_cast<const void*>(g_base + kUiDb), &db, 8) || !db || !peek(db + 0x110, &arr, 8) ||
        !peek(db + 0x118, &n, 2) || !arr || !n)
        return -1;
    size_t lo = 0, hi = n;
    uint32_t k = 0;
    while (lo < hi) {
        const size_t mid = (lo + hi) / 2;
        if (!peek(arr + mid * 0x30, &k, 4))
            return -1;
        (k < kShaveItem) ? lo = mid + 1 : hi = mid;
    }
    uint8_t e[0x30];
    if (lo >= n || !peek(arr + lo * 0x30, e, sizeof e))
        return -1;
    uint8_t* labels;
    uint16_t count;
    std::memcpy(&k, e, 4);
    std::memcpy(&labels, e + 0x10, 8);
    std::memcpy(&count, e + 0x18, 2);
    if (k != kShaveItem || !labels || !count || count > 8)
        return -1;
    int result = -1;
    for (uint16_t i = 0; i < count; ++i) {
        Label l;
        uint32_t now = 0;
        if (!peek(labels + i * sizeof(Label), &l, sizeof l) || l.count != 1 || !peek(l.values, &now, 4))
            continue;
        if (now == g_new_label)
            result = std::max(result, 0);
        else if (now == kOldLabel) {
            const uint32_t* to = &g_new_label; // this file stays loaded while the game runs (DllMain)
            if (poke(labels + i * sizeof(Label) + offsetof(Label, values), &to, 8))
                result = 1;
        }
    }
    return result;
}

void install()
{
    const uintptr_t at = g_base + kSourceRva;
    if (!extshops::is_native_handler(at, kSourceHash)) {
        say(VISE_LOG_WARN, "barber list code not recognised (other game version?): signature styles stay as they are");
        return;
    }
    MH_STATUS st = MH_Initialize();
    if (st == MH_OK || st == MH_ERROR_ALREADY_INITIALIZED)
        st = MH_CreateHook(reinterpret_cast<void*>(at), reinterpret_cast<void*>(&detour), reinterpret_cast<void**>(&g_orig));
    if (st == MH_OK)
        st = MH_EnableHook(reinterpret_cast<void*>(at));
    say(st == MH_OK ? VISE_LOG_INFO : VISE_LOG_WARN,
        st == MH_OK ? "every barber and nail salon sells every style" : "hook failed: signature styles stay as they are");
}

void work()
{
    static uint64_t next = 0, next_name = 0, next_log = 0;
    static int start = 0; // 0: looking for the game, 1: running, 2: off
    const uint64_t now = GetTickCount64();
    if (now < next || start == 2)
        return;
    next = now + 250;
    if (start == 0) {
        vise_target_image_info_v1 image{};
        image.size = sizeof image;
        if (g_host->abi_minor >= 2 && g_host->target_image && g_host->target_image(g_host->ctx, &image) == VISE_OK &&
            image.image_size == extshops::kImageSize1021)
            g_base = static_cast<uintptr_t>(image.base_address);
        else
            g_base = extshops::find_game_image(); // slow (0.25 s)
        if (!g_base) {
            next = now + 5000;
            return;
        }
        start = 1;
        install();
        if (std::memcmp(reinterpret_cast<const void*>(g_base + kKitLookup), kKitLookupCode, sizeof kKitLookupCode) != 0) {
            say(VISE_LOG_WARN, "beard store code not recognised (other game version?): clean shave is off");
            start = 2;
            return;
        }
    }
    shave_kits();
    if (now >= next_name) {
        const int r = shave_label();
        if (r > 0)
            say(VISE_LOG_INFO, "tile renamed: Smart Stubble -> Shaves");
        next_name = now + (r >= 0 ? 30000 : 3000);
    }
    static uint32_t told = 0;
    const uint32_t opened = g_opened.load(std::memory_order_relaxed);
    if (opened != told && now >= next_log) {
        char t[120];
        std::snprintf(t, sizeof t, "styles this barber did not sell, opened: %u so far, last %08X", opened,
                      g_last.load(std::memory_order_relaxed));
        say(VISE_LOG_INFO, t);
        told = opened;
        next_log = now + 10000;
    }
    static uint32_t nails_told = 0;
    static uint64_t next_nails = 0;
    const uint32_t asked = g_nails_asked.load(std::memory_order_relaxed);
    if (asked != nails_told && now >= next_nails) {
        char t[120];
        std::snprintf(t, sizeof t, "nail salon: %u checks so far, %u opened", asked,
                      g_nails_opened.load(std::memory_order_relaxed));
        say(VISE_LOG_INFO, t);
        nails_told = asked;
        next_nails = now + 10000;
    }
}

void VISE_CALL tick(void*, double) { work(); }

} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (!host || !info || host->abi_major != VISE_ABI_MAJOR || host->abi_minor < 1)
        return VISE_ERR_ABI_MISMATCH;
    info->size = sizeof *info;
    info->abi_major = VISE_ABI_MAJOR;
    info->abi_minor = 1;
    info->name = {"Barber Unlocked", 15};
    info->version = {"1.0.0", 5};
    info->author = {"berkeflz-real", 13};
    g_host = host;
    return host->register_tick(host->ctx, &tick, nullptr, &g_tick);
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    if (vise_handle_valid(g_tick))
        host->unregister_tick(host->ctx, g_tick);
    if (g_orig)
        MH_DisableHook(MH_ALL_HOOKS);
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        HMODULE pinned = nullptr; // never unloaded while the game may return through the hook
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                           reinterpret_cast<LPCWSTR>(&DllMain), &pinned);
    }
    return TRUE;
}
