/* Driver 1 PSX - data the sources use but do not define yet. [A]
   GENERATED from the IDB by psx/tools/gen_data.py: the IDB types and initial values.
   Move an item into its owner source file when that file is reviewed. */
#include "driver.h"

int ActiveMenuItem = 1;	/* 0x96F08 TEXT */
int AttractMode;                                             /* 0x96844 TEXT */
int AutoDirect;                                              /* 0x97648 DATA */
int CameraCar;                                               /* 0x9688C TEXT */
char CameraChanged;                                          /* 0x97660 DATA */
VECTOR CameraPos = { -45, -380, -125 };	/* 0x8A1DC TEXT */
int CheatCodes[6][14] = { { 0, 1, 2, 3, 0, 2, 3, 1, 2, 3, 0, 1, 2, -1 }, { 1, 1, 3, 3, 1, 3, 1, 0, 3, 2, 1, 0, 0, -1 }, { 0, 1, 2, 2, 2, 2, 1, 1, 2, 2, 0, 0, 3, -1 }, { 2, 2, 2, 3, 1, 2, 3, 1, 0, 3, 2, 1, 0, -1 }, { 2, 3, 2, 3, 0, 1, 2, 3, 0, 2, 1, 1, 1, -1 }, { 3, 1, 2, 3, 1, 0, 3, 3, 1, 1, 0, 3, 2, -1 } };	/* 0x8671C TEXT */
int CopsCanSeePlayer;                                        /* 0x97704 DATA */
int CurrentGameMode = 5;	/* 0x96F80 TEXT */
int CursorX;                                                 /* 0x97624 DATA */
int CursorY;                                                 /* 0x97628 DATA */
PERCENTAGE_BAR DamageBar;                                    /* 0xBE9C4 DATA */
char *DataFiles[4] = { "SOUND\\MUSIC.BIN", "DATA\\SKY.BIN", 0, "MISSIONS\\MISSION.BLK" };	/* 0x8AAFC TEXT */
char *DentingFiles[8] = { "DTM.BIN", "DTF.BIN", "DTI.BIN", "DTL.BIN", "DTM.BIN", "DTN.BIN", "DTM.BIN", "DTC.BIN" };	/* 0x86F00 TEXT */
int DoNotSwap;                                               /* 0x96CB0 TEXT */
VECTOR Drift;                                                /* 0x8BC70 TEXT */
int EditMode;                                                /* 0x96DA8 TEXT */
int EventAtSpeed;                                            /* 0x971D8 DATA */
unsigned char EventBobTable[32] = { 0, 2, 4, 5, 6, 5, 4, 2, 0, 2, 6, 8, 12, 7, 5, 4, 2, 1, 4, 0, 3, 6, 9, 12, 17, 20, 15, 10, 8, 6, 4, 2 };	/* 0x89EA4 TEXT */
int EventFinished;                                           /* 0x971D4 DATA */
int EventStarted;                                            /* 0x971CC DATA */
VECTOR EventTargetPosition;                                  /* 0xA7AAC DATA */
int EventTrigger;                                            /* 0x971DC DATA */
PATH_EVENT *EventsLevel0[15];                                /* 0x89E08 TEXT */
PATH_EVENT *EventsLevel1[8];                                 /* 0x89E44 TEXT */
PATH_EVENT *EventsLevel2[1];                                 /* 0x89E64 TEXT */
PATH_EVENT *EventsLevel3[3];                                 /* 0x89E68 TEXT */
PATH_EVENT *EventsLevel4[1];                                 /* 0x89E74 TEXT */
PATH_EVENT *EventsLevel5[1];                                 /* 0x89E78 TEXT */
PATH_EVENT *EventsLevel6[1];                                 /* 0x89E7C TEXT */
PATH_EVENT *EventsLevel7[1];                                 /* 0x89E80 TEXT */
int FBsegmentFrames = 20;	/* 0x96F74 TEXT */
int FastForward;                                             /* 0x96DC4 TEXT */
int FelonyDecreaseTime;                                      /* 0x97750 DATA */
int FelonyDecreaseTimer;                                     /* 0x97730 DATA */
int FelonyIncreaseTime;                                      /* 0x97754 DATA */
int FelonyIncreaseTimer;                                     /* 0x97734 DATA */
int FelonyRating;                                            /* 0x97708 DATA */
int FrAng;                                                   /* 0x971B4 DATA */
int GameLevel;                                               /* 0x96834 TEXT */
enum GAME_TYPE GameType = 32;	/* 0x967F4 TEXT */
char GreyIcons[24];                                          /* 0xBEEBC DATA */
unsigned char High_shake_data[20] = { 255, 255, 200, 80, 80, 80, 80, 80, 70, 70, 70, 70, 70, 10, 10, 10, 10, 10, 10 };	/* 0x89EE4 TEXT */
char IconsLoaded;                                            /* 0x967BE TEXT */
char InWater;                                                /* 0x970F8 DATA */
char *LanguageFileName = "DATA\\LANG.ENG";	/* 0x96E30 TEXT */
PLAYBACKCAMERA *LastChange;                                  /* 0x96DB4 TEXT */
int LastHeading;                                             /* 0x97728 DATA */
char LeftLight;                                              /* 0x97458 DATA */
PATH_EVENT **LevelEvents[8] = { (PATH_EVENT **)&EventsLevel0, (PATH_EVENT **)&EventsLevel1, (PATH_EVENT **)&EventsLevel2, (PATH_EVENT **)&EventsLevel3, (PATH_EVENT **)&EventsLevel4, (PATH_EVENT **)&EventsLevel5, (PATH_EVENT **)&EventsLevel6, (PATH_EVENT **)&EventsLevel7 };	/* 0x89E84 TEXT */
char *LevelFiles[8] = { "LEVELS\\MIAMI.LEV", "LEVELS\\FRISCO.LEV", "LEVELS\\IVIEW.LEV", "LEVELS\\LA.LEV", "LEVELS\\FLAT.LEV", "LEVELS\\NEWYORK.LEV", "LEVELS\\TRAIN.LEV", "LEVELS\\CREDITS.LEV" };	/* 0x86EC0 TEXT */
unsigned char LoadedLevel = 255;	/* 0x967BD TEXT */
unsigned char Low_shake_data[8] = { 160, 160, 70, 70, 10, 10, 10, 10 };	/* 0x89F04 TEXT */
unsigned short MapClut;                                      /* 0x975FC DATA */
int MaxPlayerDamage = 8000;	/* 0x96E7C TEXT */
unsigned char Med_shake_data[12] = { 200, 200, 100, 70, 70, 70, 70, 70, 10, 10, 10 };	/* 0x89EF8 TEXT */
int MenuOffset;                                              /* 0x97650 DATA */
unsigned char NewLevel = 1;	/* 0x967BC TEXT */
PLAYBACKCAMERA *NextChange;                                  /* 0x96DAC TEXT */
int NightAmbient;                                            /* 0x97128 DATA */
unsigned char NoPlayerControl;                               /* 0x96899 TEXT */
int NumCheats = 8;	/* 0x967D8 TEXT */
unsigned char OverlayFlashValue;                             /* 0x975E0 DATA */
int PlayMode;                                                /* 0x97618 DATA */
PLAYBACKCAMERA *PlaybackCamera;                              /* 0x97608 DATA */
int PlayerCar;                                               /* 0x96888 TEXT */
PERCENTAGE_BAR PlayerDamageBar;                              /* 0xBE9E0 DATA */
short PlayerLastRoad;                                        /* 0x96FE8 DATA */
SXYPAIR *PlayerWayRecordPtr;                                 /* 0x9765C DATA */
int PolySizes[56] = { 8, 12, 16, 24, 20, 20, 28, 32, 8, 12, 16, 16, 0, 0, 0, 0, 12, 12, 12, 16, 20, 20, 24, 24, 0, 0, 0, 0, 0, 0, 0, 0, 8, 12, 16, 24, 20, 20, 28, 32, 0, 0, 0, 0, 0, 0, 0, 0, 12, 12, 12, 16, 20, 20, 24, 24 };	/* 0x89F1C TEXT */
int ReplayContinue;                                          /* 0x97678 DATA */
unsigned char ReplayMode;                                    /* 0x96898 TEXT */
char RightLight;                                             /* 0x97460 DATA */
int RoadMapHeight;                                           /* 0x9E718 DATA */
unsigned int RoadMapRegions[4];                              /* 0x9E734 DATA */
int RoadMapUnitXMid;                                         /* 0x9E71C DATA */
int RoadMapUnitZMid;                                         /* 0x9E720 DATA */
int RoadMapWidth;                                            /* 0x9E714 DATA */
ROADBLOCK Roadblock;                                         /* 0x99120 DATA */
int SetFastForward;                                          /* 0x96DA4 TEXT */
int Song_ID = -1;	/* 0x96C88 TEXT */
VECTOR StartPositions[8] = { { 134000, 3000, 420740 }, { -101503, 999, 132631 }, { -10500, 3000, -22144 }, { -511645, 0, -200225 }, { 148808, 6163, -112000 }, { -170000, 6163, 361000 }, { -10500, -6163, -22144 }, { -8995, -6163, 63655 } };	/* 0x8531C TEXT */
int TargetCar;                                               /* 0x96890 TEXT */
int TheRecordingCar;                                         /* 0x96884 TEXT */
PLAYBACKCAMERA *ThisChange;                                  /* 0x96DB0 TEXT */
int TimeToWay;                                               /* 0x9762C DATA */
SVECTOR TramSparkOffsets[4] = { { -600, -40, 350 }, { 600, -40, -350 }, { -600, -40, 350 }, { 600, -40, 350 } };	/* 0x89EC4 TEXT */
int VABID = -1;	/* 0x96C8C TEXT */
TEXTURE_DETAILS addcam;                                      /* 0xBBA70 DATA */
MATRIX aspect = { { { 6553 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x8AA38 TEXT */
TEXTURE_DETAILS autocam;                                     /* 0xB9038 DATA */
BOUND_BOX bbox[25];                                          /* 0x9ACAC DATA */
int building_far_dist;                                       /* 0x97144 DATA */
int building_near_dist;                                      /* 0x97148 DATA */
int cameraAngle = 1024;	/* 0x96A58 TEXT */
SVECTOR camera_angle;                                        /* 0x96C48 TEXT */
MATRIX camera_matrix;                                        /* 0xBBEA4 DATA */
VECTOR camera_position = { 0, -380 };	/* 0x8A8F0 TEXT */
unsigned char cameraview;                                    /* 0x96897 TEXT */
int cammapht2;                                               /* 0x97630 DATA */
int carTpages[8][8] = { { 30, 62, 27, 3, -1, -1, -1, -1 }, { 27, 6, 27, 67, -1, -1, -1, -1 }, { -1, 3, 4, 3, -1, -1, -1, -1 }, { 2, 3, 4, 5, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, -1, -1 }, { 24, 62, 27, 4, -1, -1, -1, -1 }, { 11, 3, 4, 3, -1, -1, -1, -1 }, { 5, 2, 3, 2, -1, -1, -1, -1 } };	/* 0x8ABAC TEXT */
CAR_COSMETICS car_cosmetics[4];                              /* 0x9AF04 DATA */
CAR_DATA car_data[25];                                       /* 0x9B0A4 DATA */
CDATA2D cd[2];                                               /* 0xB70C4 DATA */
char *cell_objects;                                          /* 0x97108 DATA */
unsigned short *cell_ptrs;                                   /* 0x970E0 DATA */
CELL_DATA *cells;                                            /* 0x970D4 DATA */
int cells_across = 1000;	/* 0x96A24 TEXT */
TEXTURE_DETAILS chasecar;                                    /* 0xBBC20 DATA */
int cheats_unused = 3;	/* 0x8686C TEXT */
TEXTURE_DETAILS choosecar;                                   /* 0xB7F2C DATA */
XYPAIR citylumps[8][4];                                      /* 0xBE0A4 DATA */
unsigned short civ_clut[600];                                /* 0xBE9FC DATA */
CIV_STATE civilian_ai_data[24];                              /* 0x98950 DATA */
TEXTURE_DETAILS clock;                                       /* 0xB9028 DATA */
int combointensity;                                          /* 0x971A0 DATA */
COP_SIGHT_DATA copSightData;                                 /* 0x97758 DATA */
COP cop_data[4];                                             /* 0xC4E38 DATA */
TEXTURE_DETAILS cop_texture;                                 /* 0xB9210 DATA */
TEXTURE_DETAILS credits_dlogo_tex;                           /* 0x1A3850 CRED */
TEXTURE_DETAILS credits_gt_tex;                              /* 0x1A3836 CRED */
TEXTURE_DETAILS credits_reflec_tex;                          /* 0x1A3828 CRED */
int debugCommand;                                            /* 0x9684C TEXT */
int debugFlag;                                               /* 0x96868 TEXT */
TEXTURE_DETAILS delcam;                                      /* 0xBABB0 DATA */
int demo;                                                    /* 0x967D0 TEXT */
TEXTURE_DETAILS digit_texture;                               /* 0xB9140 DATA */
MATRIX drawCarMat[25];                                       /* 0xAF6A0 DATA */
DRAW_MODE draw_mode_ntsc = { 0, 8, 0, 8, 512, 240 };	/* 0x8AB9C TEXT */
DRAW_MODE draw_mode_pal = { 0, 0, 0, 0, 512, 256, 0, 16 };	/* 0x8AB8C TEXT */
VECTOR dummy;                                                /* 0x8909C TEXT */
TEXTURE_DETAILS editcam;                                     /* 0xB90C0 DATA */
int editing_existing_camera;                                 /* 0x96DC0 TEXT */
int effectsSliderActive = 1;	/* 0x96C9C TEXT */
MATRIX face_camera;                                          /* 0xAF9C0 DATA */
MATRIX face_camera_work = { { { 4096 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x8A1EC TEXT */
FELONY_DATA felonyData;                                      /* 0x988C8 DATA */
int first_paletised_page;                                    /* 0x975CC DATA */
TEXTURE_DETAILS fixedcam;                                    /* 0xBB520 DATA */
RECT16 fontclutpos;                                          /* 0x976A4 DATA */
int frame_advance_count;                                     /* 0x9764C DATA */
RECT16 frame_copy_rect = { 0, 0, 512, 240 };	/* 0x96E28 TEXT */
TEXTURE_DETAILS frameadv;                                    /* 0xB81B8 DATA */
int gAttractReplay = 2;	/* 0x96DE4 TEXT */
int gCameraAngle = 2048;	/* 0x96A6C TEXT */
int gCameraDistance = 1600;	/* 0x96A60 TEXT */
int gCameraMaxDistance = 1600;	/* 0x96A64 TEXT */
short gCameraYawOffset;                                      /* 0x96A68 TEXT */
SAVE_DATA gCardBuffer;                                       /* 0xA083C DATA */
int gCardLoadOk;                                             /* 0x967F0 TEXT */
CHEATS gCheatFlags;                                          /* 0x9D8DC DATA */
COP_DATA gCopData;                                           /* 0xC4C7C DATA */
int gCurrentMissionNumber = -1;	/* 0x96808 TEXT */
int gDifficulty = 1;	/* 0x96870 TEXT */
int gDoCredits;                                              /* 0x96800 TEXT */
int gDoInterview;                                            /* 0x96854 TEXT */
int gDoLeaves = 1;	/* 0x96AC0 TEXT */
int gDoSkyDome = 1;	/* 0x967FC TEXT */
int gDoTraining;                                             /* 0x96858 TEXT */
int gDualShockMax = 255;	/* 0x96A04 TEXT */
int gExitLadder;                                             /* 0x967C4 TEXT */
int gFirstFrontendLoad = 1;	/* 0x967C0 TEXT */
int gFontOTIndex;                                            /* 0x96E34 TEXT */
unsigned char gHideHud;                                      /* 0x96896 TEXT */
int gInFrontend;                                             /* 0x967C8 TEXT */
int gInMotel;                                                /* 0x96804 TEXT */
int gInvincibleCar;                                          /* 0x9681C TEXT */
char gKeepReplayCameras;                                     /* 0x96895 TEXT */
int gLadderState;                                            /* 0x96814 TEXT */
char *gLangBuffer[164];                                      /* 0xBF7EC DATA */
int gLastChase;                                              /* 0x96914 TEXT */
int gLightsOn;                                               /* 0x970E8 DATA */
int gLoadedReplay;                                           /* 0x967E4 TEXT */
int gMasterVolume;                                           /* 0x96C94 TEXT */
int gMissionCompleted;                                       /* 0x970A8 DATA */
int gMissionRecording;                                       /* 0x9677C TEXT */
int gMissionReplaying;                                       /* 0x96780 TEXT */
int gMissionSfxOn;                                           /* 0x9779C DATA */
int gMissionSfxPitch;                                        /* 0x97798 DATA */
int gMusicType;                                              /* 0x977A0 DATA */
int gMusicVolume = -5000;	/* 0x96C90 TEXT */
int gNight;                                                  /* 0x96850 TEXT */
int gNumCitiesOpen = 2;	/* 0x967E0 TEXT */
short gPlayerCar0ShinyFaces[38] = { 23, 0, 1, 2, 3, 20, 21, 22, 23, 36, 37, 38, 39, 48, 49, 50, 51, 64, 65, 66, 67, 70, 71, 74, 75, 104, 105, 116, 117, 118, 119, 120, 121, 166, 176, 188, 192, -1 };	/* 0x8A910 TEXT */
int gPlayerCarLights;                                        /* 0x96AA4 TEXT */
int gPlayerCarModelType;                                     /* 0x9683C TEXT */
int gPlayerCopCar;                                           /* 0x96840 TEXT */
int gPlayerDrove;                                            /* 0x96848 TEXT */
int gPlayerImmune;                                           /* 0x96820 TEXT */
char gPlayerOnGrass;                                         /* 0x97028 DATA */
int gPlayerUpsideDown;                                       /* 0x96920 TEXT */
char gPlayerWrongWayFast;                                    /* 0xC6F02 DATA */
int gPracticeMode;                                           /* 0x967D4 TEXT */
unsigned char gRaceIndex;                                    /* 0x977BC DATA */
unsigned char gRainCount;                                    /* 0x96AA8 TEXT */
int gRenderToPlay = -1;	/* 0x967F8 TEXT */
unsigned int gReplayCheats;                                  /* 0x97644 DATA */
char gReplayEnded;                                           /* 0x967DD TEXT */
unsigned int gReplaySettings;                                /* 0x97640 DATA */
char gRunDebugCommand;                                       /* 0x96894 TEXT */
SAVE_DATA gSaveData = { 0, 0, 0, 0, { 0 }, { 0 }, { { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } } }, { { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } }, { { 0 }, 2147483647 } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } }, { { 0 }, 2147483647 } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } }, { { 0 }, 2147483647 } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } }, { { 0 }, 2147483647 } } } };	/* 0x868DC TEXT */
int gShowMap;                                                /* 0x967E8 TEXT */
int gSinkingTimer;                                           /* 0x970DC DATA */
int gSmokeDetail = 1;	/* 0x96ABC TEXT */
unsigned char gSnowCount;                                    /* 0x96AA9 TEXT */
SPEECH_QUEUE gSpeechQueue;                                   /* 0xBC9BC DATA */
int gStopPadReads;                                           /* 0x96878 TEXT */
int gTimeInWater;                                            /* 0x97004 DATA */
int gTrainingDemo;                                           /* 0x96874 TEXT */
int gTrainingLesson;                                         /* 0x96810 TEXT */
int gTrainingMode = 1;	/* 0x96784 TEXT */
int gUseCopModel;                                            /* 0x96770 TEXT */
int gVibration = 1;	/* 0x967EC TEXT */
int gameinit;                                                /* 0x967B8 TEXT */
int gcar_num;                                                /* 0x9740C DATA */
int ghost_mode;                                              /* 0x96880 TEXT */
TEXTURE_DETAILS incar;                                       /* 0xB8FD8 DATA */
MATRIX inv_camera_matrix;                                    /* 0xBBE84 DATA */
VECTOR leadcar_pos;                                          /* 0xA1AF0 DATA */
TEXTURE_DETAILS lenschan;                                    /* 0xBABA0 DATA */
TEXTURE_DETAILS light_texture;                               /* 0xB9170 DATA */
int lightning;                                               /* 0x96980 TEXT */
TEXTURE_DETAILS lookcar;                                     /* 0xBBDC0 DATA */
int main_cop_light_pos;                                      /* 0x97488 DATA */
unsigned char map_blip_grey[4] = { 64, 64, 64 };	/* 0x96D1C TEXT */
VECTOR map_translate = { 448, 190 };	/* 0x10C84 TEXT */
int mapstuff;                                                /* 0x9767C DATA */
MATRIX matrixtable[64];                                      /* 0xA6E8C DATA */
int maxcopcount;                                             /* 0x96C50 TEXT */
int maxrevdrop = 1440;	/* 0x96C68 TEXT */
int maxrevrise = 1600;	/* 0x96C6C TEXT */
MCS_DATA mcsData;                                            /* 0xC017C DATA */
unsigned char menu0[4] = { 0, 255 };	/* 0x8B698 TEXT */
unsigned char menu1[12] = { 1, 8, 2, 3, 20, 4, 5, 7, 9, 255 };	/* 0x8B69C TEXT */
unsigned char menu2[8] = { 10, 11, 12, 13, 255 };	/* 0x8B6A8 TEXT */
unsigned char menu3[4] = { 14, 255 };	/* 0x8B6B0 TEXT */
unsigned char menu4[4] = { 19, 255 };	/* 0x8B6B4 TEXT */
unsigned char menu5[8] = { 15, 16, 17, 18, 255 };	/* 0x8B6B8 TEXT */
unsigned char menu6[8] = { 10, 11, 12, 21, 6, 22, 255 };	/* 0x8B6C0 TEXT */
int menuactive;                                              /* 0x9761C DATA */
MISSION_PSX mission;                                         /* 0xC6F04 DATA */
VECTOR mission_target_pos;                                   /* 0xBE9B4 DATA */
int mission_target_set;                                      /* 0x975DC DATA */
MLADDER_CMD *mladder_command;                                /* 0x977EC DATA */
int mladder_flags;                                           /* 0x977E8 DATA */
int mladder_level;                                           /* 0x96F90 TEXT */
MODEL *modelpointers[804];                                   /* 0xA0E20 DATA */
MATRIX motel_base_matrix = { { { 6553 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x1CF2D8 FRONTEND */
int motel_camera_basis[9];                                   /* 0x1D3120 FRONTEND */
int motel_camera_basis_10;                                   /* 0x1D3148 FRONTEND */
int motel_camera_basis_9;                                    /* 0x1D3144 FRONTEND */
int motel_camera_moving;                                     /* 0x1CEF88 FRONTEND */
int motel_camera_option;                                     /* 0x1CEF84 FRONTEND */
TEXTURE_DETAILS motel_left_arrow_texture;                    /* 0x1D30F0 FRONTEND */
int motel_result = -1;	/* 0x1CF28C FRONTEND */
TEXTURE_DETAILS motel_right_arrow_texture;                   /* 0x1D3100 FRONTEND */
MLADDER_ROOM_PSX *motel_room;                                /* 0x1CEF58 FRONTEND */
TEXTURE_DETAILS movecam;                                     /* 0xBBDB0 DATA */
TEXTURE_DETAILS movecampos;                                  /* 0xB7EB8 DATA */
int musicSliderActive = 1;	/* 0x96C98 TEXT */
MATRIX norot;                                                /* 0xB8FE8 DATA */
TEXTURE_DETAILS ok;                                          /* 0xB736C DATA */
int pad_connected = 1;	/* 0x96A08 TEXT */
TEXTURE_DETAILS pause;                                       /* 0xB9290 DATA */
int pauseflag;                                               /* 0x9687C TEXT */
TEXTURE_DETAILS playcam;                                     /* 0xB737C DATA */
int player_position_known;                                   /* 0x9770C DATA */
int playerghost;                                             /* 0x96798 TEXT */
TEXTURE_DETAILS playpause;                                   /* 0xBBA60 DATA */
int quick_replay;                                            /* 0x9763C DATA */
int region_size;                                             /* 0x9733C DATA */
int regions_down;                                            /* 0x97374 DATA */
int regions_unpacked[4];                                     /* 0xAAF90 DATA */
char *replayBuffer;                                          /* 0x97670 DATA */
REPLAY_ICON replay_icons[23] = { { 40, 10, (TEXTURE_DETAILS *)&pause, "Pause", 40, 55 }, { 40, 10, (TEXTURE_DETAILS *)&playpause, "Play", 40, 55 }, { 120, 10, (TEXTURE_DETAILS *)&playcam, "Fast Forward", 120, 55 }, { 160, 10, (TEXTURE_DETAILS *)&frameadv, "Frame Advance", 160, 55 }, { 240, 10, (TEXTURE_DETAILS *)&addcam, "Add Camera", 240, 55 }, { 280, 10, (TEXTURE_DETAILS *)&editcam, "Change Camera", 280, 55 }, { 240, 150, (TEXTURE_DETAILS *)&delcam, "Delete Camera", 280, 170 }, { 320, 10, (TEXTURE_DETAILS *)&save2card, "Save Replay", 320, 55 }, { 80, 10, (TEXTURE_DETAILS *)&autocam, 0, 80, 55 }, { 360, 10, (TEXTURE_DETAILS *)&ok, "Exit Director", 360, 55 }, { 240, 38, (TEXTURE_DETAILS *)&incar, "In Car", 280, 58 }, { 240, 66, (TEXTURE_DETAILS *)&chasecar, "Chase Camera", 280, 86 }, { 240, 94, (TEXTURE_DETAILS *)&fixedcam, "Tripod Camera", 280, 114 }, { 240, 122, (TEXTURE_DETAILS *)&ok, "OK to Add Camera", 280, 142 }, { 280, 38, (TEXTURE_DETAILS *)&choosecar, "You or pursuer", 280, 83 }, { 280, 94, (TEXTURE_DETAILS *)&movecampos, "Move Camera", 280, 139 }, { 320, 94, (TEXTURE_DETAILS *)&lookcar, "Lock to Car", 320, 139 }, { 360, 94, (TEXTURE_DETAILS *)&movecam, "Rotate", 360, 139 }, { 400, 94, (TEXTURE_DETAILS *)&lenschan, "Zoom", 400, 139 }, { 280, 66, (TEXTURE_DETAILS *)&movecampos, "Move Camera", 280, 111 }, { 200, 10, (TEXTURE_DETAILS *)&restart, "Rewind to the beginning", 200, 55 }, { 240, 122, (TEXTURE_DETAILS *)&clock, "Move Camera Start", 280, 142 }, { 240, 178, (TEXTURE_DETAILS *)&ok, "Accept", 280, 198 } };	/* 0x8B528 TEXT */
TEXTURE_DETAILS restart;                                     /* 0xB7EA8 DATA */
int revsvolDrop = 4000;	/* 0x96C60 TEXT */
int revsvolIdleMin = 2000;	/* 0x96C64 TEXT */
int road_region_size;                                        /* 0x9737C DATA */
TEXTURE_DETAILS save2card;                                   /* 0xBBA50 DATA */
int *savemapinfo;                                            /* 0x967A0 TEXT */
unsigned char shake_request;                                 /* 0x972DC DATA */
int shinyCarsOption = 1;	/* 0x96A88 TEXT */
int showMissionTarget;                                       /* 0x975EC DATA */
RECT16 skyclutpos;                                           /* 0x974E0 DATA */
unsigned int slu[4] = { 1, 3, 2, 4 };	/* 0x8BBC8 TEXT */
SMOKE smoke[80];                                             /* 0xB92A0 DATA */
VECTOR stopZonePoints[4] = { { -500, 0, 500 }, { 500, 0, 500 }, { -500, 0, -500 }, { 500, 0, -500 } };	/* 0x10C94 TEXT */
unsigned short texture_cluts[128][32];                       /* 0x87030 TEXT */
int texture_is_icon;                                         /* 0x96CD0 TEXT */
unsigned short texture_pages[128];                           /* 0x86F30 TEXT */
char *(*tileDrawFunc)(void);                                 /* 0x89494 TEXT */
unsigned int *tile_overflow_buffer;                          /* 0x9715C DATA */
int time_taken;                                              /* 0x9760C DATA */
RigidBodyState tp[25];                                       /* 0x99CE8 DATA */
unsigned char tracking_car;                                  /* 0x97658 DATA */
int transparent;                                             /* 0x96978 TEXT */
CELL_OBJECT **transparent_buffer;                            /* 0x9719C DATA */
int units_across_halved;                                     /* 0x97398 DATA */
int units_down_halved;                                       /* 0x97368 DATA */
int variable_weather;                                        /* 0x96AB0 TEXT */
int vblcounter;                                              /* 0x97540 DATA */
int way_distance;                                            /* 0x97620 DATA */
int wetness;                                                 /* 0x97424 DATA */
VECTOR x;                                                    /* 0xC6CD8 DATA */
unsigned char xpos1[8] = { 112, 96, 80, 64, 64, 80, 96, 112 };	/* 0x8A8D8 TEXT */

/* NOTE: unresolved while generating:
   pointer 108e0 (no name)
   pointer 898a4 -> stru_898A4 (not visible)
   pointer 89afc -> stru_89AFC (not visible)
   pointer 89b38 -> stru_89B38 (not visible)
   pointer 89b74 -> stru_89B74 (not visible)
   pointer 898e0 -> stru_898E0 (not visible)
   pointer 8991c -> stru_8991C (not visible)
   pointer 89958 -> stru_89958 (not visible)
   pointer 89994 -> stru_89994 (not visible)
   pointer 899d0 -> stru_899D0 (not visible)
   pointer 89a0c -> stru_89A0C (not visible)
   pointer 89a48 -> stru_89A48 (not visible)
   pointer 89a84 -> stru_89A84 (not visible)
   pointer 89ac0 -> stru_89AC0 (not visible)
   pointer 89d54 -> stru_89D54 (not visible)
   pointer 89bec -> stru_89BEC (not visible)
   pointer 89c28 -> stru_89C28 (not visible)
   pointer 89c64 -> stru_89C64 (not visible)
   pointer 89ca0 -> stru_89CA0 (not visible)
   pointer 89cdc -> stru_89CDC (not visible)
   pointer 89d18 -> stru_89D18 (not visible)
   pointer 89bb0 -> stru_89BB0 (not visible)
   pointer 89dcc -> stru_89DCC (not visible)
   pointer 89d90 -> stru_89D90 (not visible)
   pointer 10d9c -> byte_10D9C (not visible)
*/
