# psx-pc sound: the plan (stage 5)

Stage 5 of [psx_platform_update.md](psx_platform_update.md). The plan agreed on 2026-12-04; steps 1 - 6
are done, XA (step 7) is not.

Rule: the PC sound engine is taken whole (game6.4g `sound.c`, `eax/alsound.c`, `eax/alstream.cpp`,
`eax/psxmusic.c`, `eax/xmplay.c`) and the PSX sound content is adapted to it. The sound calls of
the PSX game code stay as they are. No SPU emulation.

## State now

- `psx-pc/eax/`: `pcsound.c` (game6.4g `sound.c`; `PcStartSound`, `PcSetListenerPosition`,
  `gEffectsVolume` for the PSX-clashing names), `alsound.c`, `alstream.cpp`, `xmplay.c` (untouched),
  `psxmusic.c` (only the SPU voices, the reverb and the ticker; the song table is gone), and
  `dr_types.h`, which the `#include "dr_types.h"` of these files finds before the PSX one.
- `sound/sound.c`: the PSX functions, the `Spu*` calls replaced as in the table of step 3. The
  first `InitSound` starts the PC sound (`InitHostSound`). The banks get fixed SPU addresses from
  0x1010 (a guess; they only name the samples).
- Positioned channels follow `srcposition` (`SetTrackingSound`). The volume sent is `srcvolume`,
  and the pitch is sent without `dopplerScale`: distance and Doppler are OpenAL's.
  `ComputeDoppler` still runs; `CalculateVolume` is kept but not called.
- The sound world is the one the drawing uses: (x, -location.vy, z) with the PSX camera. The PSX
  camera turns it into the view with no mirror, so it is right-handed like OpenAL. `alsound.c`
  passes z as it is (`AL_Z`); the PC negates z for the left-handed DirectSound world, which here
  swapped left and right. The listener is oriented by the drawing's `inv_camera_matrix_f`:
  front = its z column, top = minus its y column (the view y points down).
- The listener velocity is the move of car 0 in the follow and in-car cameras (the cars of the PSX
  `lis_vel`), as the game-fixes fix b3c5f7e. Without it, a camera change made the pitch jump.
- `InitMusic`: the XM header and song are buffers of their own (`xm_header`, `xm_song`). The heap
  keeps their room. The XM calls take `PSXMusic_Lock`; with `Song_ID == -1` they are left out.
- `GameLoop` calls `VsyncProc` twice after the frame wait. `SwapDrawBuffers` calls `UpdateSound`.
- Check done: `-replay 1 -stepdump` (900 steps), two runs the same.
- The reverb of the effects (`SetReverbEnvironment`): `SoundTasks` turns it on under a roof as the PC
  does (`GetCameraEnvironment`: a model above the camera or the road has `MODEL_FLAG_INDOORS`; the PSX
  models do not have the cover boxes the PC looks for). A tunnel (sections longer than wide) has the
  PC's environment 6 (sewer pipe), a garage 3 (parking lot); the PC has 6 in both, the PSX a
  reverb in `GameLevel` 2 only. Both are louder than the PC's volumes make them (`garage_params`,
  `tunnel_params` in `eax/alsound.c`, our own values), and
  the reverb carries 2.5 times further than the sound (`REVERB_REACH`; the send of each source follows
  its distance). `AL_METERS_PER_UNIT` has to be set, or OpenAL fades the reverb far too soon. At
  the exit only the sends stop and the reverb rings out (`SOUND_ENVIRONMENT_OUTSIDE`); another
  environment goes into a second effect slot, so the first one rings out too. Elsewhere the effects
  are dry, as on the PSX (the PC has environment 1). The music keeps the EFX reverb of psxmusic.c.
- Not done: XA, the SPU reverb modes (`AllocateReverb`), the frontend frames (no `UpdateSound` there yet).

## The step reads the sound state

`felony.c` reads `TimeSinceLastSpeech`. `SoundTasks` sets it from `gSpeechQueue` and
`channels[9].time`; `time` is set by `CompleteSoundSetup` from the sample length and rate of the
bank header (`samples[bank][sample]`) and counted down by `VsyncProc`. `IsSpeechQueueEmpty`
(iview) and `GetFreeChannel` read `time`/`loop`/`locked` too.

So the PSX bookkeeping stays 1:1: `channels[]` (`time`, `loop`, `locked`, `samplerate`,
`srcvolume`, `srcpitch`, `dopplerScale`, `cameradist`), `samples[][]`, `bankaddr[]`,
`GetFreeChannel`, `CalculateVolume`, `ComputeDoppler`, `master_volume`. Only the `Spu*` calls are
replaced.

## Steps

1. **Build.** Copy game6.4g `sound.c/.h` and `eax/alsound.*`, `alstream.*`, `psxmusic.*`,
   `xmplay.*` (xmplay untouched) into psx-pc. `premake5_psxpc.lua`: link `OpenAL32` (libdir
   `dependency/openal-soft/lib/x86`), copy `OpenAL32.dll`, compile `.cpp` as C++. Names that
   clash with the PSX API in the PC copy (`StartSound`, `SetListenerPosition`, `gMasterVolume`)
   get other names, `[A]` with a NOTE. `host_main.c` calls `InitSoundDevices` and
   `InitSoundSystem`.
2. **Banks (`LoadSoundBank`).** The PSX code stays: the header to `samples[bank][]`, the addresses
   plus `bankaddr[bank]`. In place of `SpuWrite` each sample's ADPCM is decoded to PCM16 (as
   `DecodeSample` of `psxmusic.c`, with the loop points of the ADPCM flags) and loaded by a new
   `[A]` function of `alsound.c` (a sound buffer from memory, not a `.wav`). The PC sample number
   is `bank * 32 + sample`; the PC `MAX_SAMPLES` goes from 80 to 160 (`[A]`).
3. **Channels.** PSX channel n is PC channel n (0 - 15 of 20). The PSX functions keep their logic;
   the SPU calls become PC `sound.c` calls:

   | PSX | PC |
   |---|---|
   | `CompleteSoundSetup` | PC `StartSound` + `SetSoundFreq` (`samplerate * pitch / 4096`, with `dopplerScale`) + `SetSoundVol` |
   | `SetChannelPitch`, `SetChannelVolume` | `SetSoundFreq`, `SetSoundVol` |
   | `SetChannelPosition3`, `Start3D*` | `SetSoundPos` / `SetTrackingSound` (world position, y flipped) |
   | `StopChannel`, `StopAllChannels`, `GetFreeChannel` (taking a channel) | `StopSound` |
   | `PauseSFX`/`PauseSound`, `UnPause*` | `PauseSounds`/`UnPauseSounds` |
   | `SetMasterVolume` | `SetEffectsVolume` |

   The 3D is the PC one: OpenAL positions, the listener at the camera, OpenAL Doppler (stereo, as
   the PC). The PSX `CalculateVolume`/`ComputeDoppler` still run (they write `cameradist`,
   `dopplerScale`). The PC `UpdateSound` runs once a frame in `SwapDrawBuffers`, the camera from
   the float camera of the renderer.
4. **XM music.** `InitMusic` opens as it is (`XM_*`, `LoadSoundBank(..., 2)`); bank 2 goes to the
   SPU voices of `psxmusic.c` (not its `LoadBank`, which reads `MUSIC.BIN` itself). `XM_Update`
   ticks on the `alstream` thread 60 times a second as on the PC; the game's `XM_*` calls take a
   mutex. The music keeps playing while loading, as on the PSX. `StartXM`, `StopXM`, `PauseXM`,
   `SetXMVolume`, `FreeXM` and the music pause of `PauseSound` go to that player.
5. **Open as they are:** `SoundTasks`, the frontend sounds (`femain` loads its bank 0 the same
   way), `soundoptions`.
6. **`VsyncProc`: 2 ticks per game frame** (user decision), not the real vertical blanks: the
   `time` counters and the speech are then the same in every run, and `-stepdump` repeats (as the
   PSX at 30 fps). The XM part of `VsyncProc` is the stream thread's.
7. **XA** (`MV*.XA`, `NMAJ.XA`, `CUTS.XA`: mission speech and cutscenes): a later step of its own,
   it needs an XA ADPCM decoder of the CD files. Stubs until then.

Check: build; `Driver.exe -replay 1 -stepdump <file>` against the dump from before.
