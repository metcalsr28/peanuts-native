// The Pokémon Legends: Z-A mod library (plza_msgbox.c, mod_plza.c) against a host table of the test's (dm/host/dm_mod.h): t_plza <shape> with the shape as the
// launcher passes it (DM_VK_PICTURE_ASPECT; "none" unset, "other-build" 4:3 with another main build). At 4:3 on main 2.0.2 the gate widens the pane L_msg_00 once,
// however often it runs, widens a pane made anew at the same address from its own scale, never forgets the pane in use, and leaves a pane of another name or with
// a scale no layout has alone. At any other shape, without one, or at another build no byte of a pane changes
#include "../plza_msgbox.c"
#include "../mod_plza.c"
#include <assert.h>
#include <stdarg.h>

static const char *t_build = PLZA_MAIN_BUILD;
static void (*t_fn)(uint64_t *, int); static int t_no, t_refuse, t_logs; static char t_last[512];
static void t_log(const char *fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(t_last, sizeof t_last, fmt, a); va_end(a); fprintf(stderr, "%s\n", t_last); t_logs++; }
static int t_gate(const char *name, int number, void (*fn)(uint64_t *, int)) { assert(!strcmp(name, "OBS_PLZA_MSGBOX")); if (t_refuse) return -1; t_no = number; t_fn = fn; return 0; }
static const char *t_main_build(void) { return t_build; }
static const dm_mod_host_t t_host = {.abi = DM_MOD_ABI, .size = sizeof(dm_mod_host_t), .log = t_log, .gate = t_gate, .main_build = t_main_build};

typedef struct { _Alignas(8) uint8_t b[0x108]; } pane_t;
static void make(pane_t *p, const char *name, float sx) {
    memset(p, 0xa5, sizeof *p);
    float v[4] = {sx, 1.0f, 1059.0f, 197.0f}, pos[3] = {0, -393.0f, 0}; memcpy(p->b + 0x48, v, sizeof v); memcpy(p->b + 0x30, pos, sizeof pos);
    p->b[0x58] = 0x01; memset(p->b + 0xb0, 0, 25); memcpy(p->b + 0xb0, name, strlen(name));
}
static float sx(const pane_t *p) { return rdf(p->b, 0x48); }
static void hit(pane_t *p) { uint64_t r[32] = {0}, was[32]; r[0] = (uint64_t)(uintptr_t)p; memcpy(was, r, sizeof r); t_fn(r, 0); assert(!memcmp(r, was, sizeof r)); }   // (no register changed)

int main(int argc, char **argv) {
    assert(argc == 2);
    const char *a = argv[1]; int other = !strcmp(a, "other-build"), on = !strcmp(a, "4:3") || !strcmp(a, "1.3333");
    if (strcmp(a, "none")) setenv("DM_VK_PICTURE_ASPECT", other ? "4:3" : a, 1); else unsetenv("DM_VK_PICTURE_ASPECT");
    if (other) t_build = "0123456789abcdef0123456789abcdef";
    assert(dm_mod_gates[0] == OBS_PLZA_MSGBOX && !dm_mod_gates[1]);
    dm_mod_host_t bad = t_host; bad.abi = DM_MOD_ABI + 1; assert(dm_mod_init(&bad) < 0 && !t_fn);
    bad = t_host; bad.size = (uint32_t)offsetof(dm_mod_host_t, main_build); assert(dm_mod_init(&bad) < 0 && !t_fn);   // a host without the field it uses
    t_refuse = 1; assert(dm_mod_init(&t_host) < 0); t_refuse = 0;
    assert(dm_mod_init(&t_host) == 0 && t_fn && t_no == 39 && t_logs == 1);   // one line says whether it is on, or why not
    assert((strstr(t_last, "left as the game draws it") == NULL) == on);

    pane_t p, q, was;
    make(&p, "L_msg_00", 1.0f); was = p; hit(&p);
    { uint64_t r[32] = {0}; t_fn(r, 0); }   // no pane
    if (!on) { assert(!memcmp(&p, &was, sizeof p) && t_logs == 1); return 0; }
    const float f = 4.0f / 3.0f, e = 1e-3f;
    assert(fabsf(sx(&p) - f) < e && p.b[0x58] == 0x11 && t_logs == 2 && strstr(t_last, "plza message box: widened L_msg_00 "));
    float set = sx(&p); memcpy(was.b + 0x48, &set, 4); was.b[0x58] = 0x11; assert(!memcmp(&p, &was, sizeof p));   // the x scale and the flag, nothing else
    p.b[0x58] = 0x01; for (int i = 0; i < 1000; i++) hit(&p);
    assert(sx(&p) == set && p.b[0x58] == 0x01 && t_logs == 2);   // again and again: not compounded, not marked again
    make(&p, "L_msg_00", 1.0f); hit(&p); assert(sx(&p) == set && p.b[0x58] == 0x11);   // made anew at the same address
    make(&p, "L_msg_00", 0.9f); hit(&p); assert(fabsf(sx(&p) - 0.9f * f) < e);         // from its own scale, whatever it is
    set = sx(&p);
    static pane_t many[3 * SEEN_MAX];   // panes made elsewhere while p stays in use: p is never forgotten, so never widened again
    for (size_t i = 0; i < sizeof many / sizeof *many; i++) { make(&many[i], "L_msg_00", 1.0f); hit(&many[i]); assert(fabsf(sx(&many[i]) - f) < e); hit(&p); assert(sx(&p) == set); }
    const char *not_ours[] = {"L_msg_sys_00", "L_msg_btl_00", "L_msg_hl_00", "L_msg_0", "L_msg_001", "", "\xff\x01zz"};
    for (size_t i = 0; i < sizeof not_ours / sizeof *not_ours; i++) { make(&q, not_ours[i], 1.0f); was = q; hit(&q); assert(!memcmp(&q, &was, sizeof q)); }
    float odd[] = {0.0f, -1.0f, NAN, INFINITY, 100.0f};
    for (size_t i = 0; i < sizeof odd / sizeof *odd; i++) { make(&q, "L_msg_00", odd[i]); was = q; hit(&q); assert(!memcmp(&q, &was, sizeof q)); }
    int n = t_logs; for (int i = 0; i < 500; i++) { make(&q, "other", 1.0f); hit(&q); } assert(t_logs <= LOG_MAX + 1 && t_logs >= n);   // the log stays short
    return 0;
}
