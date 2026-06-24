// Emacs style mode select   -*- C++ -*- 
//-----------------------------------------------------------------------------
//
// $Id:$
//
// Copyright (C) 1993-1996 by id Software, Inc.
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//	DOOM graphics stuff for My32Blit_C.
//
//-----------------------------------------------------------------------------

#include "config.h"
#include "v_video.h"
#include "m_argv.h"
#include "d_event.h"
#include "d_main.h"
#include "i_video.h"
#include "i_scale.h"
#include "w_wad.h"
#include "z_zone.h"
#include "tables.h"
#include "deh_str.h"
#include "doomkeys.h"

#include <stdint.h>
#include <stdbool.h>
#include <limits.h>
#include <string.h>

#include "engine/engine.h"

#define GFX_RGB565(r, g, b) ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
#define GFX_RGB565_R(rgb) ((rgb >> 11) << 3)
#define GFX_RGB565_G(rgb) (((rgb >> 5) & 0x3F) << 2)
#define GFX_RGB565_B(rgb) ((rgb & 0x1F) << 3)

// The screen buffer; this is modified to draw things to the screen
byte *I_VideoBuffer = NULL;
screen_mode_t *screen_mode = &mode_stretch_1x;

// If true, game is running as a screensaver
boolean screensaver_mode = false;

// Flag indicating whether the screen is currently visible:
boolean screenvisible;

// Mouse acceleration
float mouse_acceleration = 2.0f;
int mouse_threshold = 10;

// Gamma correction level to use
int usegamma = 0;
int usemouse = 0;

// If true, keyboard mapping is ignored, like in Vanilla Doom.
int vanilla_keyboard_mapping = true;

typedef struct
{
	byte r;
	byte g;
	byte b;
} col_t;

col_t *palette;

// Last button state
static uint32_t last_button_state = 0;

void I_InitGraphics (void)
{
	I_VideoBuffer = (byte*)Z_Malloc (SCREENWIDTH * SCREENHEIGHT, PU_STATIC, NULL);
	screenvisible = true;

	if(screen_mode->InitMode)
		screen_mode->InitMode((byte *)W_CacheLumpName(DEH_String("PLAYPAL"), PU_CACHE));
}

void I_ShutdownGraphics (void)
{
	Z_Free (I_VideoBuffer);
}

void I_StartFrame (void)
{
}

static void CheckButton(uint32_t changed_buttons, uint32_t button, int key)
{
	event_t event;
	if(changed_buttons & button)
	{
		event.type = (blit_buttons.state & button) ? ev_keydown : ev_keyup;
		event.data1 = key;
		D_PostEvent(&event);
	}
}

void I_GetEvent (void)
{
	event_t event;

	uint32_t changed_buttons = blit_buttons.state ^ last_button_state;

	CheckButton(changed_buttons, BLIT_BUTTON_DPAD_LEFT, KEY_LEFTARROW);
	CheckButton(changed_buttons, BLIT_BUTTON_DPAD_RIGHT, KEY_RIGHTARROW);
	CheckButton(changed_buttons, BLIT_BUTTON_DPAD_UP, KEY_UPARROW);
	CheckButton(changed_buttons, BLIT_BUTTON_DPAD_DOWN, KEY_DOWNARROW);

	CheckButton(changed_buttons, BLIT_BUTTON_A, KEY_ENTER);
	CheckButton(changed_buttons, BLIT_BUTTON_A, KEY_FIRE);
	CheckButton(changed_buttons, BLIT_BUTTON_B, KEY_USE);
	CheckButton(changed_buttons, BLIT_BUTTON_X, KEY_RSHIFT);
	CheckButton(changed_buttons, BLIT_BUTTON_Y, KEY_TAB);

	CheckButton(changed_buttons, BLIT_BUTTON_MENU, KEY_ESCAPE);

	last_button_state = blit_buttons.state;

	event.type = ev_joystick;
	event.data1 = 0;
	event.data2 = (int)(blit_joystick.x * (float)(SHRT_MAX - 1));
	event.data3 = (int)(blit_joystick.y * (float)(SHRT_MAX - 1));
	D_PostEvent(&event);
}

void I_StartTic (void)
{
	I_GetEvent();
}

void I_UpdateNoBlit (void)
{
}

void I_FinishUpdate (void)
{
	if(!palette)
		return;

	I_InitScale(I_VideoBuffer, blit_surface_ptr(&blit_fb, 0, 0), SCREENWIDTH);
	screen_mode->DrawScreen(0, 0, SCREENWIDTH, SCREENHEIGHT);
}

//
// I_ReadScreen
//
void I_ReadScreen (byte* scr)
{
    memcpy (scr, I_VideoBuffer, SCREENWIDTH * SCREENHEIGHT);
}

//
// I_SetPalette
//
void I_SetPalette (byte* pal)
{
	int i;
	palette = (col_t*)pal; 

	blit_pen_t cols[256];

	for (i = 0; i < 256; ++i)
	{
		cols[i].r = palette[i].r;
		cols[i].g = palette[i].g;
		cols[i].b = palette[i].b;
		cols[i].a = 0xFF;
	}

	blit_set_screen_palette((const uint8_t *)cols, 256);
}

// Given an RGB value, find the closest matching palette index.
int I_GetPaletteIndex (int r, int g, int b)
{
    int best, best_diff, diff;
    int i;
    col_t color;

    best = 0;
    best_diff = INT_MAX;

    for (i = 0; i < 256; ++i)
    {
    	color.r = palette[i].r;
    	color.g = palette[i].g;
    	color.b = palette[i].b;

        diff = (r - color.r) * (r - color.r)
             + (g - color.g) * (g - color.g)
             + (b - color.b) * (b - color.b);

        if (diff < best_diff)
        {
            best = i;
            best_diff = diff;
        }

        if (diff == 0)
        {
            break;
        }
    }

    return best;
}

void I_BeginRead (void)
{
}

void I_EndRead (void)
{
}

void I_SetWindowTitle (char *title)
{
    (void)title;
}

void I_GraphicsCheckCommandLine (void)
{
}

void I_SetGrabMouseCallback (grabmouse_callback_t func)
{
    (void)func;
}

void I_EnableLoadingDisk (void)
{
}

void I_BindVideoVariables (void)
{
}

void I_DisplayFPSDots (boolean dots_on)
{
    (void)dots_on;
}

void I_CheckIsScreensaver (void)
{
}
