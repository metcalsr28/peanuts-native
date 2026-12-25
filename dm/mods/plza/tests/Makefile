# The Pokémon Legends: Z-A mod library's unit tests (dm/mods/plza): make -C dm/mods/plza/tests run. They need no game profile and no host: the library sees the
# host only through dm/host/dm_mod.h's table, which t_plza.c fills (Linux and macOS). Build output goes to build/ (not committed)
B = build
SAN ?=
CLANG = clang $(SAN)
CFLAGS = -O1 -g -Wall -Wextra -D_GNU_SOURCE -I../../../host
.DEFAULT_GOAL := run
HDR = ../plza.h ../../../host/dm_mod.h
$(B):
	mkdir -p $(B)
$(B)/t_plza: t_plza.c ../plza_msgbox.c ../mod_plza.c $(HDR) | $(B)
	$(CLANG) $(CFLAGS) -o $@ t_plza.c -lm -lpthread
# The shape is read once per run (as on a phone): one run per shape, and one for main's other builds
run: $(B)/t_plza
	@for a in 4:3 1.3333 21:9 1:1 16:9 none other-build; do $(B)/t_plza $$a >/dev/null || exit 1; done; echo "t_plza: ok"
clean:
	rm -rf $(B)
.PHONY: run clean
