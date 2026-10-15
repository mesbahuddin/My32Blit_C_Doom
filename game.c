/**
 * @file    game.c
 * @brief   Pure-C 32blit SDK Doom main entry point.
 * @details Implements the SDK game lifecycle functions init, update, and render
 *          to boot and run the Chocolate Doom engine.
 *
 *  Initialization is split across multiple update() frames so the firmware
 *  scheduler stays alive (home button, display flipping) during the heavy
 *  R_Init / P_Init lookup-table construction which can take several seconds
 *  on the STM32H750.
 *
 *  Stage machine:
 *    init_wait = true   – wait for the first render() call so the display
 *                         controller is fully synced in palette mode.
 *    done_init = false  – call D_DoomMain() once (WAD load, system init).
 *    done_init = true   – call TryRunTics() + S_UpdateSounds() every frame.
 *    fatal_error != ""  – fatal error; render() shows crash screen.
 *
 * @author  Antigravity
 * @date    2026-06-20
 */

#include <setjmp.h>
#include <string.h>
#include <stdio.h>

#include "engine/engine.h"
#include "logger/logger.h"

// Doom core headers
#include "doomstat.h"
#include "s_sound.h"
#include "d_main.h"

// External Chocolate Doom functions
extern void D_Display(void);
extern void TryRunTics(void);
extern void D_DoomMain(void);

// ---------------------------------------------------------------------------
// Fatal error recovery
// ---------------------------------------------------------------------------

jmp_buf jump_buffer;
char fatal_error[512] = "";

/**
 * @brief  Halts the game and displays a fatal crash screen with the message.
 * @param  msg Fatal error message.
 */
void blit_die(const char *msg) {
    strncpy(fatal_error, msg, sizeof(fatal_error) - 1);
    fatal_error[sizeof(fatal_error) - 1] = '\0';

    // Wrap text to fit screen width
    blit_wrap_text(fatal_error, 300, &blit_minimal_font, true);

    // Stop all audio channels
    for (int i = 0; i < BLIT_CHANNEL_COUNT; i++) {
        blit_audio_channel_off(&blit_channels[i]);
    }

    longjmp(jump_buffer, 1);
}

boolean init_wait = true;
boolean done_init = false;

void init(uint32_t time) {
    (void)time;
    // Set screen mode to Hires Palette (320x240, 256 colors)
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES_PALETTE);
}

int update(uint32_t time) {
    (void)time;

    // Halt logic if we encountered a fatal error or are waiting for the first render
    if (fatal_error[0] != '\0' || init_wait) {
        return 0;
    }

    if (setjmp(jump_buffer)) {
        return 0;
    }

    if (!done_init) {
        D_DoomMain();
        done_init = true;
        return 0;
    }

    TryRunTics();
    
    // Update active sound effects/music offsets
    if (players[consoleplayer].mo) {
        S_UpdateSounds(players[consoleplayer].mo);
    }
    return 0;
}

void render(uint32_t time) {
    (void)time;

    if (fatal_error[0] != '\0') {
        // Red screen backdrop for fatal error
        blit_fb.pen = blit_pen_init(128, 0, 0, 255);
        blit_surface_clear(&blit_fb);

        blit_fb.pen = blit_pen_init(255, 255, 255, 255);
        blit_rect_t text_rect = blit_rect_init(10, 10, blit_fb.bounds.w - 20, blit_fb.bounds.h - 20);
        blit_surface_text_rect(&blit_fb, fatal_error, &blit_minimal_font, text_rect, true, BLIT_ALIGN_CENTER_CENTER);
        return;
    }

    // Wait for the first render call before starting D_DoomMain to ensure the screen is set up
    if (init_wait) {
        init_wait = false;
        blit_fb.pen = blit_pen_init(0, 0, 0, 255);
        blit_surface_clear(&blit_fb);
        return;
    }

    if (!done_init) {
        // Draw loading text
        blit_fb.pen = blit_pen_init(0, 0, 0, 255);
        blit_surface_clear(&blit_fb);
        
        blit_fb.pen = blit_pen_init(255, 255, 255, 255);
        blit_point_t text_pos = blit_point_init(blit_fb.bounds.w / 2, blit_fb.bounds.h / 2);
        blit_surface_text(&blit_fb, "Loading DOOM...", &blit_minimal_font, text_pos, true, BLIT_ALIGN_CENTER_CENTER);
        return;
    }

    if (setjmp(jump_buffer)) {
        return;
    }

    // Render Doom frame
    D_Display();
}
