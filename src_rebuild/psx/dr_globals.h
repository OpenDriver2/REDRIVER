/* Driver 1 PSX - cross-file data globals.
   Data declarations only (no functions). Every symbol below is defined in one
   translated .c file and read from another, or is still extern with no owner.

   Addresses come from a READ-ONLY query of the open IDB
   (Driver/SLUS_00842.i64) via psx/tools/idacall.py; a few names that the
   agents invented were resolved from the adjacent IDA item/source comment and
   are marked with NOTE. Ownership is from the definition in the translated
   sources; the PSX IDB has no source-file ownership marks.

   NOTE: the types below are duplicated as file-local typedefs in several .c
   files (shared headers could not be edited from this task). If this header
   is included in a translation unit, delete that file's local copy first.
   Complex game structs are declared opaque at their verified IDA size; full
   field layouts are in psx/types/game.h and the owning .c file. */
#ifndef DR_GLOBALS_H
#define DR_GLOBALS_H

#include "dr_types.h"             /* u_char, u_short, u_long, GAME_TYPE */
#include "frontend/frontend.h"    /* FE_TEXT, FE_POLY, FE_BUTTON, RGB, RGBA */

/* ---- shared type shims (sizes from the sources / read-only IDB) ---- */
/* NOTE: credits.c types OUT_FONTINFO as 20 bytes (5 ints); the IDB gives
   fontinfo[128] a total of 1024 bytes, i.e. an 8-byte stride. Use the source
   layout here until that disagreement is resolved. */
/* ---- owner: flat/answerphone.c ---- */
extern int answerphone_initialized;	/* 0x1CF098 */
extern int answerphone_message_count;	/* 0x1CF288 */

/* ---- owner: flat/flat.c ---- */
extern int motel_saved_music_volume;	/* 0x1CEF54 */
extern MLADDER_ROOM_PSX *motel_room;	/* 0x1CEF58 */
extern int motel_camera_option;	/* 0x1CEF84 */
extern int motel_camera_moving;	/* 0x1CEF88 */
extern int motel_result;	/* 0x1CF28C */
extern MATRIX motel_base_matrix;	/* 0x1CF2D8 */

/* ---- owner: flat/precam.c ---- */
extern MOTEL_CAM_PATH *motel_cam_paths[10];	/* 0x1D3160 */
extern MOTEL_CAM_FRAME *motel_cam_frames[10];	/* 0x1D3190 */
extern MOTEL_CAM_FRAME *motel_cam_frame;	/* 0x1D31B8 */
extern int motel_camera_index;	/* 0x1D3200 */
extern int motel_camera_destination;	/* 0x1D3204 */
extern int motel_camera_frame_index;	/* 0x1D3208 */
extern int motel_camera_direction;	/* 0x1D320C */
extern int motel_camera_saved_x;	/* 0x1D3210 */	// NOTE: read only by precam.c in the translated tree
extern int motel_camera_saved_y;	/* 0x1D3214 */	// NOTE: read only by precam.c in the translated tree
extern int motel_camera_saved_z;	/* 0x1D3218 */	// NOTE: read only by precam.c in the translated tree
extern int motel_camera_frame_count;	/* 0x1D321C */

/* ---- owner: frontend/drivinggames.c ---- */
extern int drivinggames_selection;	/* 0x1CE200 */	// NOTE: IDA name drivinggames.selection

/* ---- owner: frontend/femain.c ---- */
extern int gMenuSelectionMoved;	/* 0x1CDC80 */
extern int fe_offset_x;	/* 0x1CDE88 */
extern int fe_offset_y;	/* 0x1CDE8C */
extern int video_mode;	/* 0x1CDEC8 */
extern int on_slider;	/* 0x1CDECC */
extern int frontend_move_sound;	/* 0x1CDED0 */	// NOTE: IDA name frontend.move_sound
extern int gFESettingMenu;	/* 0x1CFDE8 */

/* ---- owner: frontend/highscores.c ---- */
extern int highscore_type;	/* 0x1CECB8 */

/* ---- owner: frontend/main.c ---- */
extern int gFrontendScreen;	/* 0x1CDE5C */
extern int main__selection;	/* 0x1CDE60 */	// NOTE: IDA name main._selection
extern int gCityMenuTitle;	/* 0x1CDE64 */
extern int demo_timer_count;	/* 0x1CDE68 */

/* ---- owner: frontend/name.c ---- */
extern int name_length;	/* 0x1CEE30 */
extern char name_invalid_chars[3];	/* 0x1CEE34 */
extern unsigned char name_cursor_blink;	/* 0x1CEE37 */
extern char name_keyboard_layout[31];	/* 0x1CEE38 */
extern unsigned char name_navigation_pairs[5][2];	/* 0x1CEE58 */
extern int name_entry_char;	/* 0x1D30D8 */
extern char name_entry_buffer[8];	/* 0x1D30E0 */
extern int name_repeat_timer;	/* 0x1D30E8 */

/* ---- owner: frontend/options.c ---- */
extern FE_TEXT options_textitems[6];	/* 0x1CDEE8 */	// NOTE: IDA name options.textitems

/* ---- owner: frontend/selrace.c ---- */
extern int timetrial_prev_selection;	/* 0x1CE3D4 */	// NOTE: IDA name timetrial.prev_selection
extern FE_TEXT timetrial_textitems[3];	/* 0x1CE3D8 */	// NOTE: IDA name timetrial.textitems
extern FE_BUTTON timetrial_menufunc[2];	/* 0x1CE408 */	// NOTE: IDA name timetrial.menufunc
extern int timetrial_selection;	/* 0x1D2DC8 */	// NOTE: IDA name timetrial.selection

/* ---- owner: frontend/takearide.c ---- */
extern FE_POLY cityselect_polyitems[2];	/* 0x1CDFC0 */	// NOTE: IDA name cityselect.polyitems
extern FE_TEXT cityselect_textitems[6];	/* 0x1CDFE8 */	// NOTE: IDA name cityselect.textitems
extern char *cityselect_citynames[4];	/* 0x1CE09C */	// NOTE: IDA name cityselect.citynames

/* ---- owner: game/main.c ---- */
extern int gHudEnabled;	/* 0x97074 */
extern char *mallocptr;	/* 0x97098 */
extern int game_over;	/* 0x9709C */
extern char gPlayerSteer;	/* 0x970A0 */
extern int CameraCnt;	/* 0x970D8 */	// NOTE: IDB type char[4]; all accesses are word-sized
extern unsigned int gPlayerPad;	/* 0x970F4 */
extern int FrameCnt;	/* 0x97534 */
extern int *ReplayParameterPtr;	/* 0x97668 */

/* ---- owner: overlay_mcard/card.c ---- */
extern char aBlock[6];	/* 0xE6608 */
extern char aBlocks[7];	/* 0xE6610 */
extern char aLoadGameFmt[8];	/* 0xE6618 */	// NOTE: IDA name aSGame at this address
extern char aLoadPrefix[6];	/* 0xE6620 */	// NOTE: IDA name aLoad at this address
extern char aLoadReplayFmt[10];	/* 0xE6628 */	// NOTE: IDA name aSReplay at this address
extern char aLoadScoresFmt[14];	/* 0xE6634 */	// NOTE: IDA name aSHighscores at this address
extern char aSaveTitleFmt[11];	/* 0xE6644 */
extern char aSaveConfig[20];	/* 0xE6650 */	// NOTE: IDA name aSaveConfigurat at this address
extern char aSaveGame[11];	/* 0xE6664 */
extern char aSaveReplay[13];	/* 0xE6670 */
extern char aSaveHiScores[16];	/* 0xE6680 */
extern char aInvalidCardMode[26];	/* 0xE6690 */	// NOTE: IDA name aErrorInvalidCa at this address
extern char aCheckingMemory[21];	/* 0xE66AC */
extern char aUnformatted[27];	/* 0xE66C4 */	// NOTE: IDA name aMemoryCardIsUn at this address
extern int CardFrameCount;	/* 0xED780 */
extern int gMemCardBootCheck;	/* 0xED7D0 */
extern unsigned int *CardDataPtr;	/* 0xED86C */
extern POLY_FT4 MemCardPolyA[2];	/* 0xEF8D0 */
extern POLY_FT4 MemCardPolyB[2];	/* 0xEF920 */
extern POLY_F4 MemCardBox1;	/* 0xEF970 */
extern POLY_F4 MemCardBox2;	/* 0xEF988 */

/* ---- owner: overlay_mcard/font.c ---- */
extern FE_TEXT_PARAMS feTextParams;	/* 0xED530 */
extern FE_FONTDEF feFonts[4];	/* 0xED8B0 */

/* ---- owner: overlay_mcard/mcard.c ---- */
extern char CardScreenTitle[64];	/* 0xED784 */
extern int CardIconFrame;	/* 0xED7C4 */
extern int CardIconTimer;	/* 0xED7C8 */
extern int CardIconPause;	/* 0xED7CC */
extern int CardBlocksNeeded;	/* 0xED870 */
extern int CardDataChecksum;	/* 0xEE900 */
extern MCARD_SLOT CardSlots[2];	/* 0xEE930 */
extern int CardPortChan;	/* 0xEF138 */
extern int CardSelected;	/* 0xEF13C */
extern int CardBlockSelected;	/* 0xEF140 */
extern int CardMode;	/* 0xEF144 */

/* ---- owner: STATIC:frontend/main.c ---- */
/* NOTE: still defined static in that .c - externalise before linking. */
extern char aUndercover[11];	/* 0x1C0000 */	// NOTE: static in frontend/main.c; game/main.c needs an extern - externalise the definition
extern FE_POLY polyitems[13];	/* 0x1CDCD8 */	// NOTE: static in frontend/main.c; femain.c needs an extern - externalise the definition
extern FE_BUTTON menufunc[8];	/* 0x1CDDDC */	// NOTE: static in frontend/main.c; femain.c needs an extern - externalise the definition

/* ---- owner: STATIC:frontend/soundoptions.c ---- */
/* NOTE: still defined static in that .c - externalise before linking. */
extern POLY_FT4 slider_bar[2];	/* 0x1D2C70 */
extern POLY_FT4 slider_knob[2];	/* 0x1D2CC0 */

/* ---- owner: STATIC:overlay_mcard/card.c ---- */
/* NOTE: still defined static in that .c - externalise before linking. */
extern char aBaslus[13];	/* 0xE6728 */	// NOTE: static in overlay_mcard/card.c; screen.c needs an extern
extern char aLoadFailed[34];	/* 0xE676C */	// NOTE: static in overlay_mcard/card.c; screen.c needs an extern

/* ---- TODO: no owner yet ---- */
/* Extern in at least one translated .c, but no definition exists in the
   PSX tree yet. Most belong to untranslated GAME\*.C modules. */
extern char scratch_buffer_4k[4096];	/* 0x114600 */
extern unsigned char *motel_subquad;	/* 0x1CF310 */
extern int main__frame_count;	/* 0x1CFDB0 */	// NOTE: IDA name main._frame_count
extern SCRATCHPAD scratchpad;	/* 0x1F800000 */
extern VECTOR StartPositions[5];	/* 0x8531C */
extern int CheatCodes[6][14];	/* 0x8671C */
extern SAVE_DATA gSaveData;	/* 0x868DC */
extern unsigned short texture_pages[128];	/* 0x86F30 */
extern unsigned short texture_cluts[128][32];	/* 0x87030 */
extern VECTOR dummy;	/* 0x8909C */
extern int PolySizes[56];	/* 0x89F1C */
extern VECTOR CameraPos;	/* 0x8A1DC */
extern VECTOR camera_position;	/* 0x8A8F0 */
extern MATRIX aspect;	/* 0x8AA38 */
extern DRAW_MODE draw_mode_pal;	/* 0x8AB8C */
extern DRAW_MODE draw_mode_ntsc;	/* 0x8AB9C */
extern short rcossin_tbl[8192];	/* 0x8EAA8 */	// NOTE: sources declare short[2048], IDB size is 8192 shorts
extern int gTrainingMode;	/* 0x96784 */
extern unsigned char NewLevel;	/* 0x967BC */	// NOTE: IDB size 1; some .c files declare int
extern unsigned char LoadedLevel;	/* 0x967BD */
extern int gFirstFrontendLoad;	/* 0x967C0 */
extern int gInFrontend;	/* 0x967C8 */
extern int demo;	/* 0x967D0 */
extern int gPracticeMode;	/* 0x967D4 */
extern int NumCheats;	/* 0x967D8 */
extern char gReplayEnded;	/* 0x967DD */
extern int gNumCitiesOpen;	/* 0x967E0 */
extern int gShowMap;	/* 0x967E8 */
extern int gVibration;	/* 0x967EC */
extern int gCardLoadOk;	/* 0x967F0 */	// NOTE: some .c files declare char; IDB type is int
extern int GameType;	/* 0x967F4 */	// NOTE: IDB type is enum GAME_TYPE; sources declare int
extern int gRenderToPlay;	/* 0x967F8 */
extern int gDoCredits;	/* 0x96800 */
extern int gInMotel;	/* 0x96804 */
extern int gCurrentMissionNumber;	/* 0x96808 */
extern int gTrainingLesson;	/* 0x96810 */
extern int gInvincibleCar;	/* 0x9681C */
extern int gPlayerImmune;	/* 0x96820 */
extern int GameLevel;	/* 0x96834 */
extern int gPlayerCopCar;	/* 0x96840 */
extern int AttractMode;	/* 0x96844 */
extern int gPlayerDrove;	/* 0x96848 */
extern int gNight;	/* 0x96850 */
extern int gDoInterview;	/* 0x96854 */
extern int gDoTraining;	/* 0x96858 */
extern int gDifficulty;	/* 0x96870 */
extern int gTrainingDemo;	/* 0x96874 */
extern int gStopPadReads;	/* 0x96878 */
extern int pauseflag;	/* 0x9687C */
extern int TheRecordingCar;	/* 0x96884 */
extern int PlayerCar;	/* 0x96888 */
extern int TargetCar;	/* 0x96890 */
extern char gKeepReplayCameras;	/* 0x96895 */
extern unsigned char cameraview;	/* 0x96897 */	// NOTE: IDB size 1; interview.c declares int
extern unsigned char ReplayMode;	/* 0x96898 */	// NOTE: IDB size 1; interview.c declares int
extern unsigned char NoPlayerControl;	/* 0x96899 */
extern int gPlayerUpsideDown;	/* 0x96920 */
extern int pad_connected;	/* 0x96A08 */	// NOTE: IDB has no type (4 bytes); flat/frontend.c declares unsigned char
extern int cameraAngle;	/* 0x96A58 */
extern int gCameraAngle;	/* 0x96A6C */	// NOTE: IDB has no type (4 bytes)
extern int shinyCarsOption;	/* 0x96A88 */
extern unsigned char gRainCount;	/* 0x96AA8 */
extern unsigned char gSnowCount;	/* 0x96AA9 */
extern int variable_weather;	/* 0x96AB0 */
extern int gSmokeDetail;	/* 0x96ABC */
extern int gDoLeaves;	/* 0x96AC0 */
extern SVECTOR camera_angle;	/* 0x96C48 */
extern int gMusicVolume;	/* 0x96C90 */
extern int gMasterVolume;	/* 0x96C94 */
extern int musicSliderActive;	/* 0x96C98 */
extern int effectsSliderActive;	/* 0x96C9C */
extern int FastForward;	/* 0x96DC4 */
extern int gFontOTIndex;	/* 0x96E34 */
extern unsigned short MaxPlayerDamage;	/* 0x96E7C */
extern int ActiveMenuItem;	/* 0x96F08 */
extern int VolumeSlider;	/* 0x96F14 */
extern char gNoReplaySaveAllowed;	/* 0x96F1C */	// NOTE: IDB type char; flat/flat.c declares int
extern int CurrentGameMode;	/* 0x96F80 */
extern int gMissionCompleted;	/* 0x970A8 */
extern int giSmashablesHit;	/* 0x9745C */
extern DB *last;	/* 0x97524 */
extern short padd;	/* 0x9752C */
extern DB *current;	/* 0x97530 */
extern short paddp;	/* 0x97538 */
extern int quick_replay;	/* 0x9763C */
extern unsigned int gReplaySettings;	/* 0x97640 */
extern unsigned int gReplayCheats;	/* 0x97644 */
extern unsigned char tracking_car;	/* 0x97658 */	// NOTE: IDB has no type (1 byte)
extern unsigned short fontclutid;	/* 0x97684 */
extern unsigned short fonttpage;	/* 0x97694 */
extern RECT16 fontclutpos;	/* 0x976A4 */
extern unsigned char gRaceIndex;	/* 0x977BC */
extern PAUSE_TEXT *ActiveMenuText;	/* 0x977C0 */
extern CIV_STATE civilian_ai_data[24];	/* 0x98950 */
extern CAR_DATA car_data[25];	/* 0x9B0A4 */
extern CHEATS gCheatFlags;	/* 0x9D8DC */
extern int RoadMapWidth;	/* 0x9E714 */
extern SAVE_DATA gCardBuffer;	/* 0xA083C */
extern MODEL *modelpointers[804];	/* 0xA0E20 */
extern VECTOR leadcar_pos;	/* 0xA1AF0 */
extern MATRIX2 CompoundMatrix[64];	/* 0xA5E3C */
extern PAD_PSX Pads[1];	/* 0xA8014 */
extern MATRIX drawCarMat[25];	/* 0xAF6A0 */
extern SVECTOR gTempCarVertDump[25][128];	/* 0xB09BC */
extern TEXTURE_DETAILS gLineTexture;	/* 0xB90E0 */
extern TEXTURE_DETAILS flare_texture;	/* 0xB9130 */
extern TEXTURE_DETAILS gStopwatchTexture;	/* 0xB9160 */
extern TEXTURE_DETAILS gGhostTexture;	/* 0xB9190 */
extern TEXTURE_DETAILS gCrossTexture;	/* 0xB91D0 */
extern TEXTURE_DETAILS gTasksTexture;	/* 0xB91F0 */
extern TEXTURE_DETAILS gJoypadTexture;	/* 0xB9270 */
extern MATRIX inv_camera_matrix;	/* 0xBBE84 */
extern SPEECH_QUEUE gSpeechQueue;	/* 0xBC9BC */
extern DB MPBuff[2];	/* 0xBDFA4 */
extern XYPAIR citylumps[8][4];	/* 0xBE0A4 */
extern PERCENTAGE_BAR DamageBar;	/* 0xBE9C4 */
extern PERCENTAGE_BAR PlayerDamageBar;	/* 0xBE9E0 */
extern PADRECORD *ReplayStreams[3];	/* 0xBEED4 */
extern OUT_FONTINFO fontinfo[128];	/* 0xBF2EC */
extern unsigned char AsciiTable[256];	/* 0xBF6EC */
extern char *gLangBuffer[164];	/* 0xBF7EC */
extern MISSION_PSX mission;	/* 0xC6F04 */
/* 0xD0200..: one shared load buffer. IDB's other_buffer_flyby_data/clut_data/
   image_data (+4/+0x14/+0x220) are interior offsets, written at call sites. */
extern u_long _other_buffer[];
extern u_long OT2[4224];	/* 0xD4400 */	// NOTE: alias of IDB __OT2
extern u_long _OT2[4224];	/* 0xD4400 */
extern char _primTab1[32768];	/* 0xD8600 */
extern char primTab1[32768];	/* 0xD8600 */	// NOTE: alias of IDB __primTab1
extern unsigned int mcard_overlay_load_addr;	/* 0xE6600 */
extern char _primTab2[8192];	/* 0xF6600 */
extern char primTab2[8192];	/* 0xF6600 */	// NOTE: alias of IDB __primTab2

#endif /* DR_GLOBALS_H */
