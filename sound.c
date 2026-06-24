/**
 * @file    sound.c
 * @brief   Pure-C 32blit SDK Chocolate Doom sound driver.
 * @details Binds the sound effects lumps parsed from Doom WAD files
 *          directly to the SDK's 8-channel synthesizer mixers using
 *          dynamic callback stream refills.
 */

#include "deh_str.h"
#include "i_sound.h"
#include "i_system.h"
#include "m_misc.h"
#include "w_wad.h"
#include "z_zone.h"
#include "engine/audio/audio.h"

struct active_sound
{
    short rate;
    byte *data;
    uint32_t length;
    uint32_t offset;
};

typedef struct active_sound active_sound_t;

static boolean use_sfx_prefix;

// Reserve Channel 7 for OPL MIDI synthesis, channels 0-6 for SFX
#define SOUND_CHANNELS (BLIT_CHANNEL_COUNT - 1)

static active_sound_t channel_sounds[SOUND_CHANNELS];

static boolean SetupSound(sfxinfo_t *sfxinfo, int channel)
{
    int lumpnum;
    unsigned int lumplen;
    int samplerate;
    unsigned int length;
    byte *data;

    // Need to load the sound
    lumpnum = sfxinfo->lumpnum;
    data = (byte *)W_CacheLumpNum(lumpnum, PU_STATIC);
    lumplen = W_LumpLength(lumpnum);

    // Check the header, and ensure this is a valid sound
    if (lumplen < 8 || data[0] != 0x03 || data[1] != 0x00)
    {
        // Invalid sound
        return false;
    }

    // 16 bit sample rate field, 32 bit length field
    samplerate = (data[3] << 8) | data[2];
    length = (data[7] << 24) | (data[6] << 16) | (data[5] << 8) | data[4];

    if (length > lumplen - 8 || length <= 48)
    {
        return false;
    }

    // The DMX sound library seems to skip the first 16 and last 16 bytes of the lump
    data += 16;
    length -= 32;

    if (samplerate != 11025 && samplerate != 22050)
    {
        printf("unhandled rate %i\n", samplerate);
        return false;
    }

    channel_sounds[channel].rate = samplerate;
    channel_sounds[channel].data = data;
    channel_sounds[channel].length = length;
    channel_sounds[channel].offset = 0;

    // Don't need the original lump anymore
    W_ReleaseLumpNum(lumpnum);

    return true;
}

static void GetSfxLumpName(sfxinfo_t *sfx, char *buf, size_t buf_len)
{
    if (sfx->link != NULL)
    {
        sfx = sfx->link;
    }

    if (use_sfx_prefix)
    {
        M_snprintf(buf, buf_len, "ds%s", DEH_String(sfx->name));
    }
    else
    {
        M_StringCopy(buf, DEH_String(sfx->name), buf_len);
    }
}

static void RefillBuffer(blit_audio_channel_t *channel)
{
    active_sound_t *sound = (active_sound_t *)(channel->user_data);

    if (sound->offset == sound->length)
    {
        blit_audio_channel_off(channel);
        return;
    }

    int i = 0;

    if (sound->rate == 11025)
    {
        for (i = 0; i < 64 && sound->offset < sound->length; i += 2, sound->offset++)
        {
            channel->wave_buffer[i] = (sound->data[sound->offset] - 127) * 256;
            channel->wave_buffer[i + 1] = (sound->data[sound->offset] - 127) * 256;
        }
    }
    else
    {
        for (i = 0; i < 64 && sound->offset < sound->length; i++, sound->offset++)
        {
            channel->wave_buffer[i] = (sound->data[sound->offset] - 127) * 256;
        }
    }

    // Pad end
    for (; i < 64; i++)
    {
        channel->wave_buffer[i] = 0;
    }
}

static boolean I_Blit_InitSound(boolean _use_sfx_prefix)
{
    use_sfx_prefix = _use_sfx_prefix;

    for (int i = 0; i < SOUND_CHANNELS; i++)
    {
        blit_channels[i].waveforms = BLIT_WAVEFORM_WAVE;
        blit_channels[i].user_data = (void *)(&channel_sounds[i]);
        blit_channels[i].wave_buffer_callback = &RefillBuffer;
    }
    return true;
}

static void I_Blit_ShutdownSound(void)
{
}

static int I_Blit_GetSfxLumpNum(sfxinfo_t *sfx)
{
    char namebuf[9];
    GetSfxLumpName(sfx, namebuf, sizeof(namebuf));
    return W_GetNumForName(namebuf);
}

static void I_Blit_UpdateSound(void)
{
}

static void I_Blit_UpdateSoundParams(int handle, int vol, int sep)
{
    if (handle >= SOUND_CHANNELS)
        return;

    blit_channels[handle].volume = vol * 4369;
}

static int I_Blit_StartSound(sfxinfo_t *sfxinfo, int channel, int vol, int sep)
{
    if (channel >= SOUND_CHANNELS)
        return -1;

    blit_audio_channel_off(&blit_channels[channel]);

    if (!SetupSound(sfxinfo, channel))
        return -1;

    blit_channels[channel].sustain = 0xFFFF;
    blit_channels[channel].adsr = 0xFFFF00;
    blit_audio_channel_trigger_sustain(&blit_channels[channel]);

    I_Blit_UpdateSoundParams(channel, vol, sep);

    return channel;
}

static void I_Blit_StopSound(int handle)
{
    if (handle >= SOUND_CHANNELS)
        return;

    blit_audio_channel_off(&blit_channels[handle]);
}

static boolean I_Blit_SoundIsPlaying(int handle)
{
    if (handle >= SOUND_CHANNELS)
        return false;

    return blit_channels[handle].adsr_phase != BLIT_ADSR_OFF;
}

static snddevice_t sound_blit_devices[] =
{
    SNDDEVICE_SB
};

sound_module_t sound_blit_module =
{
    sound_blit_devices,
    1,
    I_Blit_InitSound,
    I_Blit_ShutdownSound,
    I_Blit_GetSfxLumpNum,
    I_Blit_UpdateSound,
    I_Blit_UpdateSoundParams,
    I_Blit_StartSound,
    I_Blit_StopSound,
    I_Blit_SoundIsPlaying
};