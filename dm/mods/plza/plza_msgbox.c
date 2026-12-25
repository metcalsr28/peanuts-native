// Pokémon Legends: Z-A (0100F43008C44000, main 2.0.2): the conversation box keeps its proportions when the picture fills a 4:3 screen (Game settings › Display ›
// Fill the screen, game.tsv aspect_plan). The game lays its 2D layer out for 16:9 and the picture stretches it over the screen, so everything in it stands 4/3 too
// tall. The conversation box has room at both sides, so it alone is made wider by the same factor about its own centre: its height, place and line breaks stay.
//
// The UI is nn::ui2d. The resident message window's update (main+0xae11d4) looks two panes of its layout (message_resident) up by name when a message is to
// show, L_msg_sys_00 (system messages) and L_msg_00 (conversations), and sets each one's visible bit. The gate (patches.tsv OBS_PLZA_MSGBOX) is on the first
// instruction after the second lookup's null check (main+0xae1298, ldrb w9,[x0,#0x58]): x0 is L_msg_00's nn::ui2d::Pane. A pane's scale goes into its matrix
// (main+0x264424c) and its children inherit that, so the box, its text and its arrow widen together. Battle, system, Holo Caster and phone messages and choice
// lists have panes or layouts of their own and never come here; the cutscene window (message_demo) does not either.
// The factor is 16:9 over the picture's shape (DM_VK_PICTURE_ASPECT, as the aspect rows read it), taken at 4:3 only: with bars (Fit), another shape or another
// build of main nothing is written and one log line says why.
#include "plza.h"
#include <math.h>
#include <pthread.h>

#define PLZA_MAIN_BUILD "b1f12fd919eae86ab8a978317677e64b"
#define PLZA_PANE "L_msg_00"
// nn::ui2d::Pane in this build: position +0x30 (x y z), scale +0x48 (x y), size +0x50 (w h), flags +0x58 (bit 0 visible, bit 4 its matrix is to be made again),
// name +0xb0 (24 letters and a NUL, in the pane itself)
enum { PANE_POS = 0x30, PANE_SCALE = 0x48, PANE_SIZE = 0x50, PANE_FLAGS = 0x58, PANE_NAME = 0xb0, FLAG_DIRTY = 0x10 };

static float g_factor;   // 0: the library changes nothing
static const char *g_why = "";

static double parse_shape(const char *e) {
    if (!e || !*e) return 0;
    double w = 0, h = 0;
    if (sscanf(e, "%lf:%lf", &w, &h) == 2 && w > 0 && h > 0) return w / h;
    w = atof(e); return w > 0 ? w : 0;
}
static void decide(void) {
    const char *b = plza_host->main_build(), *e = getenv("DM_VK_PICTURE_ASPECT");
    double s = parse_shape(e);
    g_factor = 0;
    if (!b || strcmp(b, PLZA_MAIN_BUILD)) g_why = "another build of main";
    else if (!s) g_why = "no picture shape is set (Fit, the game's own 16:9)";
    else if (fabs(s - 4.0 / 3.0) > 0.01) g_why = "the picture is not 4:3";
    else g_factor = (float)(16.0 / 9.0 / s);
    if (g_factor > 0) LOG("plza message box: %s is made %.4f times as wide (DM_VK_PICTURE_ASPECT=%s)", PLZA_PANE, g_factor, e);
    else LOG("plza message box: left as the game draws it: %s (main %s, DM_VK_PICTURE_ASPECT=%s)", g_why, b && *b ? b : "unknown", e && *e ? e : "unset");
}

// The panes widened so far and the scale each was given. The gate runs at every message and the pane keeps its scale between them: a pane that still has the scale
// it was given is left alone, so the factor never goes on twice. A pane made anew (at a new address or at one used before) has the layout's own scale again and is
// widened from that. The least recently seen entry makes room, so the pane in use is never forgotten
enum { SEEN_MAX = 16, LOG_MAX = 40 };
static struct seen { uint8_t *pane; float set; uint64_t at; } g_seen[SEEN_MAX];
static uint64_t g_clock; static int g_logs;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static float rdf(const uint8_t *p, int off) { float f; memcpy(&f, p + off, sizeof f); return f; }
static void widen(uint8_t *pane) {
    char name[25]; memcpy(name, pane + PANE_NAME, 24); name[24] = 0;
    int say = g_logs < LOG_MAX;
    if (strcmp(name, PLZA_PANE)) {   // not the pane the gate is for: its name is shown only when it is plain letters
        for (char *c = name; *c; c++) if (*c < 0x20 || *c > 0x7e) *c = '?';
        if (say) { g_logs++; LOG("[RED] plza message box: pane %p is named '%s', not %s: left as it is", (void *)pane, name, PLZA_PANE); }
        return;
    }
    float sx = rdf(pane, PANE_SCALE), sy = rdf(pane, PANE_SCALE + 4);
    struct seen *slot = &g_seen[0];
    for (int i = 0; i < SEEN_MAX; i++) {
        if (g_seen[i].pane == pane) { slot = &g_seen[i]; break; }
        if (g_seen[i].at < slot->at) slot = &g_seen[i];
    }
    if (slot->pane == pane && slot->set == sx) { slot->at = ++g_clock; return; }   // widened already
    if (!(sx > 0.05f && sx < 4.0f)) {   // (also not a number) no scale the layout would have: not taken as the original
        if (say) { g_logs++; LOG("[RED] plza message box: %s %p has the scale %.4f x %.4f: left as it is", name, (void *)pane, sx, sy); }
        return;
    }
    float want = sx * g_factor;
    memcpy(pane + PANE_SCALE, &want, sizeof want);
    pane[PANE_FLAGS] |= FLAG_DIRTY;   // (the game's own store after the gate keeps every bit but the visible one)
    slot->pane = pane; slot->set = want; slot->at = ++g_clock;
    if (say) { g_logs++; LOG("plza message box: widened %s %p at %.1f, %.1f size %.1f x %.1f: scale %.4f x %.4f -> %.4f x %.4f", name, (void *)pane, rdf(pane, PANE_POS), rdf(pane, PANE_POS + 4),
                             rdf(pane, PANE_SIZE), rdf(pane, PANE_SIZE + 4), sx, sy, want, sy); }
}
static void msgbox(uint64_t *r, int param) {
    (void)param;
    if (!(g_factor > 0) || !r[0]) return;
    pthread_mutex_lock(&g_lock);
    widen((uint8_t *)(uintptr_t)r[0]);
    pthread_mutex_unlock(&g_lock);
}

int plza_msgbox_attach(void) {   // mod_plza.c's init: main is loaded by now, so its build is known
    if (plza_host->gate("OBS_PLZA_MSGBOX", OBS_PLZA_MSGBOX, msgbox)) return -1;
    decide();
    return 0;
}
