//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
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
//	WAD I/O functions.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m_misc.h"
#include "w_file.h"
#include "z_zone.h"
#include "i_system.h"
#include "engine/file.h"

#define WAD_FLASH_OFFSET 0x800000 // 8 MB Offset
#define QSPI_FLASH_ADDRESS 0x90000000

typedef struct
{
    wad_file_t wad;
    blit_file_t fstream;
} stdc_wad_file_t;

extern wad_file_class_t stdc_wad_file;

static wad_file_t *W_StdC_OpenFile(char *path)
{
    stdc_wad_file_t *result;
    blit_file_t file = blit_file_open(path, BLIT_FILE_READ);

    if (file.fh == NULL)
    {
        return NULL;
    }

    // Create a new stdc_wad_file_t to hold the file handle.
    result = Z_Malloc(sizeof(stdc_wad_file_t), PU_STATIC, 0);
    result->wad.file_class = &stdc_wad_file;
    // Map directly to QSPI flash address (pre-cached by launcher firmware)
    result->wad.mapped = (byte *)(QSPI_FLASH_ADDRESS + WAD_FLASH_OFFSET);
    result->wad.length = file.size;
    result->fstream = file;

    return &result->wad;
}

static void W_StdC_CloseFile(wad_file_t *wad)
{
    stdc_wad_file_t *stdc_wad;

    stdc_wad = (stdc_wad_file_t *) wad;

    blit_file_close(&stdc_wad->fstream);
    Z_Free(stdc_wad);
}

// Read data from the specified position in the file into the 
// provided buffer.  Returns the number of bytes read.
size_t W_StdC_Read(wad_file_t *wad, unsigned int offset,
                   void *buffer, size_t buffer_len)
{
    stdc_wad_file_t *stdc_wad;

    stdc_wad = (stdc_wad_file_t *) wad;

    return blit_file_read(&stdc_wad->fstream, offset, buffer_len, buffer);
}

wad_file_class_t stdc_wad_file = 
{
    W_StdC_OpenFile,
    W_StdC_CloseFile,
    W_StdC_Read,
};
