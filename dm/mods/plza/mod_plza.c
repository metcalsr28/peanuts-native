// The Pokémon Legends: Z-A mod library's entry (dm/host/dm_mod.h): the gate it serves, and its init, which keeps the host's table and registers the gate
#include "plza.h"

const dm_mod_host_t *plza_host;

__attribute__((visibility("default"))) const int dm_mod_gates[] = {OBS_PLZA_MSGBOX, 0};

__attribute__((visibility("default"))) int dm_mod_init(const dm_mod_host_t *host) {
    if (!host || host->abi != DM_MOD_ABI || host->size < offsetof(dm_mod_host_t, main_build) + sizeof host->main_build) return -1;   // (main_build: the last field it uses)
    plza_host = host;
    if (plza_msgbox_attach() != 0) return -1;   // the gate refused: the init fails, so the host says the mod did not load
    return 0;
}
