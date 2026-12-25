// The Pokémon Legends: Z-A mod library (libpn_mod_plza.so): the conversation box at the picture's shape (plza_msgbox.c), behind the observation gate of that
// game's patches.tsv. The host opens it only when the loaded modules name its gate (dm/host/hle_mod.c); it reaches the host only through the table dm_mod_init is
// given (dm/host/dm_mod.h).
#pragma once
#include "dm_mod.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The gate number of the game's patches.tsv row (0x27), pinned in peanuts/obs-gates.tsv: a pack keeps the numbers it was rewritten with
enum { OBS_PLZA_MSGBOX = 39 };

extern const dm_mod_host_t *plza_host;   // mod_plza.c (the tests give their own)
#define LOG(...) plza_host->log(__VA_ARGS__)

int plza_msgbox_attach(void);    // plza_msgbox.c: its gate (0, or -1 when the host refused it)
