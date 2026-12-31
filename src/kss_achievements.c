/* Recomp Achievements: lets RecompLauncher see the console's memory, so the rules of the
 * achievement list it keeps for this game can be checked every frame. The list lives on
 * recomplauncher.com: a new or corrected achievement needs no release of the game.
 * Started any other way than from RecompLauncher (no RL_SESSION), all of this does nothing.
 *
 * Addresses in the list are offsets in the 128 KB of work RAM (0x0059F2 = $7E:59F2);
 * the cartridge's own RAM, when it has any, follows from 0x020000.
 * The SA-1's own 2 KB (it says which sub-game is on) are at 0x0A0000.
 * Events: "game_started", once the game runs. */
#include "kss_achievements.h"
#include "common_rtl.h"
#include "common_cpu_infra.h"
#include "rl_achievements.h"
#include "snes/snes.h"
#include "snes/cart.h"
#include "snes/sa1.h"

#include <stdio.h>
#include <string.h>
enum { IRAM_AT = 0x0A0000, IRAM_SIZE = 0x800 };

static const uint8_t *Iram(void)
{
    if (!g_snes || !cart_has_sa1(g_snes->cart)) return NULL;
    return sa1_cpu_memory_ptr(g_snes->cart->sa1, 0, 0x3000);
}


#ifndef SNES_GAME_VERSION
#define SNES_GAME_VERSION "dev"
#endif

enum { STARTED_AFTER = 60 };   /* frames */
static int s_frames;

/* One byte the lists can read: 1 on the first frame after a save state is loaded, else 0.
 * A rule that also asks for 0 here ignores the jump in memory a loaded state makes. */
enum { JUST_LOADED_AT = 0x09FFFF };
static uint8_t s_just_loaded;

static uint32_t ReadRam(uint32_t address, uint8_t *buffer, uint32_t n, void *ud)
{
    (void)ud;
    if (address == JUST_LOADED_AT && n == 1) {
        *buffer = s_just_loaded;
        return n;
    }
    if (address < sizeof g_ram) {
        if (n > sizeof g_ram - address) return 0;
        memcpy(buffer, g_ram + address, n);
        return n;
    }
    if (address >= IRAM_AT && address < IRAM_AT + IRAM_SIZE) {
        const uint8_t *iram = Iram();
        if (!iram || n > IRAM_AT + IRAM_SIZE - address) return 0;
        memcpy(buffer, iram + (address - IRAM_AT), n);
        return n;
    }
    address -= (uint32_t)sizeof g_ram;
    if (!g_sram || g_sram_size <= 0 || address >= (uint32_t)g_sram_size || n > (uint32_t)g_sram_size - address) return 0;
    memcpy(buffer, g_sram + address, n);
    return n;
}

void KssAchStart(void)
{
    s_frames = 0;
    rl_ach_set_info("ksssnesrecomp", SNES_GAME_VERSION);
    if (rl_ach_init("snes", ReadRam, NULL)) fprintf(stderr, "[achievements] connected to RecompLauncher\n");
}

void KssAchFrame(void)
{
    if (++s_frames == STARTED_AFTER) rl_ach_event("game_started");
    rl_ach_frame();
    s_just_loaded = 0;
}

void KssAchStateLoaded(void)
{
    s_just_loaded = 1;
    rl_ach_save_loaded();
    rl_ach_casual("save_state");
}

void KssAchStop(void) { rl_ach_shutdown(); }
