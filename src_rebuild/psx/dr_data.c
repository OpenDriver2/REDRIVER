/* Driver 1 PSX - data the sources use but do not define yet. [A]
   GENERATED from the IDB by psx/tools/gen_data.py: the IDB types and initial values.
   Move an item into its owner source file when that file is reviewed. */
#include "driver.h"

int ActiveMenuItem = 1;	/* 0x96F08 TEXT */
AreaDataStr *AreaData;                                       /* 0x97294 DATA */
u_char *AreaTPages;                                          /* 0x97270 DATA */
int AttractMode;                                             /* 0x96844 TEXT */
int BackWheelRotation[25];                                   /* 0xAB6C4 DATA */
int CameraCar;                                               /* 0x9688C TEXT */
VECTOR CameraPos = { -45, -380, -125 };	/* 0x8A1DC TEXT */
int CarLightFadeBack;                                        /* 0x97440 DATA */
int CarLightFadeFront;                                       /* 0x97468 DATA */
int CheatCodes[8][14] = { { 0, 1, 2, 3, 0, 2, 3, 1, 2, 3, 0, 1, 2, -1 }, { 1, 1, 3, 3, 1, 3, 1, 0, 3, 2, 1, 0, 0, -1 }, { 0, 1, 2, 2, 2, 2, 1, 1, 2, 2, 0, 0, 3, -1 }, { 2, 2, 2, 3, 1, 2, 3, 1, 0, 3, 2, 1, 0, -1 }, { 2, 3, 2, 3, 0, 1, 2, 3, 0, 2, 1, 1, 1, -1 }, { 3, 1, 2, 3, 1, 0, 3, 3, 1, 1, 0, 3, 2, -1 }, { 3, -1 }, { 3, 3, 2, 1, 0, 3, 1, 0, 3, 3, 1, 3, 0, -1 } };	/* 0x8671C TEXT */
MISSION_TEXT_PSX CheckpointTexts[2] = { { 369, 13, "Checkpoint" }, { 369, 52, "best: ", 3, (int *)((char *)&mission + 232) } };	/* 0x8C228 TEXT */
int ClearCameras;                                            /* 0x96DD8 TEXT */
MATRIX2 CompoundMatrix[64];                                  /* 0xA5E3C DATA */
int Cont[4];                                                 /* 0xA1C08 DATA */
int CosX;                                                    /* 0x973F4 DATA */
int CurrentGameMode = 5;	/* 0x96F80 TEXT */
char CurrentPVS[7996];                                       /* 0xA80C4 DATA */
PERCENTAGE_BAR DamageBar;                                    /* 0xBE9C4 DATA */
char *DataFiles[4] = { "SOUND\\MUSIC.BIN", "DATA\\SKY.BIN", 0, "MISSIONS\\MISSION.BLK" };	/* 0x8AAFC TEXT */
unsigned char DebrisTimer;                                   /* 0x9678C TEXT */
char *DentingFiles[8] = { "DTM.BIN", "DTF.BIN", "DTI.BIN", "DTL.BIN", "DTM.BIN", "DTN.BIN", "DTM.BIN", "DTC.BIN" };	/* 0x86F00 TEXT */
MISSION_TEXT_PSX DirtTrackTexts[6] = { { 369, 13, "Lap" }, { 369, 52, "last: ", 3, (int *)((char *)&mission + 220) }, { 369, 66, "best: ", 3, (int *)((char *)&mission + 236) }, { 24, 38, "Records" }, { 24, 52, "lap: ", 3, (int *)((char *)&mission + 240) }, { 24, 66, "race: ", 3, (int *)((char *)&mission + 232) } };	/* 0x8C288 TEXT */
int DoNotSwap;                                               /* 0x96CB0 TEXT */
VECTOR Drift;                                                /* 0x8BC70 TEXT */
int FBnumPoints;                                             /* 0x96F84 TEXT */
int FBsegmentFrames = 20;	/* 0x96F74 TEXT */
int FelonyDecreaseTime;                                      /* 0x97750 DATA */
int FelonyDecreaseTimer;                                     /* 0x97730 DATA */
int FelonyIncreaseTime;                                      /* 0x97754 DATA */
int FelonyIncreaseTimer;                                     /* 0x97734 DATA */
int FelonyRating;                                            /* 0x97708 DATA */
int FrAng;                                                   /* 0x971B4 DATA */
int FrontWheelRotation[25];                                  /* 0xAB654 DATA */
int GameLevel;                                               /* 0x96834 TEXT */
enum GAME_TYPE GameType = 32;	/* 0x967F4 TEXT */
unsigned char High_shake_data[20] = { 255, 255, 200, 80, 80, 80, 80, 80, 70, 70, 70, 70, 70, 10, 10, 10, 10, 10, 10 };	/* 0x89EE4 TEXT */
unsigned int HorizonLookup[13] = { 11232013, 10526896, 1644046, 2960687, 9594154, 854536, 5927036, 12364691, 2300963, 9212320, 13138010, 2362629, 5268580 };	/* 0x8AA58 TEXT */
unsigned char HorizonTextures[48] = { 0, 2, 6, 10, 1, 5, 9, 4, 8, 11, 7, 3, 2, 11, 7, 3, 6, 10, 8, 4, 0, 1, 5, 9, 9, 0, 4, 8, 5, 1, 10, 6, 2, 3, 7, 11, 0, 4, 8, 3, 9, 5, 1, 7, 11, 2, 6, 10 };	/* 0x8AA8C TEXT */
char IconsLoaded;                                            /* 0x967BE TEXT */
char JunctionLightsChanged;                                  /* 0x97038 DATA */
unsigned char JunctionLightsNS;                              /* 0x97054 DATA */
int JunctionLightsTimer;                                     /* 0x97058 DATA */
unsigned char JunctionLightsWE;                              /* 0x97050 DATA */
XYPAIR *JunctionPositions;                                   /* 0x9703C DATA */
JUNCTION *Junctions;                                         /* 0x97040 DATA */
LAMP_STREAK Known_Lamps[21];                                 /* 0xB738C DATA */
char *LanguageFileName = "DATA\\LANG.ENG";	/* 0x96E30 TEXT */
int LastHeading;                                             /* 0x97728 DATA */
char LeftLight;                                              /* 0x97458 DATA */
char *LevelFiles[8] = { "LEVELS\\MIAMI.LEV", "LEVELS\\FRISCO.LEV", "LEVELS\\IVIEW.LEV", "LEVELS\\LA.LEV", "LEVELS\\FLAT.LEV", "LEVELS\\NEWYORK.LEV", "LEVELS\\TRAIN.LEV", "LEVELS\\CREDITS.LEV" };	/* 0x86EC0 TEXT */
int LightIndex;                                              /* 0x97464 DATA */
int LightSortCorrect;                                        /* 0x97480 DATA */
int LightningTimer = 10;	/* 0x96AAC TEXT */
int LoadedArea;                                              /* 0x972C0 DATA */
unsigned char LoadedLevel = 255;	/* 0x967BD TEXT */
int LoadingArea;                                             /* 0x969E8 TEXT */
unsigned char Low_shake_data[8] = { 160, 160, 70, 70, 10, 10, 10, 10 };	/* 0x89F04 TEXT */
int MaxPlayerDamage = 8000;	/* 0x96E7C TEXT */
unsigned char Med_shake_data[12] = { 200, 200, 100, 70, 70, 70, 70, 70, 10, 10, 10 };	/* 0x89EF8 TEXT */
SXYPAIR *Music_And_AmbientOffsets;                           /* 0x9723C DATA */
CAR_MODEL NewCarModel[4];                                    /* 0xAF5B0 DATA */
int NewLamp[21];                                             /* 0xBBDD0 DATA */
unsigned char NewLevel = 1;	/* 0x967BC TEXT */
int NightAmbient;                                            /* 0x97128 DATA */
unsigned char NoPlayerControl;                               /* 0x96899 TEXT */
int NoRainIndoors;                                           /* 0x97474 DATA */
int NumAreas;                                                /* 0x97264 DATA */
int NumCheats = 8;	/* 0x967D8 TEXT */
int NumJunctions;                                            /* 0x967AC TEXT */
int NumRoads;                                                /* 0x967A8 TEXT */
char *OrigSurfaceData;                                       /* 0x97048 DATA */
char OverlayOccupancyGrid[4];                                /* 0x96E5C TEXT */
char *PVS_Buffers[4];                                        /* 0xAA7E8 DATA */
int PlayerCar;                                               /* 0x96888 TEXT */
PERCENTAGE_BAR PlayerDamageBar;                              /* 0xBE9E0 DATA */
int PolySizes[56] = { 8, 12, 16, 24, 20, 20, 28, 32, 8, 12, 16, 16, 0, 0, 0, 0, 12, 12, 12, 16, 20, 20, 24, 24, 0, 0, 0, 0, 0, 0, 0, 0, 8, 12, 16, 24, 20, 20, 28, 32, 0, 0, 0, 0, 0, 0, 0, 0, 12, 12, 12, 16, 20, 20, 24, 24 };	/* 0x89F1C TEXT */
char PoolPrimData[16] = { 0, 8, 2, 9, 8, 1, 9, 3, 4, 10, 6, 11, 10, 5, 11, 7 };	/* 0x8A73C TEXT */
char *RegionSpoolInfo;                                       /* 0x97254 DATA */
unsigned char ReplayMode;                                    /* 0x96898 TEXT */
int ReplaySize;                                              /* 0x96DDC TEXT */
PADRECORD *ReplayStreams[3];                                 /* 0xBEED4 DATA */
char RightLight;                                             /* 0x97460 DATA */
ROADBOUNDS *RoadBounds;                                      /* 0x9704C DATA */
ROAD_LANE_INFO RoadLaneInfo[422];                            /* 0x9E744 DATA */
short *RoadMapDataRegions[4];                                /* 0x9E724 DATA */
int RoadMapHeight;                                           /* 0x9E718 DATA */
int *RoadMapInfoRegions[4];                                  /* 0x9D8F4 DATA */
unsigned int RoadMapRegions[4];                              /* 0x9E734 DATA */
int RoadMapUnitXMid;                                         /* 0x9E71C DATA */
int RoadMapUnitZMid;                                         /* 0x9E720 DATA */
int RoadMapWidth;                                            /* 0x9E714 DATA */
ROAD *Roads;                                                 /* 0x97044 DATA */
SVECTOR ShadowPoints[12] = { { 185, -80, -520 }, { -185, -80, -520 }, { 185, -80, 520 }, { -185, -80, 520 }, { 185, 40, -520 }, { -185, 40, -520 }, { 150, 130, -180 }, { -150, 130, -180 }, { 150, 130, 70 }, { -150, 130, 70 }, { 185, 40, 520 }, { -185, 40, 520 } };	/* 0x86698 TEXT */
int SinTabIndex1 = 10;	/* 0x96C14 TEXT */
int SinTabIndex2;                                            /* 0x96C18 TEXT */
int SinTabIndex3 = 5;	/* 0x96C1C TEXT */
int SinX;                                                    /* 0x973F0 DATA */
int SmokeCnt;                                                /* 0x96AB8 TEXT */
int Song_ID = -1;	/* 0x96C88 TEXT */
VECTOR StartPositions[8] = { { 134000, 3000, 420740 }, { -101503, 999, 132631 }, { -10500, 3000, -22144 }, { -511645, 0, -200225 }, { 148808, 6163, -112000 }, { -170000, 6163, 361000 }, { -10500, -6163, -22144 }, { -8995, -6163, 63655 } };	/* 0x8531C TEXT */
int StreakCount1;                                            /* 0x97448 DATA */
SURFACEINFO *SurfacePtrs[900];                               /* 0x9D904 DATA */
int TargetCar;                                               /* 0x96890 TEXT */
int TheRecordingCar;                                         /* 0x96884 TEXT */
MISSION_TEXT_PSX TrailblazerTexts[4] = { { 369, 13, "Flags" }, { 369, 52, "best" }, { 369, 80, "time: ", 3, (int *)((char *)&mission + 232) }, { 369, 66, "flags: ", 0, (int *)((char *)&mission + 244) } };	/* 0x8C248 TEXT */
int VABID = -1;	/* 0x96C8C TEXT */
int WindMagnitude;                                           /* 0x96C20 TEXT */
CAR_DATA *active_car_list[25];                               /* 0x9AC48 DATA */
TEXTURE_DETAILS addcam;                                      /* 0xBBA70 DATA */
int alleycount;                                              /* 0x96984 TEXT */
CELL_OBJECT *anim_obj_buffer[20];                            /* 0xA663C DATA */
TEXTURE_DETAILS arm1_texture;                                /* 0xB9250 DATA */
MATRIX aspect = { { { 6553 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x8AA38 TEXT */
TEXTURE_DETAILS autocam;                                     /* 0xB9038 DATA */
unsigned char barrel_region_x;                               /* 0x97310 DATA */
unsigned char barrel_region_z;                               /* 0x97318 DATA */
BOUND_BOX bbox[25];                                          /* 0x9ACAC DATA */
TEXTURE_DETAILS bird_texture1;                               /* 0xBBE24 DATA */
TEXTURE_DETAILS bird_texture2;                               /* 0xBBE34 DATA */
BIRD birds[4];                                               /* 0xB7E1C DATA */
int building_far_dist;                                       /* 0x97144 DATA */
int building_near_dist;                                      /* 0x97148 DATA */
int cameraAngle = 1024;	/* 0x96A58 TEXT */
SVECTOR camera_angle;                                        /* 0x96C48 TEXT */
MATRIX camera_matrix;                                        /* 0xBBEA4 DATA */
VECTOR camera_position = { 0, -380 };	/* 0x8A8F0 TEXT */
unsigned char cameraview;                                    /* 0x96897 TEXT */
int cammapht2;                                               /* 0x97630 DATA */
SVECTOR carDisplayOffset = { 0, 18, -25 };	/* 0x96A4C TEXT */
int carLightAngle;                                           /* 0x97438 DATA */
int carLightAngleAbs;                                        /* 0x97408 DATA */
int carLightPitch;                                           /* 0x97434 DATA */
int carLightPitchAbs;                                        /* 0x97404 DATA */
unsigned char carLightingNormals[512];                       /* 0xAB454 DATA */
CAR_POLY carPolyBuffer[667];                                 /* 0xAB728 DATA */
int carTpages[8][8] = { { 30, 62, 27, 3, -1, -1, -1, -1 }, { 27, 6, 27, 67, -1, -1, -1, -1 }, { -1, 3, 4, 3, -1, -1, -1, -1 }, { 2, 3, 4, 5, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, -1, -1 }, { 24, 62, 27, 4, -1, -1, -1, -1 }, { 11, 3, 4, 3, -1, -1, -1, -1 }, { 5, 2, 3, 2, -1, -1, -1, -1 } };	/* 0x8ABAC TEXT */
CAR_COSMETICS car_cosmetics[4];                              /* 0x9AF04 DATA */
CAR_DATA car_data[26];                                       /* 0x9B0A4 DATA */
int car_distance[25];                                        /* 0x9784C DATA */
unsigned short cd_icon[288] = { 16, 0, 8, 0, 44, 0, 0, 480, 16, 1, 29727, 10405, 11529, 13582, 18797, 23075, 7822, 11990, 24146, 21999, 18828, 15690, 12519, 10405, 10570, 15855, 524, 0, 0, 0, 8, 32, 0, 0, 65024, 30583, 63351, 14, 0, 0, 0, 0, 26222, 30583, 34679, 3720, 0, 0, 0, 24064, 26214, 30582, 34935, 39048, 14, 0, 0, 21984, 26214, 30582, 34935, 39304, 233, 0, 0, 21854, 26213, 30582, 34935, 39304, 3737, 0, 57344, 21844, 26213, 30582, 34935, 39320, 60073, 0, 19968, 21828, 26197, 30566, 34935, 39320, 43690, 14, 17408, 21572, 26197, 30566, 34935, 39321, 43690, 11, 17376, 17476, 25941, 30566, 34951, 43417, 47786, 235, 13104, 17475, 25941, 30566, 34951, 43673, 48042, 187, 13118, 17459, 21844, 30566, 39047, 43689, 48059, 3771, 13102, 17203, 21828, 65526, 39423, 47786, 48059, 3787, 8738, 13106, 21571, 65535, 45055, 48042, 52155, 3276, 8738, 8738, 62515, 61183, 65534, 52154, 52428, 3276, 8465, 8738, 61986, 239, 65504, 52428, 52428, 3549, 4369, 4369, 61713, 239, 65504, 56797, 56797, 3549, 56797, 56797, 64989, 239, 65504, 4369, 4369, 273, 52701, 52428, 64716, 239, 65504, 8738, 8738, 273, 52428, 52428, 64187, 61183, 65534, 9012, 8738, 546, 52428, 48059, 43691, 65535, 20479, 13124, 9011, 546, 48078, 48059, 39594, 65529, 22015, 13380, 13107, 3635, 48062, 43963, 39338, 30600, 22119, 17477, 13107, 3635, 48048, 43691, 35226, 30600, 22119, 17477, 13124, 51, 48096, 43690, 35225, 30600, 26215, 17493, 13380, 227, 43776, 39594, 35225, 30584, 26231, 17749, 17476, 3, 44544, 39594, 34969, 30584, 26231, 17749, 17476, 14, 57344, 39338, 34969, 30584, 26231, 21846, 58436, 0, 0, 39326, 34953, 30584, 26231, 21846, 3653, 0, 0, 39392, 34953, 30584, 26231, 21862, 229, 0, 0, 40448, 34952, 30584, 26231, 21862, 14, 0, 0, 0, 34958, 30583, 26487, 3686, 0, 0, 0, 0, 65024, 30583, 63351, 14 };	/* 0x89104 TEXT */
POLY_FT4 cd_sprite;                                          /* 0xA7B3C DATA */
char *cell_header;                                           /* 0x9708C DATA */
char *cell_objects;                                          /* 0x97108 DATA */
int cell_objects_add[5];                                     /* 0xAB040 DATA */
unsigned short *cell_ptrs;                                   /* 0x970E0 DATA */
int cell_size = 2;	/* 0x96A2C TEXT */
int cell_slots_add[5];                                       /* 0xAA7D4 DATA */
CELL_DATA *cells;                                            /* 0x970D4 DATA */
int cells_across = 1000;	/* 0x96A24 TEXT */
int cells_across_halved;                                     /* 0x97394 DATA */
int cells_down = 1000;	/* 0x96A28 TEXT */
int cells_down_halved;                                       /* 0x9736C DATA */
TEXTURE_DETAILS chasecar;                                    /* 0xBBC20 DATA */
TEXTURE_DETAILS chest1_texture;                              /* 0xB9220 DATA */
TEXTURE_DETAILS choosecar;                                   /* 0xB7F2C DATA */
int chunk_complete;                                          /* 0x97200 DATA */
XYPAIR citylumps[8][4];                                      /* 0xBE0A4 DATA */
unsigned short civ_clut[600];                                /* 0xBE9FC DATA */
TEXTURE_DETAILS clock;                                       /* 0xB9028 DATA */
TEXTURE_DETAILS collon_texture;                              /* 0xB9280 DATA */
int combointensity;                                          /* 0x971A0 DATA */
char continuous_track;                                       /* 0x9701C DATA */
int cop_respawn_timer;                                       /* 0x96FC8 DATA */
TEXTURE_DETAILS cop_texture;                                 /* 0xB9210 DATA */
int crateLength = 32;	/* 0x8BC64 TEXT */
VECTOR crateLocation;                                        /* 0x8BC44 TEXT */
int crateOffsetY = 20;	/* 0x8BC6C TEXT */
int crateOffsetZ = 60;	/* 0x8BC68 TEXT */
int crateScale = 1200;	/* 0x8BC54 TEXT */
VECTOR crateVelocity;                                        /* 0x8BC34 TEXT */
int crateWidth = 64;	/* 0x8BC60 TEXT */
TEXTURE_DETAILS credits_dlogo_tex;                           /* 0x1A3850 CRED */
TEXTURE_DETAILS credits_gt_tex;                              /* 0x1A3836 CRED */
TEXTURE_DETAILS credits_reflec_tex;                          /* 0x1A3828 CRED */
int current_barrel_region_xcell;                             /* 0x97320 DATA */
int current_barrel_region_zcell;                             /* 0x9731C DATA */
int current_cell_x;                                          /* 0x972FC DATA */
int current_cell_z;                                          /* 0x97300 DATA */
int current_object_computed_value;                           /* 0x9707C DATA */
int current_region;                                          /* 0x9732C DATA */
int current_sector;                                          /* 0x971F4 DATA */
SVECTOR cv[12];                                              /* 0xA1C58 DATA */
DEBRIS debris[60];                                           /* 0xBABC0 DATA */
TRI_POINT_LONG debris1_vert = { { -30, 30 }, { 0, -30 }, { 30, 30 } };	/* 0x8A7B0 TEXT */
TRI_POINT_LONG debris2_vert = { { -8, 8 }, { 0, -8 }, { 8, 8 } };	/* 0x8A7D4 TEXT */
TRI_POINT_LONG debris3_vert = { { -160, 0, 30 }, { 0, 0, 30 }, { 160, 0, -30 } };	/* 0x8A840 TEXT */
TEXTURE_DETAILS debrisTextureInfo;                           /* 0xB9180 DATA */
VECTOR debrisVelocity = { 0, 40 };	/* 0x10044 TEXT */
short debris_alloc[60];                                      /* 0xB9048 DATA */
CVECTOR debris_colour[16] = { { 100, 100, 100 }, { 20, 20, 40 }, { 94, 105, 159 }, { 127, 98, 144 }, { 90, 117, 117 }, { 159, 137, 94 }, { 186, 186, 127 } };	/* 0x8A770 TEXT */
TRI_POINT_LONG *debris_data[5] = { (TRI_POINT_LONG *)&debris1_vert, (TRI_POINT_LONG *)&leaf_vert, (TRI_POINT_LONG *)&litter_vert, (TRI_POINT_LONG *)&debris2_vert, (TRI_POINT_LONG *)&debris3_vert };	/* 0x8A864 TEXT */
MATRIX debris_mat;                                           /* 0xB9008 DATA */
TRI_POINT debris_rot1[32];                                   /* 0xBB5D0 DATA */
TRI_POINT debris_rot2[32];                                   /* 0xBB750 DATA */
TRI_POINT debris_rot3[32];                                   /* 0xBB8D0 DATA */
TRI_POINT *debris_rot_table[5] = { (TRI_POINT *)&debris_rot1, (TRI_POINT *)&leaf_rot, (TRI_POINT *)&litter_rot, (TRI_POINT *)&debris_rot2, (TRI_POINT *)&debris_rot3 };	/* 0x8A75C TEXT */
SVECTOR debris_rotvec;                                       /* 0x9744C DATA */
TEXTURE_DETAILS debris_texture;                              /* 0xB9260 DATA */
int debugCommand;                                            /* 0x9684C TEXT */
int debugFlag;                                               /* 0x96868 TEXT */
int debugRotation = -1;	/* 0x96C5C TEXT */
TEXTURE_DETAILS delcam;                                      /* 0xBABB0 DATA */
int demo;                                                    /* 0x967D0 TEXT */
TEXTURE_DETAILS digit_texture;                               /* 0xB9140 DATA */
MATRIX drawCarMat[25];                                       /* 0xAF6A0 DATA */
DRAW_MODE draw_mode_ntsc = { 0, 8, 0, 8, 512, 240 };	/* 0x8AB9C TEXT */
DRAW_MODE draw_mode_pal = { 0, 0, 0, 0, 512, 256, 0, 16 };	/* 0x8AB8C TEXT */
TEXTURE_DETAILS drop_texture;                                /* 0xB90F0 DATA */
VECTOR dummy;                                                /* 0x8909C TEXT */
TEXTURE_DETAILS editcam;                                     /* 0xB90C0 DATA */
int effectsSliderActive = 1;	/* 0x96C9C TEXT */
int endchunk;                                                /* 0x97224 DATA */
int explosionInitialised;                                    /* 0x96E74 TEXT */
MATRIX explosionMatrix;                                      /* 0x8BCC4 TEXT */
MATRIX face_camera;                                          /* 0xAF9C0 DATA */
MATRIX face_camera_work = { { { 4096 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x8A1EC TEXT */
FELONY_DATA felonyData;                                      /* 0x988C8 DATA */
int first_paletised_page;                                    /* 0x975CC DATA */
MATRIX fixedMeshMatrix = { { { 4096 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x890BC TEXT */
TEXTURE_DETAILS fixedcam;                                    /* 0xBB520 DATA */
COLOUR_BAND flagsColour[5] = { { { 80, 80, 80 } }, { { 130, 83, 35 }, 50 }, { { 110, 110, 118 }, 75 }, { { 150, 128, 50 }, 99 }, { { 150, 128, 110 }, 4096, 2 } };	/* 0x8C2E8 TEXT */
FLAREREC flare_info[8] = { { { 0, 0, 90 }, 16, 48 }, { { 80, 40, 4 }, 48, 72 }, { { 90 }, 48, 96 }, { { 0, 90 }, 16, 144 }, { { 0, 0, 90 }, 64, 160 }, { { 90, 90 }, 32, 184 }, { { 90 }, 32, 208 }, { { 0, 0, 90 }, 48, 15 } };	/* 0x8A878 TEXT */
TEXTURE_DETAILS flare_texture;                               /* 0xB9130 DATA */
RECT16 fontclutpos;                                          /* 0x976A4 DATA */
TEXTURE_DETAILS forearm1_texture;                            /* 0xB91A0 DATA */
RECT16 frame_copy_rect = { 0, 0, 512, 240 };	/* 0x96E28 TEXT */
TEXTURE_DETAILS frameadv;                                    /* 0xB81B8 DATA */
int frictionLimit[6] = { 5898240, 35389440, 5898240, 29491200, 176947200, 29491200 };	/* 0x866F8 TEXT */
MATRIX frustrum_matrix;                                      /* 0xA5E1C DATA */
int gBatterPlayer;                                           /* 0x96E68 TEXT */
int gCameraAngle = 2048;	/* 0x96A6C TEXT */
int gCameraDistance = 1600;	/* 0x96A60 TEXT */
int gCameraMaxDistance = 1600;	/* 0x96A64 TEXT */
short gCameraYawOffset;                                      /* 0x96A68 TEXT */
DENT_ZONE_POLYS *gCarDamageZonePolys;                        /* 0x973D0 DATA */
DENT_ZONE_VERTS *gCarDamageZoneVerts;                        /* 0x973E0 DATA */
int gCarPalette;                                             /* 0x96990 TEXT */
SAVE_DATA gCardBuffer;                                       /* 0xA083C DATA */
int gCardLoadOk;                                             /* 0x967F0 TEXT */
int gChaseHQMode = 1;	/* 0x9686C TEXT */
short gChaseModeHitsRequired = 20000;	/* 0x96E78 TEXT */
CHEATS gCheatFlags;                                          /* 0x9D8DC DATA */
int gCopRespawnTime = 60;	/* 0x96E64 TEXT */
TEXTURE_DETAILS gCrossTexture;                               /* 0xB91D0 DATA */
int gCurrentMissionNumber = -1;	/* 0x96808 TEXT */
int gDifficulty = 1;	/* 0x96870 TEXT */
int gDoCredits;                                              /* 0x96800 TEXT */
int gDoInterview;                                            /* 0x96854 TEXT */
int gDoLeaves = 1;	/* 0x96AC0 TEXT */
int gDoSkyDome = 1;	/* 0x967FC TEXT */
int gDoSmoke;                                                /* 0x96A44 TEXT */
int gDoTraining;                                             /* 0x96858 TEXT */
int gDualShockMax = 255;	/* 0x96A04 TEXT */
int gEngineDamage;                                           /* 0x96788 TEXT */
int gExitLadder;                                             /* 0x967C4 TEXT */
int gFirstFrontendLoad = 1;	/* 0x967C0 TEXT */
int gFontOTIndex;                                            /* 0x96E34 TEXT */
int gForceLowDetailCars;                                     /* 0x973B8 DATA */
TEXTURE_DETAILS gGhostTexture;                               /* 0xB9190 DATA */
char gHaveStoredData;                                        /* 0x967DC TEXT */
int gHeadTurn;                                               /* 0x96A78 TEXT */
int gHeadTurnTarget;                                         /* 0x96A74 TEXT */
unsigned char gHideHud;                                      /* 0x96896 TEXT */
int gInFrontend;                                             /* 0x967C8 TEXT */
int gInMotel;                                                /* 0x96804 TEXT */
int gInvincibleCar;                                          /* 0x9681C TEXT */
TEXTURE_DETAILS gJoypadTexture;                              /* 0xB9270 DATA */
char gKeepReplayCameras;                                     /* 0x96895 TEXT */
int gLadderState;                                            /* 0x96814 TEXT */
char *gLangBuffer[164];                                      /* 0xBF7EC DATA */
int gLastChase;                                              /* 0x96914 TEXT */
int gLightsOn;                                               /* 0x970E8 DATA */
TEXTURE_DETAILS gLineTexture;                                /* 0xB90E0 DATA */
int gLoadedReplay;                                           /* 0x967E4 TEXT */
int gMasterVolume;                                           /* 0x96C94 TEXT */
int gMissionCompleted;                                       /* 0x970A8 DATA */
int gMissionRecording;                                       /* 0x9677C TEXT */
int gMissionReplaying;                                       /* 0x96780 TEXT */
int gMissionSfxOn;                                           /* 0x9779C DATA */
int gMissionSfxPitch;                                        /* 0x97798 DATA */
int gMusicVolume = -5000;	/* 0x96C90 TEXT */
int gNeedToLoseTail;                                         /* 0x97794 DATA */
int gNextRainDrop;                                           /* 0x97428 DATA */
int gNight;                                                  /* 0x96850 TEXT */
int gNumCitiesOpen = 2;	/* 0x967E0 TEXT */
short gPlayerCar0ShinyFaces[38] = { 23, 0, 1, 2, 3, 20, 21, 22, 23, 36, 37, 38, 39, 48, 49, 50, 51, 64, 65, 66, 67, 70, 71, 74, 75, 104, 105, 116, 117, 118, 119, 120, 121, 166, 176, 188, 192, -1 };	/* 0x8A910 TEXT */
DENT_ZONE_POLYS *gPlayerCarDamageZonePolys;                  /* 0x973D4 DATA */
DENT_ZONE_VERTS *gPlayerCarDamageZoneVerts;                  /* 0x973E4 DATA */
int gPlayerCarLights;                                        /* 0x96AA4 TEXT */
int gPlayerCarModelType;                                     /* 0x9683C TEXT */
int gPlayerCopCar;                                           /* 0x96840 TEXT */
int gPlayerDrove;                                            /* 0x96848 TEXT */
int gPlayerImmune;                                           /* 0x96820 TEXT */
char gPlayerOnGrass;                                         /* 0x97028 DATA */
int gPlayerUpsideDown;                                       /* 0x96920 TEXT */
char gPlayerWrongWayFast;                                    /* 0xC6F02 DATA */
int gPracticeMode;                                           /* 0x967D4 TEXT */
int gPuppyDogCop;                                            /* 0x96E60 TEXT */
unsigned char gRaceIndex;                                    /* 0x977BC DATA */
RAIN_TYPE gRain[180];                                        /* 0xB81C8 DATA */
short gRainAlloc[180];                                       /* 0xB8028 DATA */
unsigned char gRainCount;                                    /* 0x96AA8 TEXT */
int gRenderToPlay = -1;	/* 0x967F8 TEXT */
unsigned int gReplayCheats;                                  /* 0x97644 DATA */
char gReplayEnded;                                           /* 0x967DD TEXT */
unsigned int gReplaySettings;                                /* 0x97640 DATA */
char gRunDebugCommand;                                       /* 0x96894 TEXT */
SAVE_DATA gSaveData = { 0, 0, 0, 0, { 0 }, { 0 }, { { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } } } }, { { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } }, { { 0 }, 2147483647 } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } }, { { 0 }, 2147483647 } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } }, { { 0 }, 2147483647 } }, { { { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 }, { { 0 }, 2147483647 } }, { { 0 }, 2147483647 } } } };	/* 0x868DC TEXT */
int gShadowTextureNum;                                       /* 0x97188 DATA */
int gShadowTexturePage;                                      /* 0x97184 DATA */
int gShowMap;                                                /* 0x967E8 TEXT */
int gSinkingTimer;                                           /* 0x970DC DATA */
int gSmokeDetail = 1;	/* 0x96ABC TEXT */
unsigned char gSnowCount;                                    /* 0x96AA9 TEXT */
SPEECH_QUEUE gSpeechQueue;                                   /* 0xBC9BC DATA */
int gStopPadReads;                                           /* 0x96878 TEXT */
TEXTURE_DETAILS gStopwatchTexture;                           /* 0xB9160 DATA */
TEXTURE_DETAILS gTasksTexture;                               /* 0xB91F0 DATA */
DENTUVS *gTempCarUVPtr;                                      /* 0x972F0 DATA */
SVECTOR gTempCarVertDump[25][128];                           /* 0xB09BC DATA */
DENTUVS gTempHDCarUVDump[25][150];                           /* 0xAFA10 DATA */
DENTUVS gTempLDCarUVDump[4][50];                             /* 0xB6DBC DATA */
DENTUVS gTempPlayerCarUVDump[260];                           /* 0xB08B8 DATA */
int gTimeInWater;                                            /* 0x97004 DATA */
int gTrainingDemo;                                           /* 0x96874 TEXT */
int gTrainingLesson;                                         /* 0x96810 TEXT */
int gTrainingMode = 1;	/* 0x96784 TEXT */
TEXTURE_DETAILS gTyreTexture;                                /* 0xBBE44 DATA */
int gUseBadGuyModel;                                         /* 0x96774 TEXT */
int gUseCopModel;                                            /* 0x96770 TEXT */
int gVibration = 1;	/* 0x967EC TEXT */
int gameinit;                                                /* 0x967B8 TEXT */
int gcar_num;                                                /* 0x9740C DATA */
int ghost_mode;                                              /* 0x96880 TEXT */
CELL_OBJECT **groundDebrisPtr = (CELL_OBJECT **)&ground_debris;	/* 0x9697C TEXT */
CELL_OBJECT *ground_debris[16];                              /* 0xA5DCC DATA */
TEXTURE_DETAILS head1_texture;                               /* 0xB9120 DATA */
int headTimer;                                               /* 0x96A7C TEXT */
unsigned char headings[4] = { 2, 3, 0, 1 };	/* 0x967B4 TEXT */
char inGameCamera[4] = { 1, 0, 2, 1 };	/* 0x968A4 TEXT */
TEXTURE_DETAILS incar;                                       /* 0xB8FD8 DATA */
int incar_camera_dist = 500;	/* 0x96A84 TEXT */
int initarea;                                                /* 0x97344 DATA */
FELONY_VALUE initialFelonyValue[11] = { { 659 }, { 659, 75 }, { 659 }, { 659 }, { 659, 659 }, { 1318, 659 }, { 659, 659 }, { 659, 25 }, { 659 }, { 659 }, { 659 } };	/* 0x8BB9C TEXT */
short initialOccurrenceDelay[12] = { 24, 0, 0, 0, 0, 0, 0, 0, 24, 0, 24 };	/* 0x8BB6C TEXT */
short initialReccurrenceDelay[12] = { 128, 0, 128, 64, 64, 32, 32, 0, 128, 256, 64 };	/* 0x8BB84 TEXT */
MATRIX inv_camera_matrix;                                    /* 0xBBE84 DATA */
MATRIX inv_matrixtable[64];                                  /* 0xA668C DATA */
TEXTURE_DETAILS jeans_texture;                               /* 0xB9150 DATA */
unsigned char lanes[9] = { 0, 1, 3, 7, 15, 31, 63, 127, 255 };	/* 0x86710 TEXT */
int last_track_state[2] = { -1, -1 };	/* 0x96790 TEXT */
VECTOR leadcar_pos;                                          /* 0xA1AF0 DATA */
LEAF leaf[50];                                               /* 0xB7584 DATA */
unsigned short leaf_alloc[50];                               /* 0xB7EC8 DATA */
MATRIX leaf_mat;                                             /* 0xBBA80 DATA */
TRI_POINT leaf_rot[32];                                      /* 0xBBAA0 DATA */
SVECTOR leaf_rotvec;                                         /* 0x9746C DATA */
TRI_POINT_LONG leaf_vert = { { -60, 10, 15 }, { 0, 0, 20 }, { 0, 0, -15 } };	/* 0x8A7F8 TEXT */
TEXTURE_DETAILS lenschan;                                    /* 0xBABA0 DATA */
short lensflare_buffer[160];                                 /* 0xB722C DATA */
RECT16 lensflare_source = { 1008, 449, 16, 10 };	/* 0x96C34 TEXT */
TEXTURE_DETAILS lensflare_texture;                           /* 0xB9110 DATA */
short light_col;                                             /* 0x97484 DATA */
TEXTURE_DETAILS light_pool_texture;                          /* 0xB91E0 DATA */
TEXTURE_DETAILS light_texture;                               /* 0xB9170 DATA */
int lightning;                                               /* 0x96980 TEXT */
TEXTURE_DETAILS lightref_texture;                            /* 0xB9230 DATA */
TRI_POINT litter_rot[32];                                    /* 0xBBC30 DATA */
TEXTURE_DETAILS litter_texture;                              /* 0xB90D0 DATA */
TRI_POINT_LONG litter_vert = { { -50, 0, 50 }, { 50, 0, 50 }, { -50, 0, -50 } };	/* 0x8A81C TEXT */
int littleBoxRange = 400;	/* 0x8BC5C TEXT */
int littleBoxWidth = 256;	/* 0x8BC58 TEXT */
int loadbank_read;                                           /* 0x97268 DATA */
int loadbank_write;                                          /* 0x97244 DATA */
short loading_region[4];                                     /* 0x9728C DATA */
TEXTURE_DETAILS lookcar;                                     /* 0xBBDC0 DATA */
char loseTailTargetArrowTris[24] = { 7, 8, 9, 7, 9, 10, 11, 12, 13, 11, 13, 14, 18, 11, 14, 18, 14, 15, 17, 18, 15, 17, 15, 16 };	/* 0x8B4AC TEXT */
int lvl5MeshColour0 = 7640224;	/* 0x969A8 TEXT */
int lvl5MeshColour1 = 6321286;	/* 0x969AC TEXT */
int lvl5MeshColour2 = 3159092;	/* 0x969B0 TEXT */
int main_cop_light_pos;                                      /* 0x97488 DATA */
unsigned char map_blip_grey[4] = { 64, 64, 64 };	/* 0x96D1C TEXT */
VECTOR map_translate = { 448, 190 };	/* 0x10C84 TEXT */
int mapstuff;                                                /* 0x9767C DATA */
MATRIX matrixtable[64];                                      /* 0xA6E8C DATA */
int maxcopcount;                                             /* 0x96C50 TEXT */
int maxrevdrop = 1440;	/* 0x96C68 TEXT */
int maxrevrise = 1600;	/* 0x96C6C TEXT */
MCS_POINT *mcsCameraParts[4] = { (MCS_POINT *)&mcsData, (MCS_POINT *)((char *)&mcsData + 24), (MCS_POINT *)((char *)&mcsData + 56), (MCS_POINT *)((char *)&mcsData + 80) };	/* 0x8B9F8 TEXT */
MCS_DATA mcsData;                                            /* 0xC017C DATA */
VECTOR *mcsLookTargets[4] = { (VECTOR *)&EventTargetPosition, (VECTOR *)((char *)&pedestrians + 1672), (VECTOR *)((char *)&pedestrians + 1584), (VECTOR *)((char *)&pedestrians + 1496) };	/* 0x8B9E8 TEXT */
int modelOtOffset = 14;	/* 0x96E6C TEXT */
CELL_OBJECT *model_object_ptrs[256];                         /* 0xA76AC DATA */
char *model_spool_buffer;                                    /* 0x97238 DATA */
MODEL *modelpointers[804];                                   /* 0xA0E20 DATA */
int models_ready;                                            /* 0x97248 DATA */
SVECTOR moon_position = { -32000, -6000, -5000 };	/* 0x96C2C TEXT */
int motel_camera_basis[9];                                   /* 0x1D3120 FRONTEND */
int motel_camera_basis_10;                                   /* 0x1D3148 FRONTEND */
int motel_camera_basis_9;                                    /* 0x1D3144 FRONTEND */
unsigned char *motel_subquad = (unsigned char *)((char *)&scratchpad + 32);	/* 0x1CF310 FRONTEND */
TEXTURE_DETAILS movecam;                                     /* 0xBBDB0 DATA */
TEXTURE_DETAILS movecampos;                                  /* 0xB7EB8 DATA */
int musicSliderActive = 1;	/* 0x96C98 TEXT */
int nTPchunks;                                               /* 0x97208 DATA */
int nTPchunks_reading;                                       /* 0x9720C DATA */
int nTPchunks_writing;                                       /* 0x97210 DATA */
int new_area_location;                                       /* 0x97230 DATA */
unsigned short *newmodels;                                   /* 0x972D0 DATA */
int next_debris;                                             /* 0x97414 DATA */
int next_debris_unused;                                      /* 0x97444 DATA */
int next_leaf;                                               /* 0x97430 DATA */
int next_smoke;                                              /* 0x9742C DATA */
char normalTargetArrowTris[9] = { 0, 1, 2, 0, 2, 6, 5, 3, 4 };	/* 0x8B4A0 TEXT */
MATRIX norot;                                                /* 0xB8FE8 DATA */
int ntpages;                                                 /* 0x97220 DATA */
int numBirds;                                                /* 0x97420 DATA */
int num_cars_drawn;                                          /* 0x973B4 DATA */
int num_cell_data;                                           /* 0x97348 DATA */
int num_cell_objects;                                        /* 0x97384 DATA */
int num_regions;                                             /* 0x97304 DATA */
int num_samples;                                             /* 0x97228 DATA */
int num_straddlers;                                          /* 0x97350 DATA */
int num_tyre_tracks[4];                                      /* 0xA1CCC DATA */
TEXTURE_DETAILS ok;                                          /* 0xB736C DATA */
int old_region;                                              /* 0x97324 DATA */
int overheadMapScale = 15;	/* 0x96D58 TEXT */
char *packed_cell_pointers;                                  /* 0x9724C DATA */
char padRecordingActive[4];                                  /* 0x96DA0 TEXT */
int pad_connected = 1;	/* 0x96A08 TEXT */
TEXTURE_DETAILS pause;                                       /* 0xB9290 DATA */
int pauseflag;                                               /* 0x9687C TEXT */
TEXTURE_DETAILS playcam;                                     /* 0xB737C DATA */
CAR_COSMETICS player_car_cosmetics[48] = { { { 130, 40, -525 }, { 145, 40, -525 }, { 150, 40, 520 }, { 110, 40, 520 }, { 110, 40, 520 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 130, 40, -525 }, { 170, 30, -560 }, { 165, 30, 540 }, { 130, 30, 540 }, { 90, 30, 540 }, { -100, 120, 580 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 200, -165, 340 }, { 200, -165, -310 }, { -200, -165, 340 }, { -200, -165, -310 } }, 4096, 8 }, { { 170, 40, -550 }, { 125, 40, -550 }, { 150, 50, 550 }, { 150, 50, 550 }, { 120, 50, 550 }, { -100, 90, 580 }, { 0, 10, -540 }, { -32, 30, -540 }, { { 200, -175, 300 }, { 200, -185, -290 }, { -200, -175, 300 }, { -200, -185, -290 } }, 4096, 8 }, { { 150, 35, -520 }, { 170, 35, -520 }, { 155, -5, 520 }, { 155, 0, 520 }, { 110, -5, 520 }, { -100, 40, 540 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 200, -165, 310 }, { 200, -165, -290 }, { -200, -165, 310 }, { -200, -165, -290 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 70, -570 }, { 150, 30, 550 }, { 140, 30, 550 }, { 110, 40, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 140, 40, -530 }, { 170, 40, -540 }, { 138, 40, 525 }, { 138, 40, 525 }, { 0, 40, 540 }, { -100, 100, 540 }, { 0, 10, -500 }, { 0, 30, -520 }, { { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } }, 4096, 8 }, { { 140, 40, -540 }, { 170, 40, -540 }, { 145, 40, 530 }, { 138, 40, 530 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 200, -165, 325 }, { 200, -165, -280 }, { -200, -165, 325 }, { -200, -165, -280 } }, 4096, 8 }, { { 140, 40, -520 }, { 170, 45, -520 }, { 150, 0, 520 }, { 138, 0, 520 }, { 120, 40, 520 }, { -100, 80, 560 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 200, -165, 325 }, { 200, -165, -270 }, { -200, -165, 325 }, { -200, -165, -270 } }, 4096, 8 }, { { 130, 10, -490 }, { 160, 50, -490 }, { 150, 0, 490 }, { 165, 0, 490 }, { 160, 10, 490 }, { -90, 80, 500 }, { 0, 10, -470 }, { -32, 30, -470 }, { { 180, -160, 330 }, { 180, -160, -260 }, { -180, -160, 330 }, { -180, -160, -260 } }, 4096, 8 }, { { 115, 35, -550 }, { 150, 35, -550 }, { 160, 35, 550 }, { 150, 30, 550 }, { 135, 35, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 170, -165, 320 }, { 170, -165, -290 }, { -170, -165, 320 }, { -170, -165, -290 } }, 4096, 8 }, { { 140, 30, -510 }, { 140, 50, -510 }, { 170, -20, 490 }, { 180, 0, 490 }, { 180, 35, 490 }, { -100, 110, 530 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 360 }, { 190, -165, -270 }, { -190, -165, 360 }, { -190, -165, -270 } }, 4096, 8 }, { { 120, 30, -480 }, { 150, 30, -480 }, { 150, 35, 480 }, { 150, 35, 480 }, { 130, 35, 480 }, { -100, 80, 520 }, { 0, 10, -450 }, { -32, 30, -480 }, { { 190, -165, 300 }, { 190, -165, -270 }, { -190, -165, 300 }, { -190, -165, -270 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 70, -570 }, { 150, 30, 550 }, { 140, 30, 550 }, { 110, 40, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 120, 30, -530 }, { 148, 30, -540 }, { 145, 15, 520 }, { 120, 15, 520 }, { 0, 40, 540 }, { -100, 100, 540 }, { 0, 10, -500 }, { 0, 30, -520 }, { { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } }, 4096, 8 }, { { 120, 40, -510 }, { 135, 40, -510 }, { 138, 40, 530 }, { 138, 40, 530 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 180, -165, 325 }, { 180, -165, -260 }, { -180, -165, 325 }, { -180, -165, -260 } }, 4096, 8 }, { { 140, 40, -500 }, { 170, 50, -500 }, { 138, 40, 510 }, { 138, 40, 510 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 185, -180, 280 }, { 185, -180, -290 }, { -185, -180, 280 }, { -185, -180, -290 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 70, -570 }, { 150, 30, 550 }, { 110, 40, 550 }, { 110, 40, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 130, 20, -525 }, { 130, 20, -570 }, { 120, 10, 550 }, { 115, 10, 550 }, { 85, 10, 550 }, { -100, 80, 550 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 180, -165, 300 }, { 180, -165, -280 }, { -180, -165, 300 }, { -180, -165, -280 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 70, -570 }, { 150, 30, 550 }, { 140, 30, 550 }, { 110, 40, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 170, -165, 335 }, { 170, -165, -300 }, { -170, -165, 335 }, { -170, -165, -300 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 70, -570 }, { 150, 30, 550 }, { 140, 30, 550 }, { 110, 40, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 210, -165, 310 }, { 210, -165, -280 }, { -210, -165, 380 }, { -210, -165, -280 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 70, -570 }, { 150, 30, 550 }, { 140, 30, 550 }, { 110, 40, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 130, 40, -530 }, { 148, 80, -540 }, { 138, 40, 525 }, { 138, 40, 525 }, { 0, 40, 540 }, { -100, 100, 540 }, { 0, 10, -500 }, { 0, 30, -520 }, { { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } }, 4096, 8 }, { { 140, 40, -540 }, { 148, 80, -540 }, { 138, 40, 530 }, { 138, 40, 530 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 180, -165, 350 }, { 180, -165, -270 }, { -180, -165, 350 }, { -180, -165, -270 } }, 4096, 8 }, { { 140, 40, -540 }, { 148, 80, -540 }, { 138, 40, 530 }, { 138, 40, 530 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 210, -165, 410 }, { 210, -165, -300 }, { -210, -165, 410 }, { -210, -165, -300 } }, 4096, 8 }, { { 120, 40, -450 }, { 158, 70, -450 }, { 140, 0, 555 }, { 120, 0, 555 }, { 90, 0, 555 }, { -100, 50, 570 }, { 0, 10, -490 }, { -32, 30, -470 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 120, 20, -500 }, { 158, 20, -500 }, { 150, 30, 490 }, { 140, 30, 490 }, { 110, 30, 490 }, { -100, 80, 500 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 120, 50, -525 }, { 130, 50, -530 }, { 130, 40, 520 }, { 130, 40, 520 }, { 80, 40, 520 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 170, -165, 310 }, { 170, -165, -290 }, { -170, -165, 310 }, { -170, -165, -290 } }, 4096, 8 }, { { 130, 50, -525 }, { 158, 40, -570 }, { 170, 30, 550 }, { 170, 30, 550 }, { 140, 30, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 210, -165, 380 }, { 210, -165, -290 }, { -210, -165, 380 }, { -210, -165, -290 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 70, -570 }, { 150, 30, 550 }, { 140, 30, 550 }, { 110, 40, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 130, 40, -530 }, { 148, 80, -540 }, { 138, 40, 525 }, { 138, 40, 525 }, { 0, 40, 540 }, { -100, 100, 540 }, { 0, 10, -500 }, { 0, 30, -520 }, { { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } }, 4096, 8 }, { { 130, 60, -510 }, { 155, 60, -510 }, { 160, 20, 490 }, { 160, 40, 490 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 200, -165, 325 }, { 200, -165, -280 }, { -200, -165, 325 }, { -200, -165, -280 } }, 4096, 8 }, { { 130, 40, -490 }, { 148, 40, -490 }, { 150, 30, 480 }, { 150, 30, 480 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 170, -165, 310 }, { 170, -165, -235 }, { -170, -165, 310 }, { -170, -165, -235 } }, 4096, 8 }, { { 120, 40, -525 }, { 160, 40, -500 }, { 160, -15, 510 }, { 160, 0, 510 }, { 160, 15, 510 }, { -100, 100, 520 }, { 0, 10, -490 }, { -32, 30, -470 }, { { 180, -165, 310 }, { 185, -165, -270 }, { -180, -165, 310 }, { -185, -165, -270 } }, 4096, 8 }, { { 125, 60, -550 }, { 158, 60, -550 }, { 160, 50, 550 }, { 160, 50, 550 }, { 135, 50, 550 }, { -100, 115, 580 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 185, -165, 325 }, { 185, -165, -305 }, { -185, -165, 325 }, { -185, -165, -305 } }, 4096, 8 }, { { 130, 50, -525 }, { 150, 50, -530 }, { 120, 30, 520 }, { 120, 30, 540 }, { 80, 30, 540 }, { -100, 100, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 180, -165, 340 }, { 180, -165, -290 }, { -180, -165, 340 }, { -180, -165, -290 } }, 4096, 8 }, { { 130, 40, -450 }, { 150, 40, -450 }, { 150, 10, 450 }, { 150, 5, 450 }, { 115, 0, 450 }, { -100, 40, 480 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -175, 310 }, { 190, -175, -250 }, { -190, -175, 310 }, { -190, -175, -250 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 40, -525 }, { 135, 20, 520 }, { 135, 20, 520 }, { 135, 20, 520 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 180, -165, 330 }, { 180, -180, -260 }, { -180, -165, 330 }, { -180, -180, -260 } }, 4096, 8 }, { { 145, 40, -570 }, { 175, 40, -570 }, { 170, 30, 550 }, { 150, 30, 550 }, { 130, 30, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 130, 60, -530 }, { 170, 60, -540 }, { 180, 40, 525 }, { 180, 40, 525 }, { 160, 40, 540 }, { -100, 100, 540 }, { 0, 10, -500 }, { 0, 30, -520 }, { { 186, -175, 350 }, { 186, -175, -310 }, { -186, -175, 350 }, { -186, -175, -310 } }, 4096, 8 }, { { 140, 60, -540 }, { 160, 60, -540 }, { 160, 60, 530 }, { 138, 60, 530 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 190, -190, 350 }, { 190, -190, -320 }, { -190, -190, 350 }, { -190, -190, -320 } }, 4096, 8 }, { { 135, 60, -500 }, { 158, 80, -500 }, { 145, 40, 540 }, { 145, 40, 540 }, { 145, 50, 540 }, { -100, 115, 580 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 370 }, { 190, -165, -285 }, { -190, -165, 370 }, { -190, -165, -285 } }, 4096, 8 }, { { 130, 50, -525 }, { 150, 50, -530 }, { 150, 55, 520 }, { 120, 50, 540 }, { 80, 50, 540 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 180, -190, 310 }, { 180, -190, -290 }, { -180, -190, 310 }, { -180, -190, -290 } }, 4096, 8 }, { { 130, 40, -450 }, { 150, 40, -450 }, { 90, 10, 450 }, { 150, 5, 450 }, { 115, 0, 450 }, { -100, 40, 480 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -175, 310 }, { 190, -175, -250 }, { -190, -175, 310 }, { -190, -175, -250 } }, 4096, 8 }, { { 130, 40, -525 }, { 158, 70, -570 }, { 150, 30, 550 }, { 140, 30, 550 }, { 110, 40, 550 }, { -100, 80, 560 }, { 0, 10, -490 }, { -32, 30, -500 }, { { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } }, 4096, 8 }, { { 130, 40, -530 }, { 148, 80, -540 }, { 138, 40, 525 }, { 138, 40, 525 }, { 0, 40, 540 }, { -100, 100, 540 }, { 0, 10, -500 }, { 0, 30, -520 }, { { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } }, 4096, 8 }, { { 140, 40, -540 }, { 148, 80, -540 }, { 138, 40, 530 }, { 138, 40, 530 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 190, -165, 350 }, { 190, -165, -300 }, { -190, -165, 350 }, { -190, -165, -300 } }, 4096, 8 }, { { 140, 30, -470 }, { 148, 60, -470 }, { 138, 30, 500 }, { 138, 40, 500 }, { 0, 40, 540 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 190, -165, 330 }, { 190, -165, -270 }, { -190, -165, 330 }, { -190, -165, -270 } }, 4096, 8 }, { { 140, 40, -510 }, { 120, 80, -510 }, { 150, 10, 500 }, { 138, 30, 500 }, { 0, 40, 500 }, { -100, 110, 540 }, { 0, 10, -500 }, { 0, 30, -500 }, { { 185, -180, 315 }, { 185, -180, -280 }, { -185, -180, 315 }, { -185, -180, -280 } }, 4096, 8 } };	/* 0x853D8 TEXT */
int player_damage_factor;                                    /* 0x977B0 DATA */
int playerghost;                                             /* 0x96798 TEXT */
int playerhitcopsanyway;                                     /* 0x9679C TEXT */
TEXTURE_DETAILS playpause;                                   /* 0xBBA60 DATA */
int pvs_square;                                              /* 0x97364 DATA */
int pvs_square_sq;                                           /* 0x973A8 DATA */
int quick_replay;                                            /* 0x9763C DATA */
int rain_rand;                                               /* 0x973FC DATA */
int region_size;                                             /* 0x9733C DATA */
int region_x;                                                /* 0x9730C DATA */
int region_z;                                                /* 0x97314 DATA */
int regions_down;                                            /* 0x97374 DATA */
int regions_unpacked[4];                                     /* 0xAAF90 DATA */
char *replayBuffer;                                          /* 0x97670 DATA */
TEXTURE_DETAILS restart;                                     /* 0xB7EA8 DATA */
int revsvolDrop = 4000;	/* 0x96C60 TEXT */
int revsvolIdleMin = 2000;	/* 0x96C64 TEXT */
int road_region_size;                                        /* 0x9737C DATA */
int sample_chunk;                                            /* 0x97274 DATA */
TEXTURE_DETAILS save2card;                                   /* 0xBBA50 DATA */
unsigned int savedSP;                                        /* 0x973AC DATA */
int *savemapinfo;                                            /* 0x967A0 TEXT */
int scare_target;                                            /* 0x97790 DATA */
TEXTURE_DETAILS sea_texture;                                 /* 0xB9200 DATA */
int sectors_this_chunk;                                      /* 0x971FC DATA */
int sectors_to_read;                                         /* 0x971F8 DATA */
int send_bank;                                               /* 0x97280 DATA */
POLY_FT4 shadowPolys[2][25];                                 /* 0xA216C DATA */
UV shadowuv;                                                 /* 0x97174 DATA */
int shinyCarsOption = 1;	/* 0x96A88 TEXT */
unsigned int sky_dome_textures[4][4] = { { 1, 0, 2, 3 }, { 2, 3, 1 }, { 1, 0, 2, 3 }, { 1, 0, 2, 3 } };	/* 0x8AABC TEXT */
unsigned int slu[4] = { 1, 3, 2, 4 };	/* 0x8BBC8 TEXT */
SMOKE smoke[80];                                             /* 0xB92A0 DATA */
unsigned short smoke_alloc[80];                              /* 0xBB530 DATA */
int smoke_count[4];                                          /* 0xA294C DATA */
TEXTURE_DETAILS smoke_texture;                               /* 0xB91B0 DATA */
VECTOR sparkVelocity = { 0, 50 };	/* 0x10034 TEXT */
int splashColour = 1644825;	/* 0x96C40 TEXT */
int splashRandomSeed = 9990948;	/* 0x96C44 TEXT */
POLY_F3 *spolys;                                             /* 0x9717C DATA */
int spool_regioncounter;                                     /* 0x9727C DATA */
SPL_REGIONINFO_D1 spool_regioninfo[8];                       /* 0xA7EA4 DATA */
int spool_regionpos;                                         /* 0x972BC DATA */
int spoolactive;                                             /* 0x972D4 DATA */
int spoolcounter;                                            /* 0x972B0 DATA */
SPOOLQ spooldata[48];                                        /* 0xA7BA4 DATA */
int spoolerror;                                              /* 0x972D8 DATA */
unsigned short *spoolinfo_offsets;                           /* 0x972AC DATA */
int spoolpos;                                                /* 0x97234 DATA */
int spoolpos_reading;                                        /* 0x969EC TEXT */
int spoolpos_writing;                                        /* 0x969F0 TEXT */
int spoolseek;                                               /* 0x97260 DATA */
unsigned int spuaddress;                                     /* 0x9729C DATA */
VECTOR stopZonePoints[4] = { { -500, 0, 500 }, { 500, 0, 500 }, { -500, 0, -500 }, { 500, 0, -500 } };	/* 0x10C94 TEXT */
CVECTOR streetLightColour = { 140, 140, 140 };	/* 0x96C04 TEXT */
CVECTOR streetLightColourDim = { 35, 35, 35 };	/* 0x96C08 TEXT */
SVECTOR sun_position = { -32000, -11000, -5000 };	/* 0x96C24 TEXT */
TEXTURE_DETAILS sun_texture;                                 /* 0xB9240 DATA */
int switch_detail_distance = 10000;	/* 0x96A48 TEXT */
int switch_spooltype;                                        /* 0x97204 DATA */
TARGET_ARROW_MODEL targetArrowModel[4] = { { (SVECTOR *)&targetArrowVerts, (char *)&normalTargetArrowTris, 3 }, { (SVECTOR *)&targetArrowVerts, (char *)&loseTailTargetArrowTris, 8 }, { (SVECTOR *)&targetArrowVerts, (char *)&windowTargetArrowTris, 10 }, { (SVECTOR *)&targetArrowVerts, "#$%#%&*#&*&')*')'(", 6 } };	/* 0x8B4F8 TEXT */
SVECTOR targetArrowVerts[43] = { { -230, -768 }, { 230, -768 }, { 230, -307 }, { 460, -307 }, { 0 }, { -460, -307 }, { -230, -307 }, { -153, -768 }, { 153, -768 }, { 153, -216 }, { -153, -216 }, { 140, -60 }, { 57, -8 }, { -57, -8 }, { -140, -60 }, { -140, -132 }, { -57, -184 }, { 57, -184 }, { 140, -132 }, { 283, -119 }, { 116, -15 }, { -116, -15 }, { -283, -119 }, { -283, -265 }, { -116, -369 }, { 116, -369 }, { 283, -265 }, { -76, -384 }, { -76, -432 }, { -153, -432 }, { -153, -480 }, { 153, -480 }, { 153, -432 }, { 76, -432 }, { 76, -384 }, { 353, -149 }, { 145, -19 }, { -145, -19 }, { -353, -149 }, { -353, -331 }, { -145, -461 }, { 145, -461 }, { 353, -331 } };	/* 0x8B348 TEXT */
char *target_address;                                        /* 0x971F0 DATA */
unsigned char target_barrel_region;                          /* 0x97328 DATA */
unsigned short texture_cluts[128][32];                       /* 0x87030 TEXT */
int texture_is_icon;                                         /* 0x96CD0 TEXT */
unsigned short texture_pages[128];                           /* 0x86F30 TEXT */
CELL_OBJECT **tile_overflow_buffer;                          /* 0x9715C DATA */
RECT16 tpage_send;                                           /* 0x97218 DATA */
TYRE_TRACK track_buffer[4][64];                              /* 0xA295C DATA */
unsigned char tracking_car;                                  /* 0x97658 DATA */
int transparent;                                             /* 0x96978 TEXT */
CELL_OBJECT **transparent_buffer;                            /* 0x9719C DATA */
int trayoffset = 24;	/* 0x96A3C TEXT */
int treecount;                                               /* 0x96998 TEXT */
int tsetcounter;                                             /* 0x972B4 DATA */
int tsetinfo[32];                                            /* 0xA7F50 DATA */
int tsetpos;                                                 /* 0x97250 DATA */
VECTOR tyreGrassSmokePos = { 0, 50 };	/* 0x10420 TEXT */
VECTOR tyre_new_positions[4];                                /* 0xA211C DATA */
VECTOR tyre_save_positions[4];                               /* 0xA20DC DATA */
int tyre_track_offset[4];                                    /* 0xA5D7C DATA */
int units_across_halved;                                     /* 0x97398 DATA */
int units_down_halved;                                       /* 0x97368 DATA */
int unpack_cellptr_flag;                                     /* 0x972A0 DATA */
int unpack_cellptr_tbl[3];                                   /* 0xA7F44 DATA */
int *unpack_roadi_dest;                                      /* 0x972C8 DATA */
int *unpack_roadi_src;                                       /* 0x972CC DATA */
int unpack_roadinfo_flag;                                    /* 0x972A8 DATA */
short *unpack_roadm_dest;                                    /* 0x97258 DATA */
short *unpack_roadm_src;                                     /* 0x9725C DATA */
int unpack_roadmap_flag;                                     /* 0x972A4 DATA */
int variable_weather;                                        /* 0x96AB0 TEXT */
int vblcounter;                                              /* 0x97540 DATA */
int view_dist;                                               /* 0x9735C DATA */
int weather_level;                                           /* 0x96C3C TEXT */
int wetness;                                                 /* 0x97424 DATA */
int wheelheight[4];                                          /* 0x9B094 DATA */
int whichCP;                                                 /* 0x973B0 DATA */
char windowTargetArrowTris[30] = { 19, 20, 21, 19, 21, 22, 26, 19, 22, 26, 22, 23, 25, 26, 23, 25, 23, 24, 27, 28, 34, 28, 33, 34, 29, 30, 31, 29, 31, 32 };	/* 0x8B4C4 TEXT */
unsigned char xpos1[8] = { 112, 96, 80, 64, 64, 80, 96, 112 };	/* 0x8A8D8 TEXT */

/* NOTE: unresolved while generating:
   pointer 108e0 (no name)
*/
