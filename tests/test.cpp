// Runs the plugin against a small stand-in for the game's memory.
#include "../src/barber_unlocked.cpp"
#include <map>
#include <string>
#include <vector>
static std::map<uint32_t, std::string> g_text{{0x1111, "Smart Stubble"}, {0x2222, "Label 2"}, {0x3333, "Other"}};
static vise_tick_fn g_fn; static int failed; static std::string g_log;
#define CHECK(x) do { bool o_ = (x); std::printf("%s  %s\n", o_ ? "ok    " : "FAILED", #x); failed += !o_; } while (0)
static uint8_t recs[2][0x58];
static uint8_t* lookup_c(uint8_t* store, uint32_t kit) { return kit == kShaveKit ? recs[store[0]] : nullptr; }
extern "C" __declspec(dllexport) int run_tests() { std::setvbuf(stdout, nullptr, _IONBF, 0);
    auto* img = (uint8_t*)VirtualAlloc(nullptr, extshops::kImageSize1021, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    *(uint16_t*)img = 0x5A4D; *(int32_t*)(img + 0x3C) = 0x100; *(uint32_t*)(img + 0x100) = 0x4550;
    *(uint32_t*)(img + 0x100 + 24 + 56) = extshops::kImageSize1021;
    // native handler: cmp [rcx+10h],0 ; js stub ; mov rax,[rcx+8] ; mov qword [rax],0 ; ret ; stub: mov rax,hash ; ret
    uint8_t h[] = {0x83,0x79,0x10,0,0x78,0x0C,0x48,0x8B,0x41,0x08,0x48,0xC7,0,0,0,0,0,0xC3,0x48,0xB8,0,0,0,0,0,0,0,0,0xC3};
    std::memcpy(h + 20, &kSourceHash, 8); std::memcpy(img + kSourceRva, h, sizeof h);
    uint8_t* k = img + kKitLookup; std::memcpy(k, kKitLookupCode, 13);
    *(int32_t*)(k + 13) = (int32_t)(kStores - (kKitLookup + 17));
    const uint8_t j[] = {0xFF,0x25,0,0,0,0}; std::memcpy(k + 17, j, 6); *(void**)(k + 23) = (void*)&lookup_c;
    static uint8_t stores[0x30 * 34] = {}; stores[0] = 0; stores[0x28] = 1; stores[0x30] = 1; stores[0x30 + 0x28] = 1;
    *(uint8_t**)(img + kStores) = stores;
    for (int i = 0; i < 2; ++i) { auto* v = (uint32_t*)recs[i]; v[0] = kShaveKit; v[1] = kShaveBase; v[6] = kBeardCategory; }
    ((uint32_t*)recs[1])[1] = 0x1234; // built on another part: must be left alone
    struct L { uint32_t t, z; const uint32_t* v; uint16_t c, cap; uint32_t p; };
    static uint32_t a = kOldLabel, b = kOldLabel, d = 0x3333; static L ls[] = {{0x73186832,0,&a,1,1,0},{0x1E32A1BB,0,&b,1,1,0},{0x00DCA6E6,0,&d,1,1,0}};
    static uint8_t ui[0x30 * 3] = {}; *(uint32_t*)ui = 5; *(uint32_t*)(ui + 0x30) = kShaveItem; *(L**)(ui + 0x40) = ls; *(uint16_t*)(ui + 0x48) = 3; *(uint32_t*)(ui + 0x60) = 0xFFFFFFF0;
    static uint8_t db[0x120] = {}; *(uint8_t**)(db + 0x110) = ui; *(uint16_t*)(db + 0x118) = 3; *(uint8_t**)(img + kUiDb) = db;
    vise_host_api_v1 H{}; H.size = sizeof H; H.abi_major = VISE_ABI_MAJOR; H.abi_minor = 6;
    H.log = [](void*, vise_log_level_t, vise_str_view_t m) { g_log.assign(m.data, m.len); std::printf("   log: %.*s\n", (int)m.len, m.data); };
    static uint8_t* im; im = img; H.target_image = [](void*, vise_target_image_info_v1* o) { o->base_address = (uint64_t)im; o->image_size = extshops::kImageSize1021; return VISE_OK; };
    H.register_tick = [](void*, vise_tick_fn f, void*, vise_handle_t* o) { g_fn = f; o->id = 1; return VISE_OK; };
    H.unregister_tick = [](void*, vise_handle_t) { return VISE_OK; };
    H.resolve_native_name = [](void*, vise_str_view_t n, uint64_t* o) { *o = std::string(n.data, n.len) == "VISE::_GET_TEXT_LABEL" ? 1 : 2; return VISE_OK; };
    H.invoke_native = [](void*, uint64_t n, vise_native_ctx_v1* c) { auto& t = g_text[(uint32_t)c->args[0]];
        if (n == 1) { std::strcpy((char*)c->args[1], t.c_str()); c->returns[0] = t.size(); } else { t = (const char*)c->args[1]; c->returns[0] = 1; } return VISE_OK; };
    vise_plugin_info_v1 info{}; CHECK(vise_plugin_init(&H, &info) == VISE_OK); g_fn(nullptr, 0.03);
    auto ask = [&](uint32_t item, uint32_t list) { uint64_t ar[5] = {item, list}, r[4] = {7}; Ctx c{ar, r, 5, 0}; ((Handler)(img + kSourceRva))(&c); return (r[0] & 0xFF) != 0; };
    CHECK(ask(kShaveItem, kJasonBarber)); CHECK(ask(0x04BCFEF3, kJasonBarber)); CHECK(ask(0x00186F21, kLuciaBarber));
    CHECK(ask(0xD7286217, kLuciaBarber) && ask(0x747A2E80, kLuciaBarber)); // Lucia's make-up
    CHECK(ask(0x0356053F, kNailSalon) && ask(0xFE6BFB6B, kNailSalon));     // nails, first and last of the list
    CHECK(!ask(0x007D4C62, kNailSalon));    // nails no shop sells stay closed
    CHECK(!ask(0x0356053F, kLuciaBarber) && !ask(0x04BCFEF3, kNailSalon)); // nails only in the nail salon
    CHECK(g_nails_asked.load() == 4 && g_nails_opened.load() == 2);
    CHECK(!ask(0x04BCFEF3, kLuciaBarber));  // Jason's beard is not sold to Lucia
    CHECK(!ask(0x04BCFEF3, 0x5552F91C));    // the tattoo shop is unchanged
    CHECK(!ask(0x12345678, kJasonBarber));  // unknown items are unchanged
    Ctx q{nullptr, nullptr, -1, 0}; ((Handler)(img + kSourceRva))(&q); CHECK(true); // a call that only asks for the hash does not crash
    CHECK(((uint32_t*)recs[0])[1] == 0 && ((uint32_t*)recs[0])[0] == kShaveKit && ((uint32_t*)recs[0])[6] == kBeardCategory);
    CHECK(((uint32_t*)recs[1])[1] == 0x1234);
    CHECK(*ls[0].v == g_new_label && *ls[1].v == g_new_label && *ls[2].v == 0x3333 && a == kOldLabel); // shared label memory is unchanged
    CHECK(shave_label() == 0);
    { MEMORY_BASIC_INFORMATION m; VirtualQuery(img, &m, sizeof m); peek(nullptr, &m, 4); int x; CHECK(!peek((void*)0x10, &x, 4)); } // a bad address does not crash
    ((uint32_t*)recs[0])[1] = kShaveBase; Sleep(260); g_fn(nullptr, 0.03); CHECK(((uint32_t*)recs[0])[1] == 0); // the store is loaded again
    LARGE_INTEGER f, s, e; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&s); for (int i = 0; i < 20000; ++i) shave_kits(); QueryPerformanceCounter(&e);
    std::printf("one check: %.3f us (4 times a second)\n", double(e.QuadPart - s.QuadPart) * 50.0 / f.QuadPart);
    LARGE_INTEGER t0, t1; QueryPerformanceCounter(&t0); for (int i = 0; i < 1000000; ++i) ask(0x12345678, kJasonBarber); QueryPerformanceCounter(&t1);
    std::printf("hook: %.3f us a call\n", double(t1.QuadPart - t0.QuadPart) / f.QuadPart);
    vise_plugin_shutdown(&H); CHECK(!ask(0x04BCFEF3, kJasonBarber));
    std::printf(failed ? "FAILED %d\n" : "ALL PASSED\n", failed); return failed;
}
