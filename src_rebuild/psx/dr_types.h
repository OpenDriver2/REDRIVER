/* Driver 1 PSX game types. GENERATED from the IDB local types by psx/tools/gen_types.py - */
/* change the types in the IDB and regenerate, do not edit by hand.                          */
#ifndef DR_TYPES_H
#define DR_TYPES_H

/* SDK types left to the PsyQ / PsyCross headers: $DF59013E9A4DC1A9A70DA1EE21A6B3EF CVECTOR CdlCB CdlFILE CdlFILTER CdlLOC DIRENTRY DISPENV DRAWENV DR_AREA DR_ENV DR_LOAD DR_MODE DR_MOVE DR_STP DR_TPAGE DR_TWIN DVECTOR EXEC LINE_F2 LINE_F4 LINE_G2 MATRIX MemCB OTTYPE POLY_F3 POLY_F4 POLY_FT3 POLY_FT4 POLY_G3 POLY_G4 POLY_GT3 POLY_GT4 RECT SPRT SVECTOR SpuCommonAttr SpuExtAttr SpuIRQCallbackProc SpuReverbAttr SpuStCallbackProc SpuStVoiceAttr SpuTransferCallbackProc SpuVoiceAttr SpuVolume TCB TILE TILE_1 VECTOR XMCHANNEL XMHEADER XMSONG XM_Feedback XM_HeaderInfo XM_VABInfo __builtin_va_list _physadr caddr_t daddr_t dev_t gid_t ino_t off_t qaddr_t size_t swblk_t time_t u_char u_int u_long u_short uchar uid_t uint ulong ushort va_list wchar_t */

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable: 4201) /* nameless struct/union */
#endif

typedef struct EXEC EXEC;
typedef struct DIRENTRY DIRENTRY;
typedef struct TCB TCB;
typedef struct CIV_ROUTE_ENTRY CIV_ROUTE_ENTRY;
typedef struct CAR_COSMETICS CAR_COSMETICS;
typedef struct MENU_ITEM MENU_ITEM;
typedef struct XYWH XYWH;
typedef struct MENU_HEADER MENU_HEADER;
typedef union RigidBodyState RigidBodyState;
typedef struct VECTOR2 VECTOR2;
typedef struct COP_ROUTE_ENTRY COP_ROUTE_ENTRY;
typedef struct COP COP;
typedef struct ROUTE_SEARCH_NODE_PSX ROUTE_SEARCH_NODE_PSX;
typedef struct WHEEL WHEEL;
typedef struct CAR_DATA CAR_DATA;
typedef struct LEAD_CAR LEAD_CAR;
typedef struct RVECTOR RVECTOR;
typedef struct CRVECTOR3 CRVECTOR3;
typedef struct CRVECTOR4 CRVECTOR4;
typedef struct SndVolume2 SndVolume2;
typedef struct VECTOR_NOPAD VECTOR_NOPAD;
typedef struct SVECTOR_NOPAD SVECTOR_NOPAD;
typedef struct BOX BOX;
typedef struct BSPHERE BSPHERE;
typedef struct RGB RGB;
typedef struct UV_INFO UV_INFO;
typedef struct XYPAIR XYPAIR;
typedef struct SXYPAIR SXYPAIR;
typedef struct GAP_INFO GAP_INFO;
typedef struct PSXBUTTON PSXBUTTON;
typedef struct PADRECORD PADRECORD;
typedef struct ARC_ENTRY ARC_ENTRY;
typedef struct USVECTOR_NOPAD USVECTOR_NOPAD;
typedef struct DRIVER2_STRAIGHT DRIVER2_STRAIGHT;
typedef struct OLD_DRIVER2_JUNCTION OLD_DRIVER2_JUNCTION;
typedef struct DRIVER2_JUNCTION DRIVER2_JUNCTION;
typedef struct DRIVER2_CURVE DRIVER2_CURVE;
typedef struct _sdPlane _sdPlane;
typedef struct _sdNode _sdNode;
typedef struct OrientedBox OrientedBox;
typedef struct _HANDLING_DATA _HANDLING_DATA;
typedef struct _APPEARANCE_DATA _APPEARANCE_DATA;
typedef struct CIV_STATE CIV_STATE;
typedef struct _COP_DATA _COP_DATA;
typedef struct LEAD_PARAMETERS LEAD_PARAMETERS;
typedef struct _EVENT _EVENT;
typedef struct MAPPING MAPPING;
typedef struct SAVED_PLAYER_POS SAVED_PLAYER_POS;
typedef struct SAVED_CAR_POS SAVED_CAR_POS;
typedef struct MISSION_DATA MISSION_DATA;
typedef struct SCORE_ENTRY SCORE_ENTRY;
typedef struct SCORE_TABLES SCORE_TABLES;
typedef struct ACTIVE_CHEATS ACTIVE_CHEATS;
typedef struct STREAM_SOURCE STREAM_SOURCE;
typedef struct MODEL MODEL;
typedef struct UV UV;
typedef struct TEXTURE_DETAILS TEXTURE_DETAILS;
typedef struct CELL_OBJECT CELL_OBJECT;
typedef struct ANIMATED_OBJECT ANIMATED_OBJECT;
typedef struct SMASHABLE_OBJECT SMASHABLE_OBJECT;
typedef struct GARAGE_DOOR GARAGE_DOOR;
typedef struct RGB16 RGB16;
typedef struct UnpaddedHackVector UnpaddedHackVector;
typedef struct UnpaddedCharVector UnpaddedCharVector;
typedef struct BVECTOR BVECTOR;
typedef struct ADJACENT_ROAD_INFO ADJACENT_ROAD_INFO;
typedef struct __188fake __188fake;
typedef struct FELONY_DELAY FELONY_DELAY;
typedef struct FELONY_VALUE FELONY_VALUE;
typedef struct DB DB;
typedef struct _TARGET _TARGET;
typedef struct MR_TIMER MR_TIMER;
typedef struct PEDESTRIAN PEDESTRIAN;
typedef struct PED_PART PED_PART;
typedef struct __skidinfo __skidinfo;
typedef struct __horninfo __horninfo;
typedef struct CYCLE_OBJECT CYCLE_OBJECT;
typedef struct __127fake __127fake;
typedef struct CAR_POLY CAR_POLY;
typedef struct COLOUR_BAND COLOUR_BAND;
typedef struct _PERCENTAGE_BAR _PERCENTAGE_BAR;
typedef struct COP_SIGHT_DATA COP_SIGHT_DATA;
typedef struct MAPTEX MAPTEX;
typedef struct OVERMAP OVERMAP;
typedef struct REPLAY_PARAMETER_BLOCK REPLAY_PARAMETER_BLOCK;
typedef struct __133fake __133fake;
typedef struct REPLAY_SAVE_HEADER REPLAY_SAVE_HEADER;
typedef struct REPLAY_STREAM_HEADER REPLAY_STREAM_HEADER;
typedef struct REPLAY_STREAM REPLAY_STREAM;
typedef struct _PING_PACKET _PING_PACKET;
typedef struct __115fake __115fake;
typedef struct ROADBLOCK ROADBLOCK;
typedef struct TestResult TestResult;
typedef struct __130fake __130fake;
typedef struct BUILDING_BOX BUILDING_BOX;
typedef struct CDATA2D CDATA2D;
typedef struct CRET2D CRET2D;
typedef struct __tunnelcoords __tunnelcoords;
typedef struct _ExOBJECT _ExOBJECT;
typedef struct BOMB BOMB;
typedef struct COLLISION_PACKET COLLISION_PACKET;
typedef struct _PLAYER _PLAYER;
typedef struct XZPAIR XZPAIR;
typedef struct CELL_DATA CELL_DATA;
typedef struct PACKED_CELL_OBJECT PACKED_CELL_OBJECT;
typedef struct _CARD _CARD;
typedef struct TIMSTRUCT TIMSTRUCT;
typedef struct SLICEHEADER SLICEHEADER;
typedef struct BLOCKINFO BLOCKINFO;
typedef struct CARDINFO CARDINFO;
typedef struct MCSLOT MCSLOT;
typedef struct MPAD MPAD;
typedef struct CELL_ITERATOR CELL_ITERATOR;
typedef struct POLYFT4LIT POLYFT4LIT;
typedef struct TEX_INFO TEX_INFO;
typedef struct __161fake __161fake;
typedef struct TEXTURE_LOOKUP TEXTURE_LOOKUP;
typedef struct CAR_MODEL CAR_MODEL;
typedef struct plotCarGlobals plotCarGlobals;
typedef struct _EXTRA_CIV_DATA _EXTRA_CIV_DATA;
typedef struct __234fake __234fake;
typedef struct __137fake __137fake;
typedef struct COP_DATA COP_DATA;
typedef struct FELONY_DATA FELONY_DATA;
typedef struct iVectNT iVectNT;
typedef struct __141fake __141fake;
typedef struct PLAYBACKCAMERA PLAYBACKCAMERA;
typedef struct CUTSCENE_BUFFER CUTSCENE_BUFFER;
typedef struct CUTSCENE_INFO CUTSCENE_INFO;
typedef struct CUTSCENE_HEADER CUTSCENE_HEADER;
typedef struct POLYFT4 POLYFT4;
typedef struct TPAN TPAN;
typedef struct __144fake __144fake;
typedef struct SMOKE SMOKE;
typedef struct DEBRIS DEBRIS;
typedef struct LEAF LEAF;
typedef struct DAMAGED_LAMP DAMAGED_LAMP;
typedef struct DAMAGED_OBJECT DAMAGED_OBJECT;
typedef struct TRI_POINT TRI_POINT;
typedef struct TRI_POINT_LONG TRI_POINT_LONG;
typedef struct RAIN_TYPE RAIN_TYPE;
typedef struct LAMP_STREAK LAMP_STREAK;
typedef struct CIV_ROUTE_DATA CIV_ROUTE_DATA;
typedef struct DENTUVS DENTUVS;
typedef struct HUBCAP HUBCAP;
typedef struct REPLAY_ICON REPLAY_ICON;
typedef struct MVERTEX MVERTEX;
typedef struct _pct _pct;
typedef struct MATRIX2 MATRIX2;
typedef struct Spool Spool;
typedef struct PL_POLYFT4 PL_POLYFT4;
typedef struct __147fake __147fake;
typedef struct VERTEX VERTEX;
typedef struct TRAILBLAZER_DATA TRAILBLAZER_DATA;
typedef struct SMASHED_CONE SMASHED_CONE;
typedef struct POLYCOORD POLYCOORD;
typedef struct FixedEvent FixedEvent;
typedef struct EventGlobal EventGlobal;
typedef struct __185fake __185fake;
typedef struct MissionTrain MissionTrain;
typedef struct Foam Foam;
typedef struct EventCarriage EventCarriage;
typedef struct MultiCar MultiCar;
typedef struct Helicopter Helicopter;
typedef struct Detonator Detonator;
typedef struct CameraDelay CameraDelay;
typedef struct EventCamera EventCamera;
typedef struct MULTICAR_DATA MULTICAR_DATA;
typedef struct RENDER_ARG RENDER_ARG;
typedef struct RENDER_ARGS RENDER_ARGS;
typedef struct __envsound __envsound;
typedef struct __envsoundtags __envsoundtags;
typedef struct __envsoundinfo __envsoundinfo;
typedef struct SPEECH_QUEUE SPEECH_QUEUE;
typedef struct __othercarsound __othercarsound;
typedef struct __tunnelinfo __tunnelinfo;
typedef struct __bitfield64 __bitfield64;
typedef struct GEAR_DESC GEAR_DESC;
typedef struct PSXSCREEN PSXSCREEN;
typedef struct MISSION_STEP MISSION_STEP;
typedef struct BOUND_BOX BOUND_BOX;
typedef struct _HANDLING_TYPE _HANDLING_TYPE;
typedef struct CHEATS CHEATS;
typedef struct __125fake __125fake;
typedef struct BOXINFO BOXINFO;
typedef struct MAP_DATA MAP_DATA;
typedef struct GAME_SAVE_HEADER GAME_SAVE_HEADER;
typedef struct CONFIG_SAVE_HEADER CONFIG_SAVE_HEADER;
typedef struct OUT_CELL_FILE_HEADER OUT_CELL_FILE_HEADER;
typedef struct AREA_LOAD_INFO AREA_LOAD_INFO;
typedef struct __140fake __140fake;
typedef struct ROAD_MAP_LUMP_DATA ROAD_MAP_LUMP_DATA;
typedef struct __io __io;
typedef struct __xa_request __xa_request;
typedef struct _MISSION _MISSION;
typedef struct _ROUTE_INFO _ROUTE_INFO;
typedef struct MR_MISSION MR_MISSION;
typedef struct STOPCOPS STOPCOPS;
typedef struct MR_THREAD MR_THREAD;
typedef struct POLYFT3 POLYFT3;
typedef struct BONE BONE;
typedef struct PED_DATA PED_DATA;
typedef struct tRay tRay;
typedef struct tRange tRange;
typedef struct tAABB tAABB;
typedef struct PADRAW PADRAW;
typedef struct DUPLICATION DUPLICATION;
typedef struct tNode tNode;
typedef struct __237fake __237fake;
typedef struct __238fake __238fake;
typedef struct __167fake __167fake;
typedef struct PLAYER_SCORE PLAYER_SCORE;
typedef struct SEATED_PEDESTRIANS SEATED_PEDESTRIANS;
typedef struct CAR_COLLISION_BOX CAR_COLLISION_BOX;
typedef struct PEDESTRIAN_ROADS PEDESTRIAN_ROADS;
typedef struct OUT_FONTINFO OUT_FONTINFO;
typedef struct FONT_DIGIT FONT_DIGIT;
typedef struct TEXINF TEXINF;
typedef struct SHADOWHDR SHADOWHDR;
typedef struct TYRE_TRACK TYRE_TRACK;
typedef struct S_XYZ S_XYZ;
typedef struct FLAREREC FLAREREC;
typedef struct __LSBDinfo __LSBDinfo;
typedef struct CHANNEL_DATA CHANNEL_DATA;
typedef struct SAMPLE_DATA SAMPLE_DATA;
typedef struct __154fake __154fake;
typedef struct __pauseinfo __pauseinfo;
typedef struct SPOOLQ SPOOLQ;
typedef struct SPL_REGIONINFO SPL_REGIONINFO;
typedef struct AreaDataStr AreaDataStr;
typedef struct __212fake __212fake;
typedef struct DRAW_MODE DRAW_MODE;
typedef struct TARGET_ARROW_MODEL TARGET_ARROW_MODEL;
typedef struct TP TP;
typedef struct CAR_LOCALS CAR_LOCALS;
typedef struct XA_TRACK XA_TRACK;
typedef struct __198fake __198fake;
typedef struct FE_CHARDATA FE_CHARDATA;
typedef struct FE_FONT FE_FONT;
typedef struct SCREEN_LIMITS SCREEN_LIMITS;
typedef struct BOTCH BOTCH;
typedef struct FILEFORMAT FILEFORMAT;
typedef struct SLICE SLICE;
typedef struct MouseData MouseData;
typedef struct NegconData NegconData;
typedef struct AnalogjoyData AnalogjoyData;
typedef struct TapCtrllerData TapCtrllerData;
typedef struct MultiTapData MultiTapData;
typedef struct FONTTABSTRUCT FONTTABSTRUCT;
typedef struct KANJILOOKUP KANJILOOKUP;
typedef struct POINT POINT;
typedef struct DISPMAN DISPMAN;
typedef struct ControllerPacket ControllerPacket;
typedef struct XMFileHeader XMFileHeader;
typedef struct PAD PAD;
typedef struct DMSVariable DMSVariable;
typedef struct ROUTE_DATA ROUTE_DATA;
typedef struct JENTRY JENTRY;
typedef struct JUNCTION JUNCTION;
typedef struct ROAD ROAD;
typedef struct MISSION_LOOKUP MISSION_LOOKUP;
typedef struct ROADBOUNDS ROADBOUNDS;
typedef struct ROAD_LANE_INFO ROAD_LANE_INFO;
typedef struct MCS_CAMERA MCS_CAMERA;
typedef struct MCS_DATA MCS_DATA;
typedef struct BIRD BIRD;
typedef struct POLYGT3 POLYGT3;
typedef struct POLYGT4 POLYGT4;
typedef struct RGBA RGBA;
typedef struct FE_TEXT FE_TEXT;
typedef struct FE_POLY FE_POLY;
typedef struct FE_BUTTON FE_BUTTON;
typedef struct FE_TEXTURE FE_TEXTURE;
typedef struct FE_TPAGE FE_TPAGE;
typedef struct HISCORE_ENTRY HISCORE_ENTRY;
typedef struct HISCORE_TABLE HISCORE_TABLE;
typedef struct HISCORE_TABLE_LAP HISCORE_TABLE_LAP;
typedef struct SAVE_DATA SAVE_DATA;
typedef struct MLADDER_CMD MLADDER_CMD;
typedef struct MLADDER_MESSAGE_PSX MLADDER_MESSAGE_PSX;
typedef struct MLADDER_ROOM_PSX MLADDER_ROOM_PSX;
typedef struct MLADDER_RENDER MLADDER_RENDER;
typedef struct PAD_PSX PAD_PSX;
typedef struct TestBoundBox TestBoundBox;
typedef struct EVENT_NODE EVENT_NODE;
typedef struct PATH_EVENT PATH_EVENT;
typedef struct PAUSE_TEXT PAUSE_TEXT;
typedef struct PAUSE_ITEM PAUSE_ITEM;
typedef struct SPL_REGIONINFO_D1 SPL_REGIONINFO_D1;
typedef struct MISSION_SOUND_PSX MISSION_SOUND_PSX;
typedef struct MISSION_TARGET_PSX MISSION_TARGET_PSX;
typedef struct SAVED_PLAYER_POS_PSX SAVED_PLAYER_POS_PSX;
typedef struct SAVED_CAR_POS_PSX SAVED_CAR_POS_PSX;
typedef struct MISSION_TEXT_PSX MISSION_TEXT_PSX;
typedef struct MISSION_PSX MISSION_PSX;
typedef struct MODEL_PLOT MODEL_PLOT;
typedef struct PED_PLOT PED_PLOT;
typedef struct SHINY_PLOT SHINY_PLOT;
typedef struct MOTEL_VERTEX MOTEL_VERTEX;
typedef struct MOTEL_PLOT MOTEL_PLOT;
typedef struct MESH_PLOT MESH_PLOT;
typedef union SCRATCHPAD SCRATCHPAD;
typedef struct INTERVIEW_TASK_PSX INTERVIEW_TASK_PSX;
typedef struct GHOST_TRAIL_PSX GHOST_TRAIL_PSX;
typedef struct JOYPAD_BUTTON_PSX JOYPAD_BUTTON_PSX;
typedef struct TRAINING_OBJECT_PSX TRAINING_OBJECT_PSX;
typedef struct FE_TEXT_PARAMS FE_TEXT_PARAMS;
typedef struct FE_FONTRANGE FE_FONTRANGE;
typedef struct FE_FONTDEF FE_FONTDEF;
typedef struct MCARD_FILE MCARD_FILE;
typedef struct MCARD_SLOT MCARD_SLOT;
typedef struct MCARD_ICON_TIM MCARD_ICON_TIM;
typedef struct MOTEL_CAM_FRAME MOTEL_CAM_FRAME;
typedef struct MOTEL_CAM_PATH MOTEL_CAM_PATH;
typedef struct ANSWERPHONE_MESSAGE ANSWERPHONE_MESSAGE;
typedef struct CREDITS_INFO_PSX CREDITS_INFO_PSX;
typedef struct PLANE_PSX PLANE_PSX;
typedef struct SIPOLY SIPOLY;
typedef struct SURFACEINFO SURFACEINFO;
typedef struct CAR_DRAW_LIST_PSX CAR_DRAW_LIST_PSX;
typedef struct PING_POINT PING_POINT;

typedef int BOOL;

struct CIV_ROUTE_ENTRY
{
  short dir;
  unsigned short pathType;
  int distAlongSegment;
  int x;
  int z;
};

struct CAR_COSMETICS
{
  SVECTOR headLight;
  SVECTOR frontInd;
  SVECTOR backInd;
  SVECTOR brakeLight;
  SVECTOR revLight;
  SVECTOR policeLight;
  SVECTOR smoke;
  SVECTOR fire;
  SVECTOR wheelDisp[4];
  short powerRatio;
  short extraInfo;
};

typedef char EXIT_VALUE;
enum
{
  MENU_QUIT_NONE = 0x0,
  MENU_QUIT_CONTINUE = 0x1,
  MENU_QUIT_QUIT = 0x2,
  MENU_QUIT_RESTART = 0x3,
  MENU_QUIT_DIRECTOR = 0x4,
  MENU_QUIT_QUICKREPLAY = 0x5,
  MENU_QUIT_BACKMENU = 0x6,
  MENU_QUIT_NEXTMISSION = 0x7,
};

struct MENU_ITEM
{
  char *Text;
  unsigned char Type;
  unsigned char Justify;
  void (*func)();
  EXIT_VALUE ExitValue;
  MENU_HEADER *SubMenu;
};

struct XYWH
{
  short x;
  short y;
  short w;
  short h;
};

struct MENU_HEADER
{
  char *Title;
  XYWH Bound;
  unsigned char NumItems;
  MENU_ITEM *MenuItems;
};

typedef char PAUSEMODE;
enum
{
  PAUSEMODE_PAUSE = 0x0,
  PAUSEMODE_PAUSEP1 = 0x1,
  PAUSEMODE_PAUSEP2 = 0x2,
  PAUSEMODE_GAMEOVER = 0x3,
  PAUSEMODE_COMPLETE = 0x4,
  PAUSEMODE_PADERROR = 0x5,
};

typedef char PED_ACTION_TYPE;
enum
{
  PED_ACTION_WALK = 0x0,
  PED_ACTION_RUN = 0x1,
  PED_ACTION_BACK = 0x2,
  PED_ACTION_GETINCAR = 0x3,
  PED_ACTION_GETOUTCAR = 0x4,
  PED_ACTION_TIME = 0x5,
  PED_ACTION_PRESSBUTTON = 0x6,
  PED_ACTION_SIT = 0x7,
  PED_ACTION_CIVWALK = 0x8,
  PED_ACTION_CIVRUN = 0x9,
  PED_ACTION_JUMP = 0xA,
  PED_ACTION_CIVSIT = 0xB,
  PED_ACTION_COPSTAND = 0xC,
  PED_ACTION_COPCROUCH = 0xD,
  PED_ACTION_TALK = 0xE,
  PED_ACTION_STOPPING = 0xF,
};

typedef char PED_MODEL_TYPES;
enum
{
  TANNER_MODEL = 0x0,
  OTHER_MODEL = 0x1,
  OTHER_SPRITE = 0x2,
  CIVILIAN = 0x3,
};

typedef short ExplosionType;
enum
{
  BIG_BANG = 0x0,
  LITTLE_BANG = 0x1,
  HEY_MOMMA = 0x29A,
  BANG_USED = 0x3E7,
};

typedef char AIZone;
enum
{
  zoneFrnt = 0x0,
  zoneBack = 0x1,
  zoneLeft = 0x2,
  zoneRght = 0x3,
};

typedef char SpecialCamera;
enum
{
  SPECIAL_CAMERA_SET = 0x0,
  SPECIAL_CAMERA_SET2 = 0x1,
  SPECIAL_CAMERA_RESET = 0x2,
  SPECIAL_CAMERA_WAIT = 0x3,
};

typedef char VisType;
enum
{
  VIS_INIT = 0x0,
  VIS_SORT = 0x1,
  VIS_ADD = 0x2,
  VIS_NEXT = 0x3,
};

typedef char Station;
enum
{
  EVENT_NO_STATION = 0x0,
  EVENT_APPROACHING = 0x1,
  EVENT_LEAVING = 0x2,
};

typedef char GAMEMODE;
enum
{
  GAMEMODE_NORMAL = 0x0,
  GAMEMODE_QUIT = 0x1,
  GAMEMODE_RESTART = 0x2,
  GAMEMODE_REPLAY = 0x3,
  GAMEMODE_DIRECTOR = 0x4,
  GAMEMODE_NEXTMISSION = 0x5,
  GAMEMODE_DEMO = 0x6,
};

typedef char GAMETYPE;
enum
{
  GAME_MISSION = 0x0,
  GAME_TAKEADRIVE = 0x1,
  GAME_IDLEDEMO = 0x2,
  GAME_PURSUIT = 0x3,
  GAME_GETAWAY = 0x4,
  GAME_GATERACE = 0x5,
  GAME_CHECKPOINT = 0x6,
  GAME_TRAILBLAZER = 0x7,
  GAME_SURVIVAL = 0x8,
  GAME_INVALIDGAME1 = 0x9,
  GAME_REPLAYMISSION = 0xA,
  GAME_COPSANDROBBERS = 0xB,
  GAME_CAPTURETHEFLAG = 0xC,
  GAME_SECRET = 0xD,
  GAME_CONTINUEMISSION = 0xE,
  GAME_LOADEDREPLAY = 0xF,
};

typedef char FAIL_REASON;
enum
{
  FAILED_OUTOFTIME = 0x0,
  FAILED_CnR_LOSTHIM = 0x1,
  FAILED_MESSAGESET = 0x2,
};

typedef char LIMBS;
enum
{
  ROOT = 0x0,
  LOWERBACK = 0x1,
  JOINT_1 = 0x2,
  NECK = 0x3,
  HEAD = 0x4,
  LSHOULDER = 0x5,
  LELBOW = 0x6,
  LHAND = 0x7,
  LFINGERS = 0x8,
  RSHOULDER = 0x9,
  RELBOW = 0xA,
  RHAND = 0xB,
  RFINGERS = 0xC,
  HIPS = 0xD,
  LHIP = 0xE,
  LKNEE = 0xF,
  LFOOT = 0x10,
  LTOE = 0x11,
  RHIP = 0x12,
  RKNEE = 0x13,
  RFOOT = 0x14,
  RTOE = 0x15,
  JOINT = 0x16,
};

typedef char TEXTURE_PALS;
enum
{
  NO_PAL = 0x0,
  JEANS_PAL = 0x1,
  ARM_PAL = 0x2,
  CHEST_PAL = 0x3,
};

typedef char CDTYPE;
enum
{
  CDTYPE_NODISC = 0x0,
  CDTYPE_SHELLOPEN = 0x1,
  CDTYPE_DISCERROR = 0x2,
  CDTYPE_WRONGDISC = 0x3,
  CDTYPE_CORRECTDISC = 0x4,
};

typedef char CITYTYPE;
enum
{
  CITYTYPE_DAY = 0x0,
  CITYTYPE_NIGHT = 0x1,
  CITYTYPE_MULTI_DAY = 0x2,
  CITYTYPE_MULTI_NIGHT = 0x3,
};

union RigidBodyState
{
  int v[13];
  struct
  {
    int fposition[3];
    int orientation[4];
    int linearVelocity[3];
    int angularVelocity[3];
  } n;
};

struct VECTOR2
{
  int vx;
  int vz;
};

struct COP_ROUTE_ENTRY
{
  struct COP_ROUTE_ENTRY *next;
  struct COP_ROUTE_ENTRY *prev;
  int x;
  int z;
  ROUTE_SEARCH_NODE_PSX *offset;
  short value;
  char copied;
  char field_17;
  short direction;
  char flags;
  char inserted_node;
};

struct COP
{
  int id;
  int last_carx;
  int last_carz;
  int direction;
  int DistanceToPlayer;
  int current_node;
  int first_node;
  int num_route_entries;
  int desiredSteerAngle;
  int desiredSpeed;
  int speed;
  int recalcTimer;
  int stuckTimer;
  int lastRecoverStrategy;
  int recoveryTimer;
  int speedUpTimer;
  int totalDamage;
  int hiddenTimer;
  int targetPosX;
  int targetPosZ;
  int targetX;
  int targetZ;
  COP_ROUTE_ENTRY route_entries[64];
  COP_ROUTE_ENTRY *route;
  VECTOR location;
  VECTOR targetHistory[2];
  int active;
  int routeInMemory;
  int justPinged;
  int dying;
  int field_79c;
  int close_pursuit;
  CAR_DATA *pCarData;
};

struct ROUTE_SEARCH_NODE_PSX
{
  unsigned short cost;
  unsigned char heapIndex;
  unsigned char roadInfo;
};

typedef int LONGVECTOR[4];

struct WHEEL
{
  char susCompression;
  char locked;
  char onGrass;
  unsigned char surface;
};

struct CAR_DATA
{
  char id;
  char field_01;
  char model;
  char phys;
  MATRIX where;
  RigidBodyState st;
  LONGVECTOR acc;
  LONGVECTOR aacc;
  WHEEL wheel[4];
  VECTOR shadowPoints[4];
  VECTOR location;
  VECTOR velocity;
  SVECTOR rotation;
  int thrust;
  int wheel_angle;
  int direction;
  int handbrake;
  int wheelspin;
  int wheel_speed;
  int speed;
  int front_vel;
  int rear_vel;
  int damage[6];
  short mayBeColliding;
  char fourWheelDrive;
  char needsDenting;
  char life;
  char coplife;
  char life2;
  char field_133;
  int field_134;
  int field_138;
  int field_13C;
  int field_140;
  int field_144;
  int field_148;
  int field_14C;
  int field_150;
  int field_154;
  int field_158;
  int field_15C;
  int field_160;
  int field_164;
  int field_168;
  int field_16C;
  int field_170;
  int field_174;
  int field_178;
  short totalDamage;
  char autobrake;
  char analog_steer;
  short revs;
  short revsvol;
  char gear;
  char changingGear;
  char field_186;
  char field_187;
  int last_pad;
};

struct LEAD_CAR
{
  char dstate;
  char ctt;
  short targetDir;
  int targetX;
  int targetZ;
  int currentRoad;
  int lastRoad;
  int nextJunction;
  int nextTurn;
  int nextExit;
  int stuckCount;
  int panicCount;
  int recoverTime;
  int roadPosition;
  int roadForward;
  int boringness;
  int avoid;
  int lastTarget;
  int offRoad;
  int width;
  int d;
  int base_Normal;
  int base_Angle;
  int base_Dir;
  int outsideSpoolRegion;
  int direction;
  int lastDirection;
  char takeDamage;
};

struct RVECTOR
{
  SVECTOR v;
  unsigned char uv[2];
  unsigned short pad;
  CVECTOR c;
  DVECTOR sxy;
  unsigned int sz;
};

struct CRVECTOR3
{
  RVECTOR r01;
  RVECTOR r12;
  RVECTOR r20;
  RVECTOR *r0;
  RVECTOR *r1;
  RVECTOR *r2;
  unsigned int *rtn;
};

struct CRVECTOR4
{
  RVECTOR r01;
  RVECTOR r02;
  RVECTOR r31;
  RVECTOR r32;
  RVECTOR rc;
  RVECTOR *r0;
  RVECTOR *r1;
  RVECTOR *r2;
  RVECTOR *r3;
  unsigned int *rtn;
};

struct SndVolume2
{
  short left;
  short right;
};

struct VECTOR_NOPAD
{
  int vx;
  int vy;
  int vz;
};

struct SVECTOR_NOPAD
{
  short vx;
  short vy;
  short vz;
};

struct BOX
{
  float xmin;
  float ymin;
  float zmin;
  float xmax;
  float ymax;
  float zmax;
};

struct BSPHERE
{
  VECTOR bounding_sphere_mid;
  float bounding_sphere;
};

struct RGB
{
  unsigned char r;
  unsigned char g;
  unsigned char b;
  unsigned char pad;
};

struct UV_INFO
{
  unsigned char u;
  unsigned char v;
};

struct XYPAIR
{
  int x;
  int y;
};

struct SXYPAIR
{
  short x;
  short y;
};

struct GAP_INFO
{
  DVECTOR offset;
  char clear;
};

struct PSXBUTTON
{
  short x;
  short y;
  short w;
  short h;
  unsigned char l;
  unsigned char r;
  unsigned char u;
  unsigned char d;
  int userDrawFunctionNum;
  short s_x;
  short s_y;
  int action;
  int var;
  char Name[32];
};

struct PADRECORD
{
  unsigned char pad;
  char analogue;
  unsigned char run;
};

struct ARC_ENTRY
{
  short offset;
  short length;
};

struct USVECTOR_NOPAD
{
  unsigned short vx;
  unsigned short vy;
  unsigned short vz;
};

struct DRIVER2_STRAIGHT
{
  int Midx;
  int Midz;
  unsigned short length;
  short bing;
  short angle;
  short ConnectIdx[4];
  char NumLanes;
  char LaneDirs;
  char AILanes;
  char packing;
};

struct OLD_DRIVER2_JUNCTION
{
  int Midx;
  int Midz;
  short length;
  short width;
  short angle;
  short ExitIdx[4];
  unsigned short flags;
};

struct DRIVER2_JUNCTION
{
  short ExitIdx[4];
  unsigned int flags;
};

struct DRIVER2_CURVE
{
  int Midx;
  int Midz;
  short start;
  short end;
  short ConnectIdx[4];
  short gradient;
  short height;
  char NumLanes;
  char LaneDirs;
  char inside;
  char AILanes;
};

struct _sdPlane
{
  short surface;
  short a;
  short b;
  short c;
  int d;
};

struct _sdNode
{
  int angle : 11;
  int dist : 12;
  int offset : 8;
  int node : 1;
};

struct OrientedBox
{
  VECTOR_NOPAD location;
  SVECTOR_NOPAD radii[3];
  short length[3];
};

struct _HANDLING_DATA
{
  MATRIX where;
  MATRIX drawCarMat;
  LONGVECTOR acc;
  LONGVECTOR aacc;
  int wheel_speed;
  int speed;
  int direction;
  char gear;
  char changingGear;
  char mayBeColliding;
  char autoBrake;
  WHEEL wheel[4];
  short revs;
  VECTOR shadowPoints[4];
  int front_vel;
  int rear_vel;
  OrientedBox oBox;
};

struct _APPEARANCE_DATA
{
  SXYPAIR light_trails[4][4];
  CAR_COSMETICS *carCos;
  short old_clock[4];
  char life;
  char coplife;
  short qy;
  short qw;
  char life2;
  char model;
  char palette;
  char needsDenting;
  short damage[6];
};

struct CIV_STATE
{
  unsigned char id;
  unsigned char ctrlState;
  char wrecked;
  char driving;
  char trafficLightPhaseId;
  char IsCopCar;
  char ping_slot;
  char parked;
  char turning;
  char laneOffset;
  char pingOutTimer;
  char parkedTimer;
  char hornTimer;
  char field_0d;
  short field_0e;
  char model;
  char palette;
  short pathFlags;
  char field_14;
  char field_15;
  char field_16;
  char stateFlags;
  int distAhead;
  int distAlongSegment;
  int currentJunction;
  int currentNode;
  int currentRoad;
  int targetRoad;
  int targetNode;
  int turnDir;
  int speed;
  int maxSpeed;
  int targetX;
  int targetZ;
  int currentX;
  int currentZ;
};

typedef CAR_DATA _CAR_DATA;

struct _COP_DATA
{
  int speed;
  int power;
  int min;
  int max;
};

struct LEAD_PARAMETERS
{
  int tEnd;
  int tAvelLimit;
  int tDist;
  int tDistMul;
  int tWidth;
  int tWidthMul;
  int tWidth80;
  int tWidth80Mul;
  int hEnd;
  int dEnd;
  int hDist;
  int hDistMul;
  int hWidth;
  int hWidthMul;
  int hWidth80;
  int hWidth80Mul;
};

struct _EVENT
{
  VECTOR position;
  short rotation;
  short timer;
  int *data;
  int *node;
  short flags;
  short radius;
  int model;
  _EVENT *next;
};

struct MAPPING
{
  unsigned short button_lookup[16];
  unsigned short swap_analog;
  unsigned short reserved1;
};

struct SAVED_PLAYER_POS
{
  unsigned short type;
  short direction;
  int vx;
  int vy;
  int vz;
  unsigned int felony;
  unsigned short totaldamage;
  short damage[6];
};

struct SAVED_CAR_POS
{
  char active;
  unsigned char model;
  unsigned char palette;
  unsigned short totaldamage;
  unsigned short damage[6];
  short direction;
  int vx;
  int vy;
  int vz;
};

struct MISSION_DATA
{
  SAVED_PLAYER_POS PlayerPos;
  SAVED_CAR_POS CarPos[6];
};

struct SCORE_ENTRY
{
  int time;
  short items;
  char name[6];
};

struct SCORE_TABLES
{
  SCORE_ENTRY GetawayTable[4][2][5];
  SCORE_ENTRY GateRaceTable[4][2][5];
  SCORE_ENTRY CheckpointTable[4][2][5];
  SCORE_ENTRY TrailblazerTable[4][2][5];
  SCORE_ENTRY SurvivalTable[4][1][5];
};

struct ACTIVE_CHEATS
{
  unsigned char cheat1 : 1;
  unsigned char cheat2 : 1;
  unsigned char cheat3 : 1;
  unsigned char cheat4 : 1;
  unsigned char cheat5 : 1;
  unsigned char cheat6 : 1;
  unsigned char cheat7 : 1;
  unsigned char cheat8 : 1;
  unsigned char cheat9 : 1;
  unsigned char cheat10 : 1;
  unsigned char cheat11 : 1;
  unsigned char reserved1 : 5;
  unsigned char reserved2;
  unsigned char reserved3;
};

struct STREAM_SOURCE
{
  unsigned char type;
  unsigned char model;
  unsigned char palette;
  char controlType;
  unsigned short flags;
  unsigned short rotation;
  VECTOR_NOPAD position;
  int totaldamage;
  int damage[6];
};

struct MODEL
{
  unsigned short shape_flags;
  unsigned short flags2;
  short instance_number;
  unsigned char tri_verts;
  unsigned char zBias;
  short bounding_sphere;
  unsigned short num_point_normals;
  unsigned short num_vertices;
  unsigned short num_polys;
  int vertices;
  int poly_block;
  int normals;
  int point_normals;
  int collision_block;
};

struct UV
{
  unsigned char u0;
  unsigned char v0;
  unsigned char u1;
  unsigned char v1;
  unsigned char u2;
  unsigned char v2;
  unsigned char u3;
  unsigned char v3;
};

struct TEXTURE_DETAILS
{
  UV coords;
  unsigned short tpageid;
  unsigned short clutid;
  char texture_number;
  char texture_page;
};

struct CELL_OBJECT
{
  VECTOR_NOPAD pos;
  unsigned char pad;
  unsigned char yang;
  unsigned short type;
};

struct ANIMATED_OBJECT
{
  int internal_id;
  int model_num;
  char *name;
  char LitPoly;
};

struct SMASHABLE_OBJECT
{
  int modelIdx;
  char *name;
  int sound;
  int volume;
  int pitch;
};

struct GARAGE_DOOR
{
  CELL_OBJECT *cop;
  VECTOR_NOPAD old_pos;
  VECTOR_NOPAD pos;
  short rotation;
  char yang;
};

struct RGB16
{
  short r;
  short g;
  short b;
  short pad;
};

struct UnpaddedHackVector
{
  int vx;
  int vz;
  short vy;
};

struct UnpaddedCharVector
{
  char vx;
  char vy;
  char vz;
};

struct BVECTOR
{
  char vx;
  char vy;
  char vz;
  char pad;
};

struct ADJACENT_ROAD_INFO
{
  DVECTOR offset;
  GAP_INFO gap;
};

struct __188fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct FELONY_DELAY
{
  short current;
  short maximum;
};

struct FELONY_VALUE
{
  short placid;
  short angry;
};

struct DB
{
  char *primptr;
  OTTYPE *ot;
  char *primtab;
  int id;
  DRAWENV draw;
  DISPENV disp;
};

struct _TARGET
{
  int data[16];
};

struct MR_TIMER
{
  short x;
  short y;
  unsigned char flags;
  unsigned char min;
  unsigned char sec;
  unsigned char frac;
  int count;
};

struct PEDESTRIAN
{
  VECTOR position;
  int field_10;
  int field_14;
  SVECTOR dir;
  SVECTOR velocity;
  VECTOR target;
  PED_PART **parts;
  int flags;
  short head_rot;
  short index;
  short last_dir;
  short interest;
  unsigned char frame1;
  char field_49[3];
  unsigned char *motion;
  unsigned char speed;
  char doing_turn;
  char finished_turn;
  unsigned char seat_index;
  unsigned char wait;
  unsigned char pallet;
  unsigned char type;
  char field_57;
};

struct PED_PART
{
  unsigned char vertex0;
  unsigned char vertex1;
  unsigned char dimensions;
  unsigned char adj;
  MODEL **model;
  TEXTURE_DETAILS *texture;
  unsigned char texPal;
  unsigned char pad[3];
};

struct __skidinfo
{
  char chan;
  char sound;
};

struct __horninfo
{
  char on;
  char time;
  char request;
};

struct CYCLE_OBJECT
{
  char *name;
  short vx;
  short vy;
  short start1;
  short stop1;
  short speed1;
  short start2;
  short stop2;
  short speed2;
};

struct __127fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct CAR_POLY
{
  int vindices;
  int nindices;
  int clut_uv0;
  int tpage_uv1;
  int uv3_uv2;
  int originalindex;
};

struct COLOUR_BAND
{
  CVECTOR colour;
  int value;
  int flags;
};

struct _PERCENTAGE_BAR
{
  char *tag;
  short xpos;
  short ypos;
  short width;
  short height;
  unsigned short position;
  unsigned short max;
  COLOUR_BAND *pColourBand;
  int flags;
  int active;
};

struct COP_SIGHT_DATA
{
  short surroundViewDistance;
  short frontViewDistance;
  short frontViewAngle;
};

struct MAPTEX
{
  short u;
  short w;
  short v;
  short h;
};

struct OVERMAP
{
  int x_offset;
  int y_offset;
  int width;
  int height;
  unsigned char toptile;
  unsigned char dummy;
  int scale;
};

struct REPLAY_PARAMETER_BLOCK
{
  int RecordingEnd;
  VECTOR_NOPAD lead_car_start;
  short Lead_car_dir;
  unsigned char timeofday;
  unsigned char weather;
};

struct __133fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct REPLAY_SAVE_HEADER
{
  unsigned int magic;
  unsigned char GameLevel;
  unsigned char GameType;
  unsigned char reserved1;
  unsigned char NumReplayStreams;
  unsigned char NumPlayers;
  unsigned char RandomChase;
  unsigned char CutsceneEvent;
  unsigned char gCopDifficultyLevel;
  MISSION_DATA SavedData;
  ACTIVE_CHEATS ActiveCheats;
  int wantedCar[2];
  int MissionNumber;
  int HaveStoredData;
  int reserved2[6];
};

struct REPLAY_STREAM_HEADER
{
  STREAM_SOURCE SourceType;
  int Size;
  int Length;
};

struct REPLAY_STREAM
{
  STREAM_SOURCE SourceType;
  PADRECORD *InitialPadRecordBuffer;
  PADRECORD *PadRecordBuffer;
  PADRECORD *PadRecordBufferEnd;
  unsigned char playbackrun;
  int length;
};

struct _PING_PACKET
{
  unsigned short frame;
  char carId;
  char cookieCount;
};

struct __115fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct ROADBLOCK
{
  VECTOR position;
  ADJACENT_ROAD_INFO adjacentRoadInfo;
  short RoadToBlock;
  short AdjacentRoad;
  short RoadblockTimer;
  int copRespawnTime;
  char NumCarsNeededForRoad;
  char NumCarsNeededForAdjacentRoad;
  char NumCarsSavedForBlock;
  char DirectionToRoadblock;
  char status;
  char AI_Slot[13];
};

struct TestResult
{
  int depth;
  VECTOR location;
  VECTOR normal;
};

struct __130fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct BUILDING_BOX
{
  VECTOR pos;
  int xsize;
  int zsize;
  int theta;
  int height;
};

struct CDATA2D
{
  VECTOR x;
  VECTOR axis[2];
  VECTOR vel;
  int theta;
  int length[2];
  int dist[2];
  int limit[2];
  int avel;
};

struct CRET2D
{
  VECTOR hit;
  VECTOR surfNormal;
  int penetration;
  int neverfree;
};

struct __tunnelcoords
{
  VECTOR p1;
  VECTOR p2;
};

struct _ExOBJECT
{
  int time;
  int speed;
  int hscale;
  int rscale;
  ExplosionType type;
  VECTOR pos;
};

struct BOMB
{
  unsigned char flags;
  unsigned char active;
  short rot_speed;
  VECTOR position;
  VECTOR velocity;
};

struct COLLISION_PACKET
{
  short type;
  short xpos;
  short ypos;
  short zpos;
  short flags;
  short yang;
  short empty;
  short xsize;
  short ysize;
  short zsize;
};

struct _PLAYER
{
  int pos[4];
  int dir;
  VECTOR *spoolXZ;
  VECTOR cameraPos;
  int cameraDist;
  int maxCameraDist;
  int cameraAngle;
  int headPos;
  int headTarget;
  int viewChange;
  char dying;
  char upsideDown;
  char onGrass;
  char targetCarId;
  char cameraView;
  char headTimer;
  char playerType;
  char worldCentreCarId;
  char playerCarId;
  char cameraCarId;
  char padid;
  char car_is_sounding;
  int camera_vel[3];
  int snd_cam_ang;
  __skidinfo skidding;
  __skidinfo wheelnoise;
  __horninfo horn;
  int car_sound_timer;
  short revsvol;
  short idlevol;
  PEDESTRIAN *pPed;
  int crash_timer;
};

struct XZPAIR
{
  int x;
  int z;
};

struct CELL_DATA
{
  unsigned short num;
  unsigned short next;
};

struct PACKED_CELL_OBJECT
{
  USVECTOR_NOPAD pos;
  unsigned short value;
};

struct _CARD
{
  char Magic[2];
  char Type;
  char BlockEntry;
  char Title[64];
  char reserve[28];
  char Clut[32];
  char Icon[3][128];
};

struct TIMSTRUCT
{
  unsigned short clut;
  unsigned short tpage;
  unsigned short x;
  unsigned short y;
  unsigned short w;
  unsigned short h;
};

struct SLICEHEADER
{
  int size;
  char title[20];
  char iconRef[3];
  char used;
  short checksum;
  short pad;
};

struct BLOCKINFO
{
  unsigned int infoOK;
  int id;
  int size;
  int freeBytes;
  DIRENTRY dirEntry;
  _CARD header;
  TIMSTRUCT iconTim;
  unsigned int gremBlock;
  int sliceCount;
  int usedSlices;
  SLICEHEADER sliceHeader[16];
};

struct CARDINFO
{
  int usedBlocks;
  BLOCKINFO blockInfo[15];
  unsigned int dirOK;
  unsigned int infoOK;
};

struct MCSLOT
{
  CARDINFO m_cardInfo;
  int m_port;
  int m_card;
  int m_chan;
  char m_device[6];
  int m_blocksRead;
  int m_readFilePtr;
  int m_readBytes;
  int m_fromReadBytes;
  int m_toReadBytes;
  int m_writeFilePtr;
  int m_writeBytes;
  int m_fromWriteBytes;
  int m_toWriteBytes;
  int m_iconX;
  int m_iconY;
  int m_clutX;
  int m_clutY;
  unsigned int m_doCheckSum;
  short m_checkSumWork;
  short m_checkSum;
};

struct MPAD
{
  MCSLOT m_mcSlot0;
  MCSLOT m_mcSlot1;
  int m_mouseX;
  int m_mouseY;
  int m_scanPort;
  unsigned int m_cardChanged[2];
  unsigned int m_bControllerChanged;
  unsigned int m_bMouseTested;
  unsigned int m_bUsingMouse;
  unsigned int m_bUsingNegCon;
  unsigned int m_bControllerInserted;
  int m_nLastControllerType;
  char slotString[3];
  MCSLOT *m_slotObjPtrs[2];
  int m_slotObjPorts[2];
  int m_currSlotObj;
  int m_portStatus[8];
};

struct CELL_ITERATOR
{
  CELL_DATA *pcd;
  PACKED_CELL_OBJECT *ppco;
  struct
  {
    int x;
    int z;
  };
  int use_computed;
};

struct POLYFT4LIT
{
  unsigned char id;
  unsigned char texture_set;
  unsigned char texture_id;
  unsigned char spare;
  unsigned char v0;
  unsigned char v1;
  unsigned char v2;
  unsigned char v3;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO uv3;
  RGB color;
};

struct TEX_INFO
{
  char name[8];
  char tset;
  char u;
  char v;
  char w;
  char h;
};

struct __161fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct TEXTURE_LOOKUP
{
  TEX_INFO *Damage[6];
};

struct CAR_MODEL
{
  int numFT3;
  CAR_POLY *pFT3;
  int numFT4;
  CAR_POLY *pFT4;
  int numGT3;
  CAR_POLY *pGT3;
  int numGT4;
  CAR_POLY *pGT4;
  int numGT3ref;
  CAR_POLY *pGT3ref;
  int numGT4ref;
  CAR_POLY *pGT4ref;
  int numF3;
  CAR_POLY *pF3;
  SVECTOR *vlist;
};

struct plotCarGlobals
{
  unsigned char *primptr;
  int *ot;
  unsigned int intensity;
  unsigned short *pciv_clut;
  unsigned int ShineyTPageASL16;
  unsigned int ShineyClutASL16;
  unsigned char *damageLevel;
  unsigned char *shineyTable;
  int ghost;
};

struct _EXTRA_CIV_DATA
{
  int surfInd;
  int distAlongSegment;
  short angle;
  unsigned short ctrlState;
  int thrustState;
  unsigned char palette;
  unsigned char controlFlags;
};

struct __234fake
{
  int NumPingedIn;
  int OffRoad;
  int NotDrivable;
  int TooShortStr;
  int NearEndStr;
  int TooShortCrv;
  int NearEndCrv;
  int TooCloseNuddaCar;
  int TooClosePlayer;
  int InvalidRegion;
};

struct __137fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct COP_DATA
{
  int autoMaxPowerScaleLimit;
  int autoDesiredSpeedScaleLimit;
  int autoRespawnScaleLimit;
  int autoBatterPlayerTrigger;
  int immortal;
  int roadblockTrigger;
  int cutOffPowerScale;
  int cutOffDistance;
  short trigger[5];
};

struct FELONY_DATA
{
  FELONY_DELAY occurrenceDelay[11];
  FELONY_DELAY reoccurrenceDelay[11];
  FELONY_VALUE value[11];
  int pursuitFelonyScale;
};

struct iVectNT
{
  int n;
  int t;
};

struct __141fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct PLAYBACKCAMERA
{
  VECTOR_NOPAD position;
  SVECTOR angle;
  int FrameCnt;
  short CameraPosvy;
  short gCameraDistance;
  short gCameraMaxDistance;
  short gCameraAngle;
  unsigned char cameraview;
  unsigned char next;
  unsigned char prev;
  unsigned char idx;
};

struct CUTSCENE_BUFFER
{
  int numResident;
  unsigned char residentCutscenes[4];
  char *residentPointers[4];
  char *currentPointer;
  int bytesFree;
  char buffer[8192];
};

struct CUTSCENE_INFO
{
  unsigned short offset;
  unsigned short size;
};

struct CUTSCENE_HEADER
{
  int maxsize;
  CUTSCENE_INFO data[15];
};

struct POLYFT4
{
  unsigned char id;
  unsigned char texture_set;
  unsigned char texture_id;
  unsigned char spare;
  unsigned char v0;
  unsigned char v1;
  unsigned char v2;
  unsigned char v3;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO uv3;
  RGB color;
};

struct TPAN
{
  unsigned char texture_page;
  unsigned char texture_number;
};

struct __144fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct SMOKE
{
  VECTOR position;
  VECTOR drift;
  SVECTOR drift_change;
  VECTOR final_tail_pos;
  short start_w;
  short final_w;
  short transparency;
  short t_step;
  int step;
  char life;
  char halflife;
  int flags;
  short num;
};

struct DEBRIS
{
  VECTOR position;
  SVECTOR direction;
  unsigned short life;
  unsigned short flags;
  unsigned short num;
  unsigned short pos;
  RGB rgb;
  char step;
  char type;
};

struct LEAF
{
  VECTOR position;
  SVECTOR direction;
  unsigned short life;
  unsigned short flags;
  unsigned short num;
  unsigned short pos;
  RGB rgb;
  char step;
  char type;
  short sin_index1;
  short sin_index2;
  char sin_addition1;
  char sin_addition2;
};

struct DAMAGED_LAMP
{
  CELL_OBJECT *cop;
  char damage;
};

struct DAMAGED_OBJECT
{
  struct CELL_OBJECT *cop;
  unsigned char damage;
  char pad[3];
  int rot_speed;
  SVECTOR velocity;
  int vx;
};

struct TRI_POINT
{
  BVECTOR v0;
  BVECTOR v1;
  BVECTOR v2;
};

struct TRI_POINT_LONG
{
  VECTOR_NOPAD v0;
  VECTOR_NOPAD v1;
  VECTOR_NOPAD v2;
};

struct RAIN_TYPE
{
  VECTOR_NOPAD position;
  SVECTOR oldposition;
};

struct LAMP_STREAK
{
  SXYPAIR light_trails[4];
  int id;
  short clock;
  char set;
};

struct CIV_ROUTE_DATA
{
  int distAhead;
  int distAlongSegment;
  short type;
  short height;
  short junction;
  short road;
  short flags;
  char field_12;
  short field_14;
  short field_16;
};

struct DENTUVS
{
  char u3;
};

struct HUBCAP
{
  int Present[4];
  VECTOR Offset[4];
  MATRIX Orientation;
  MATRIX LocalOrientation;
  VECTOR Position;
  VECTOR Direction;
  float Height;
  int Duration;
};

struct REPLAY_ICON
{
  short x;
  short y;
  TEXTURE_DETAILS *texture;
  char *TextPtr;
  short tx;
  short ty;
};

struct MVERTEX
{
  short vx;
  short vy;
  short vz;
  unsigned short uv;
};

struct _pct
{
  union
  {
    MATRIX matrix;
    unsigned int ot_save[4];
    struct
    {
      unsigned int ot_first;
      unsigned int polys;
      int rot;
      unsigned int colour;
      SVECTOR pos;
      int sz[2];
    } tile;
  };
  union
  {
    struct
    {
      unsigned int pad20;
      unsigned int planeColours[8];
    };
    void (*tiles_poly_mode[6])();
  };
  int subdiv;
  int scribble[14];
  void (*tile_poly[12])();
  union
  {
    struct
    {
      char pad_b0[192];
      CELL_OBJECT *found[32];
    };
    struct
    {
      unsigned short mesh_uv[25];
      unsigned short pad;
      MVERTEX mesh[25];
      unsigned int *ot;
      unsigned int subdiv_edges[8];
      int clip[7];
      unsigned int *ot_entry;
    };
  };
  unsigned int colours[4];
  CELL_OBJECT *tiles[128];
};

struct MATRIX2
{
  short m[3][3];
  short computed;
  char null[12];
};

struct Spool
{
  unsigned short offset;
  unsigned char connected_areas[2];
  unsigned char pvs_size;
  unsigned char cell_data_size[3];
  unsigned char super_region;
  unsigned char num_connected_areas;
  unsigned char roadm_size;
  unsigned char roadh_size;
};

struct PL_POLYFT4
{
  unsigned char id;
  unsigned char texture_set;
  unsigned char texture_id;
  unsigned char th;
  unsigned char v0;
  unsigned char v1;
  unsigned char v2;
  unsigned char v3;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO uv3;
};

struct __147fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct VERTEX
{
  DVECTOR coord;
  UV_INFO uv_coord;
  unsigned char pad[2];
};

struct TRAILBLAZER_DATA
{
  int x;
  int z;
  short y;
  short rot;
};

struct SMASHED_CONE
{
  char cone;
  unsigned char active : 7;
  unsigned char side : 1;
  short rot_speed;
  VECTOR velocity;
};

struct POLYCOORD
{
  short x;
  short y;
  short u;
  short v;
  short w;
  short h;
};

struct FixedEvent
{
  VECTOR position;
  short rotation;
  short active;
  unsigned short initialRotation;
  unsigned short finalRotation;
  unsigned short minSpeed;
  unsigned short maxSpeed;
  short flags;
  short radius;
  int model;
  _EVENT *next;
  char *modelName;
};

struct EventGlobal
{
  int camera;
  int draw;
  _EVENT **track;
  _EVENT *cameraEvent;
};

struct __185fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct MissionTrain
{
  _EVENT *engine;
  int *node;
  int cornerSpeed;
  int initialStraightSpeed;
  int finalStraightSpeed;
  int start;
  int startDir;
};

struct Foam
{
  MODEL *model;
  int rotate;
};

struct EventCarriage
{
  short rotation;
  short vel;
};

struct MultiCar
{
  _EVENT *event;
  int count;
};

struct Helicopter
{
  int speed;
  short pitch;
  short dp;
  short roll;
  short dr;
  int lastX;
  int lastZ;
  TEXTURE_DETAILS rotorTexture;
  short rotorrot;
  short rotorvel;
  int cleanModel;
  int deadModel;
};

struct Detonator
{
  int timer;
  int count;
};

struct CameraDelay
{
  int delay;
  int type;
};

struct EventCamera
{
  VECTOR position;
  short yAng;
  MATRIX matrix;
  int rotate;
};

struct MULTICAR_DATA
{
  int x;
  int z;
  unsigned char palette;
  unsigned char model;
  short rot;
};

struct RENDER_ARG
{
  unsigned char render;
  unsigned char credits;
  unsigned short recap;
};

struct RENDER_ARGS
{
  unsigned char nRenders;
  unsigned char subtitle;
  char screenx;
  char screeny;
  RENDER_ARG Args[4];
};

struct __envsound
{
  unsigned char type;
  unsigned char flags;
  VECTOR pos;
  VECTOR pos2;
  int bank;
  int sample;
  int vol;
};

struct __envsoundtags
{
  int frame_cnt;
  int func_cnt;
  int num_envsnds;
  int envsnd_cnt;
};

struct __envsoundinfo
{
  VECTOR eff_pos[4];
  VECTOR cam_pos;
  float g[4];
  int this[4];
  int playing_sound[4];
  int chan[4];
  unsigned int flags;
};

struct SPEECH_QUEUE
{
  int count;
  int slot[7];
};

struct __othercarsound
{
  int car;
  int chan;
  char in_use;
  char stopped;
  char idle;
};

struct __tunnelinfo
{
  char num_tunnels;
  char tunnel_cnt;
  __tunnelcoords coords[29];
};

struct __bitfield64
{
  int h;
  int l;
};

struct GEAR_DESC
{
  int lowidl_ws;
  int low_ws;
  int hi_ws;
  int ratio_ac;
  int ratio_id;
};

struct PSXSCREEN
{
  char index;
  unsigned char numButtons;
  char userFunctionNum;
  PSXBUTTON buttons[8];
};

struct MISSION_STEP
{
  short start;
  short end;
};

struct BOUND_BOX
{
  int x0;
  int y0;
  int z0;
  int x1;
  int y1;
  int z1;
};

struct _HANDLING_TYPE
{
  char frictionScaleRatio;
  char aggressiveBraking;
  char fourWheelDrive;
  char autoBrakeOn;
};

struct CHEATS
{
  int RearWheelSteer;
  int MiniCars;
  int Stilts;
  int LowGravity;
  int Australia;
  int MagicMirror;
};

struct __125fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct BOXINFO
{
  VECTOR vel;
  VECTOR pos;
  int sf;
  int xs;
  int zs;
  int w;
  int h;
  int zb;
  int ypos;
};

struct MAP_DATA
{
  _CAR_DATA *cp;
  VECTOR *base;
  VECTOR *pos;
  VECTOR *vel;
  VECTOR *size;
  int intention;
  int *map;
  int *local;
};

struct GAME_SAVE_HEADER
{
  unsigned int magic;
  unsigned char gMissionLadderPos;
  unsigned char pad1;
  unsigned char pad2;
  unsigned char pad3;
  MISSION_DATA SavedData;
  int reserved[8];
};

struct CONFIG_SAVE_HEADER
{
  unsigned int magic;
  int gMasterVolume;
  int gMusicVolume;
  int gSoundMode;
  int gVibration;
  int gCopDifficultyLevel;
  int gFurthestMission;
  MAPPING PadMapping[2];
  SCORE_TABLES ScoreTables;
  int PALAdjustX;
  int PALAdjustY;
  int NTSCAdjustX;
  int NTSCAdjustY;
  int gSubtitles;
  ACTIVE_CHEATS AvailableCheats;
  int reserved[6];
};

struct OUT_CELL_FILE_HEADER
{
  int cells_across;
  int cells_down;
  int cell_size;
  int num_regions;
  int region_size;
  int num_cell_objects;
  int num_cell_data;
  int ambient_light_level;
  VECTOR_NOPAD light_source;
};

struct AREA_LOAD_INFO
{
  int xoffset;
  int zoffset;
};

struct __140fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct ROAD_MAP_LUMP_DATA
{
  int width;
  int height;
  int unitXMid;
  int unitZMid;
};

struct __io
{
  char in;
  char out;
};

struct __xa_request
{
  short delay;
  char bank;
  char track;
  char mission;
  char cutscene;
};

struct _MISSION
{
  int id;
  int size;
  int city;
  int time;
  int weather;
  XYPAIR playerStartPosition;
  int playerStartRotation;
  int type;
  short timer;
  short timerFlags;
  int strings;
  _COP_DATA cops;
  int msgCarWrecked;
  int msgOutOfTime;
  int msgComplete;
  int region;
  int route;
  int msgDrowned;
  int playerCarModel;
  int playerCarColour;
  int maxDamage;
  int residentModels[5];
  int nCutscenes;
  int title;
  int msgPoliceCar;
  int msgDoorsLocked;
};

struct _ROUTE_INFO
{
  int nJunctions;
  char data[1000][4];
  LEAD_PARAMETERS parameters;
};

struct MR_MISSION
{
  int active;
  int gameover_delay;
  PAUSEMODE gameover_mode;
  short message_timer[2];
  short message_priority[2];
  char *message_string[2];
  MR_TIMER timer[2];
  _TARGET *CarTarget;
  _TARGET *ChaseTarget;
  int PhantomCarId;
  int ChaseHitDelay;
  char *StealMessage;
};

struct STOPCOPS
{
  VECTOR_NOPAD pos;
  int radius;
};

struct MR_THREAD
{
  unsigned char active;
  unsigned char player;
  unsigned int *initial_sp;
  unsigned int *pc;
  unsigned int *sp;
};

struct POLYFT3
{
  unsigned char id;
  unsigned char texture_set;
  unsigned char texture_id;
  unsigned char spare;
  unsigned char v0;
  unsigned char v1;
  unsigned char v2;
  unsigned char pad;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO pad2;
  RGB color;
};

struct BONE
{
  LIMBS id;
  BONE *pParent;
  char numChildren;
  BONE *pChildren[3];
  SVECTOR_NOPAD *pvOrigPos;
  SVECTOR *pvRotation;
  VECTOR vOffset;
  VECTOR vCurrPos;
  MODEL **pModel;
};

struct PED_DATA
{
  char cWidth;
  unsigned char cAdj;
  TEXTURE_DETAILS *ptd;
  TEXTURE_PALS texPal;
};

struct tRay
{
  int org[4];
  int dir[4];
};

struct tRange
{
  int lower;
  int upper;
};

struct tAABB
{
  tRange slab[3];
};

#ifdef PSX /* PsyCross declares it in libpad.h */
struct PADRAW
{
  unsigned char status;
  unsigned char id;
  unsigned char buttons[2];
  unsigned char analog[4];
};
#endif

struct DUPLICATION
{
  char *buffer;
  int size;
};

struct tNode
{
  int vx;
  int vy;
  int vz;
  unsigned short dist;
  unsigned short ptoey;
};

struct __237fake
{
  short dx;
  short dz;
};

struct __238fake
{
  short dx;
  short dz;
};

struct __167fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct PLAYER_SCORE
{
  int time;
  int P2time;
  short items;
  short P2items;
  char name[6];
};

struct SEATED_PEDESTRIANS
{
  int x;
  int z;
  short rotation;
  char index;
  char pad;
};

struct CAR_COLLISION_BOX
{
  int min_x;
  int max_x;
  int min_z;
  int max_z;
};

struct PEDESTRIAN_ROADS
{
  short pos;
  short north;
  short south;
  short east;
  short west;
};

struct OUT_FONTINFO
{
  unsigned char x;
  unsigned char y;
  char offx;
  char offy;
  unsigned char width;
  unsigned char height;
  unsigned short pad;
};

struct FONT_DIGIT
{
  unsigned char xOffset;
  unsigned char width;
};

struct TEXINF
{
  unsigned short id;
  unsigned short nameoffset;
  unsigned char x;
  unsigned char y;
  unsigned char width;
  unsigned char height;
};

struct SHADOWHDR
{
  unsigned int num_common_verts;
  unsigned short num_verts_total;
  unsigned short num_polys_total;
  unsigned short vert_offsets[4];
  unsigned short nverts[4];
  unsigned short npolys[4];
  unsigned int *poly_block[4];
  SVECTOR *vertices;
};

struct TYRE_TRACK
{
  char type;
  char shade;
  char shade_type;
  char surface;
  VECTOR_NOPAD p1;
  VECTOR_NOPAD p2;
  VECTOR_NOPAD p3;
  VECTOR_NOPAD p4;
};

struct S_XYZ
{
  short x;
  short y;
  short z;
};

struct FLAREREC
{
  RGB16 transparency;
  char size;
  short gapmod;
};

struct __LSBDinfo
{
  int addr;
  int memtop;
  int count[7];
  int bnktop[7];
  int append;
};

struct CHANNEL_DATA
{
  SpuVoiceAttr attr;
  unsigned char loop;
  unsigned char locked;
  unsigned short time;
  int samplerate;
  int srcvolume;
  int volumeScale;
  unsigned short srcpitch;
  unsigned short dopplerScale;
  int cameradist;
  int lastcameradist;
  VECTOR *srcposition;
  VECTOR position;
  int *srcvelocity;
  int velocity[4];
};

struct SAMPLE_DATA
{
  unsigned int address;
  unsigned int length;
  unsigned int loop;
  unsigned int samplerate;
};

struct __154fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct __pauseinfo
{
  unsigned short pitch[16];
  unsigned short voll[16];
  unsigned short volr[16];
  unsigned short max;
  unsigned short lev;
};

struct SPOOLQ
{
  unsigned char type;
  unsigned char data;
  unsigned short nsectors;
  unsigned int sector;
  char *addr;
  void (*func)();
};

struct SPL_REGIONINFO
{
  unsigned short region_to_unpack;
  unsigned short target_barrel_region;
  int nsectors;
  char *cell_addr;
  char *roadm_addr;
};

struct AreaDataStr
{
  unsigned short gfx_offset;
  unsigned short model_offset;
  unsigned short music_offset;
  unsigned short ambient_offset;
  unsigned char model_size;
  unsigned char pad;
  unsigned char num_tpages;
  unsigned char ambient_size;
  unsigned char music_size;
  unsigned char music_samples_size;
  unsigned char music_id;
  unsigned char ambient_id;
};

struct __212fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct DRAW_MODE
{
  short x1;
  short y1;
  short x2;
  short y2;
  short width;
  short height;
  short framex;
  short framey;
};

struct TARGET_ARROW_MODEL
{
  SVECTOR *pVerts;
  char *pTris;
  char numTris;
};

struct TP
{
  unsigned int flags;
  unsigned int offset;
};

struct CAR_LOCALS
{
  int field_00[4];
  int field_04;
  int where[3];
  LONGVECTOR vel;
  LONGVECTOR acc;
  LONGVECTOR avel;
  LONGVECTOR aacc;
  int extraangulardamping;
};

struct XA_TRACK
{
  int start;
  int end;
};

struct __198fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct FE_CHARDATA
{
  unsigned char u;
  unsigned char v;
  unsigned char w;
  unsigned char h;
};

struct FE_FONT
{
  int NumFonts;
  FE_CHARDATA CharInfo[256];
};

struct SCREEN_LIMITS
{
  short minx;
  short miny;
  short maxx;
  short maxy;
};

struct BOTCH
{
  int missNum;
  char **name;
};

struct FILEFORMAT
{
  char blockSize;
  char asciiTitle[32];
  short kanjiTitle[32];
  char sonyProductCode[13];
  char blockType;
  short blockIconClut[16];
  int blockIconData[32];
  int sliceByteSize;
  int *sliceIconTimPtrs[16];
};

struct SLICE
{
  char title[20];
  char sliceIconRefs[3];
  char *sliceData;
};

struct MouseData
{
  unsigned short buttons;
  char xOffset;
  char yOffset;
};

struct NegconData
{
  unsigned short digitalButtons;
  char centralTwist;
  char buttonI;
  char buttonII;
  char topLeft;
};

struct AnalogjoyData
{
  unsigned short digitalButtons;
  unsigned char right_x;
  unsigned char right_y;
  unsigned char left_x;
  unsigned char left_y;
};

struct TapCtrllerData
{
  unsigned char transStatus;
  unsigned char dataFormat;
  union
  {
    unsigned short pad;
    NegconData negcon;
    MouseData mouse;
  } data;
};

struct MultiTapData
{
  TapCtrllerData ctrllers[4];
};

struct FONTTABSTRUCT
{
  TIMSTRUCT timStruct;
  short width;
  short height;
};

struct KANJILOOKUP
{
  short sjisCode;
  unsigned int used;
  TIMSTRUCT timStruct;
};

struct POINT
{
  int x;
  int y;
};

struct DISPMAN
{
  unsigned int m_displayingMessage;
  int m_language;
  char m_textBuffer[256];
  DR_AREA m_sliceClipArea;
  DR_AREA m_screenClipArea;
  RECT16 m_backRect[7];
  RECT16 m_srcRect[7];
  int s_screenMode;
  int dispWidth;
  int dispHeight;
  int dispXOffset;
  int dispYOffset;
  DRAWENV m_drawEnv;
  DISPENV m_dispEnv;
  DRAWENV m_oldDrawEnv;
  DISPENV m_oldDispEnv;
  int spriteCount;
  int polyCountFT4;
  int polyCountG3;
  int polyCountF4;
  int moveCount;
  int m_dirtyMouseX;
  int m_dirtyMouseY;
  unsigned short m_dirtyMouseBuffer[256];
  char m_kanjiTimBuffer[350];
  SPRT sprites[200];
  DR_TPAGE tpages[200];
  POLY_FT4 polysFT4[25];
  /* POLY_F4 polysF4[0]; zero-sized */
  POLY_G3 polysG3[20];
  DR_MOVE moves[2];
  int m_dispX;
  int m_dispY;
  int m_flashCount;
  int m_flash;
  unsigned int m_flashOn;
  unsigned int m_invalidArea[7];
  int m_addingBlock;
  int m_deletingBlock;
  FONTTABSTRUCT m_fontTable[3][76];
  KANJILOOKUP m_kanjiFontTable[256];
  TIMSTRUCT m_darkTimStruct;
  TIMSTRUCT m_pointerTimStruct;
  TIMSTRUCT m_lightTimStruct;
  TIMSTRUCT m_cardTimStruct;
  TIMSTRUCT m_buttonTimStructs[4];
  TIMSTRUCT m_arrowTimStruct[2];
  TIMSTRUCT m_sliceIconTimStructs[16];
  TIMSTRUCT m_createBlockTimStruct;
  MPAD *m_padPtr;
  int *m_backImagePtr;
  int m_updateQueue[7];
  int m_kanjiChars;
  int m_activeArea;
  int m_menuSelect;
  int m_blockSelect;
  int m_sliceSelect;
  int m_sliceMenuOffset;
  int m_sliceMenuRem;
  int m_sliceMenuInc;
  int m_activeFunction;
  int m_mainFunction;
  int m_maxKanji;
  unsigned int m_menuActive[4];
  char *m_menuText[4];
  char *m_infoText[3];
  char *m_titleText;
  char *m_blockNameText;
  char m_saveFilename[32];
  FILEFORMAT *m_fileFormatPtr;
};

struct ControllerPacket
{
  unsigned char transStatus;
  unsigned char dataFormat;
  union
  {
    unsigned short pad;
    MouseData mouse;
    NegconData negcon;
    AnalogjoyData joystick;
    MultiTapData tap;
  } data;
};

typedef _sdPlane sdPlane;

typedef _sdNode sdNode;

typedef _HANDLING_DATA HANDLING_DATA;

typedef _APPEARANCE_DATA APPEARANCE_DATA;

typedef _COP_DATA MS_COP_DATA;

typedef _EVENT EVENT;

typedef void (*SsMarkCallbackProc)();

typedef short SHORTVECTOR[4];

typedef int LONGQUATERNION[4];

typedef PADRAW *LPPADRAW;

typedef MAPPING *LPMAPPING;

typedef MPAD *LPPAD;

typedef _TARGET MS_TARGET;

typedef __skidinfo skidinfo;

typedef __horninfo horninfo;

typedef char schar;

typedef void envsoundfunc();

typedef MVERTEX SV5x5[5][5];

typedef PEDESTRIAN *LPPEDESTRIAN;

typedef SEATED_PEDESTRIANS *SEATEDPTR;

typedef PEDESTRIAN_ROADS *LPPEDESTRIAN_ROADS;

typedef _PERCENTAGE_BAR PERCENTAGE_BAR;

typedef _PERCENTAGE_BAR *LPPERCENTAGE_BAR;

typedef _PING_PACKET PING_PACKET;

typedef __tunnelcoords tunnelcoords;

typedef _ExOBJECT EXOBJECT;

typedef _PLAYER PLAYER;

typedef unsigned char DAMAGEZONEVERTS[5][6][50];

typedef unsigned char HDDAMAGEZONEPOLYS[5][6][70];

typedef char HDDAMAGELEVELS[5][255];

typedef _EXTRA_CIV_DATA EXTRA_CIV_DATA;

typedef _pct plotContext;

typedef unsigned int u32;

typedef __envsound envsound;

typedef __envsoundtags envsoundtags;

typedef __envsoundinfo envsoundinfo;

typedef __othercarsound othercarsound;

typedef __tunnelinfo tunnelinfo;

typedef __bitfield64 bitfield64;

typedef _HANDLING_TYPE HANDLING_TYPE;

typedef __io io;

typedef __xa_request xa_request;

typedef _MISSION MS_MISSION;

typedef _ROUTE_INFO MS_ROUTE_INFO;

typedef short int16;

typedef int int32;

typedef __LSBDinfo LSBDinfo;

typedef __pauseinfo pauseinfo;

typedef unsigned short PadData;

#pragma pack(push, 1)
struct XMFileHeader
{
  char id_text[17];
  char module_name[20];
  char reserved;
  char tracker_name[20];
  short version;
  int header_size;
  short song_length;
  short restart_position;
  short num_channels;
  short num_patterns;
  short num_instruments;
  short flags;
  short tempo;
  short bpm;
  char ptn_order_table[256];
};
#pragma pack(pop)

struct PAD
{
  unsigned char active;
  unsigned char type;
  unsigned char dualshock;
  unsigned char reserved1;
  unsigned short direct;
  unsigned short dirnew;
  char diranalog[4];
  unsigned short mapped;
  unsigned short mapnew;
  char mapanalog[4];
  MAPPING mappings;
  unsigned char alarmShakeCounter;
  unsigned char asd;
  unsigned char sdf;
  unsigned char dfg;
  unsigned char delay;
  unsigned char port;
  unsigned char state;
  unsigned char dsactive;
  unsigned char *shakeptr;
  unsigned char motors[2];
  unsigned char shake_type;
  unsigned char vibrate;
};

struct DMSVariable
{
  int type;
  void *data;
  char *default_str;
  int default_val;
};

struct ROUTE_DATA
{
  short type;
  short height;
  short objectAngle;
};

struct JENTRY
{
  short FromJunction;
  short ViaRoad;
  short JunctionFlags;
  short ExtraInfo;
};

struct JUNCTION
{
  short ID;
  char Type;
  char JWH;
  short LightTimer;
  char LightsNS;
  char LightsWE;
  JENTRY JunctionEntry[4];
  short x;
  short z;
};

struct ROAD
{
  short ID;
  short JunctionA;
  short JunctionB;
  char NumLanes;
  char LaneDirs;
  short Length;
  char Flags;
  char IsOneWay;
  short x;
  short z;
};

struct MISSION_LOOKUP
{
  short last;
  short end;
};

struct ROADBOUNDS
{
  int x1;
  int y1;
  int x2;
  int y2;
  char dir;
  char pad[3];
};

struct ROAD_LANE_INFO
{
  char lanes[4];
  SXYPAIR bounds[4];
};

typedef enum DMSCommandType
{
  DMS_COM_00 = 0x0,
  DMS_COM_MISSIONEND = 0x1,
  DMS_COM_SET = 0x2,
  DMS_COM_03 = 0x3,
  DMS_COM_PLAYSOUND = 0x4,
  DMS_COM_05 = 0x5,
  DMS_COM_06 = 0x6,
  DMS_COM_WAITFOROBJECTIVECOMPLETE = 0x7,
  DMS_COM_TIMEPLAYER = 0x8,
  DMS_COM_COUNTDOWN = 0x9,
  DMS_COM_STOPPLAYER = 0xA,
  DMS_COM_RELEASEPLAYER = 0xB,
  DMS_COM_INCREASE = 0xC,
  DMS_COM_13 = 0xD,
  DMS_COM_DECREASE = 0xE,
  DMS_COM_15 = 0xF,
  DMS_COM_ADD = 0x10,
  DMS_COM_SUB = 0x11,
  DMS_COM_18 = 0x12,
  DMS_COM_SETPLAYERPOSITION = 0x13,
  DMS_COM_SPAWNCOPS = 0x14,
  DMS_COM_21 = 0x15,
  DMS_COM_INFORMPLAYER = 0x16,
  DMS_COM_23 = 0x17,
  DMS_COM_WAIT = 0x18,
  DMS_COM_SETTARGET = 0x19,
  DMS_COM_ENABLETARGET = 0x1A,
  DMS_COM_DISABLETARGET = 0x1B,
  DMS_COM_STOPTIMER = 0x1C,
  DMS_COM_CONTINUETIMER = 0x1D,
  DMS_COM_RAINING = 0x1E,
  DMS_COM_NIGHT = 0x1F,
  DMS_COM_32 = 0x20,
  DMS_COM_PLAY3DSOUND = 0x21,
  DMS_COM_LOADMAP = 0x22,
  DMS_COM_MISSIONWINDOW = 0x23,
  DMS_COM_ENABLEWINDOW = 0x24,
  DMS_COM_DISABLEWINDOW = 0x25,
  DMS_COM_SETMAXIMUMCOPS = 0x26,
  DMS_COM_DUSK = 0x27,
  DMS_COM_DAWN = 0x28,
  DMS_COM_41 = 0x29,
  DMS_COM_42 = 0x2A,
  DMS_COM_43 = 0x2B,
  DMS_COM_44 = 0x2C,
  DMS_COM_45 = 0x2D,
  DMS_COM_46 = 0x2E,
  DMS_COM_47 = 0x2F,
  DMS_COM_48 = 0x30,
  DMS_COM_COPS_OFF = 0x31,
  DMS_COM_COPS_ON = 0x32,
  DMS_COM_51 = 0x33,
  DMS_COM_SETPLAYERYROTATION = 0x34,
  DMS_COM_FORCEFELONYRATING = 0x35,
  DMS_COM_ADDCIVCAR = 0x36,
  DMS_COM_ENABLEPLAYERDAMAGE = 0x37,
  DMS_COM_DISABLEPLAYERDAMAGE = 0x38,
  DMS_COM_57 = 0x39,
  DMS_COM_KILLTIMER = 0x3A,
  DMS_COM_ADDTOTIMER = 0x3B,
  DMS_COM_SUBFROMTIMER = 0x3C,
  DMS_COM_RANDOMCHASE = 0x3D,
  DMS_COM_62 = 0x3E,
  DMS_COM_CRATES = 0x3F,
  DMS_COM_PLAYERCARTYPE = 0x40,
  DMS_COM_PLAYERCARDAMAGE = 0x41,
  DMS_COM_SNOWING = 0x42,
  DMS_COM_SETLEADCARMODEL = 0x43,
  DMS_COM_68 = 0x44,
  DMS_COM_69 = 0x45,
  DMS_COM_70 = 0x46,
  DMS_COM_71 = 0x47,
  DMS_COM_72 = 0x48,
  DMS_COM_73 = 0x49,
  DMS_COM_74 = 0x4A,
  DMS_COM_75 = 0x4B,
  DMS_COM_76 = 0x4C,
  DMS_COM_77 = 0x4D,
  DMS_COM_78 = 0x4E,
  DMS_COM_79 = 0x4F,
  DMS_COM_80 = 0x50,
  DMS_COM_81 = 0x51,
  DMS_COM_82 = 0x52,
  DMS_COM_83 = 0x53,
  DMS_COM_FOGGY = 0x54,
  DMS_COM_85 = 0x55,
  DMS_COM_LOADTRAIL = 0x56,
  DMS_COM_87 = 0x57,
  DMS_COM_STOREPLAYER = 0x58,
  DMS_COM_RESTOREPLAYER = 0x59,
  DMS_COM_DISABLETARGETPULSE = 0x5A,
  DMS_COM_ENABLETARGETPULSE = 0x5B,
  DMS_COM_92 = 0x5C,
  DMS_COM_93 = 0x5D,
  DMS_COM_94 = 0x5E,
  DMS_COM_95 = 0x5F,
  DMS_COM_96 = 0x60,
  DMS_COM_97 = 0x61,
  DMS_COM_SETGARAGEDOOR = 0x62,
  DMS_COM_99 = 0x63,
  DMS_COM_100 = 0x64,
  DMS_COM_RECORDUPDATE = 0x65,
  DMS_COM_102 = 0x66,
  DMS_COM_SPEECH = 0x67,
  DMS_COM_104 = 0x68,
  DMS_COM_LABEL = 0x69,
  DMS_COM_GOTO = 0x6A,
  DMS_COM_LAPTIME = 0x6B,
  DMS_COM_FLYBY = 0x6C,
  DMS_COM_IFEQUAL = 0x6D,
  DMS_COM_SETTRAININGLESSON = 0x6E,
  DMS_COM_111 = 0x6F,
  DMS_COM_DOPPLERPOSITION = 0x70,
  DMS_COM_STORECAR = 0x71,
  DMS_COM_RECREATECAR = 0x72,
} DMSCommandType;

struct MCS_CAMERA
{
  int field_00;
  int field_04;
  int field_08;
  int field_0c;
  int field_10;
  int field_14;
  int field_18;
  int field_1c;
  int field_20;
  int field_24;
  int field_28;
  int field_2c;
  int field_30;
  char field_34;
  char field_35;
  char field_36;
  char field_37;
};

struct MCS_DATA
{
  MCS_CAMERA cameras[2];
  VECTOR *field_70;
  VECTOR field_74;
  int field_84;
  int field_88;
  int field_8c;
  int field_90;
  int field_94;
  int field_98;
  int field_9c;
  int field_a0;
  int field_a4;
  int field_a8;
  int field_ac;
  int field_b0;
  int field_b4;
  int field_b8;
  int field_bc;
  int field_c0;
  int field_c4;
  int field_c8;
  int field_cc;
  char field_d0;
};

struct BIRD
{
  VECTOR_NOPAD position;
  VECTOR_NOPAD direction;
  short life;
  short step;
};

struct POLYGT3
{
  u_char id;
  u_char texture_set;
  u_char texture_id;
  u_char spare;
  u_char v0;
  u_char v1;
  u_char v2;
  u_char pad;
  u_char n0;
  u_char n1;
  u_char n2;
  u_char pad2;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO pad3;
  RGB color;
};

struct POLYGT4
{
  u_char id;
  u_char texture_set;
  u_char texture_id;
  u_char spare;
  u_char v0;
  u_char v1;
  u_char v2;
  u_char v3;
  u_char n0;
  u_char n1;
  u_char n2;
  u_char n3;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO uv3;
  RGB color;
};

typedef u_short DECDCTTAB[34816];

struct RGBA
{
  char r;
  char g;
  char b;
  char a;
};

struct FE_TEXT
{
  short x;
  short y;
  unsigned char font;
  unsigned char justify;
  char field_6;
  char field_7;
  char *text;
  RGB color;
};

struct FE_POLY
{
  short x;
  short y;
  char *text;
  short flags;
  short field_0A;
  short field_0C;
  RGBA color;
  short otz;
};

struct FE_BUTTON
{
  void (*selfunc)(int flag);
  void (*unselfunc)(int flag);
  int (*choosefunc)();
  unsigned char l;
  unsigned char r;
  unsigned char u;
  unsigned char d;
};

struct FE_TEXTURE
{
  char name[16];
  unsigned short clutid;
  char pad[2];
  int x;
  int y;
  int w;
  int h;
};

struct FE_TPAGE
{
  int loaded;
  unsigned char vram_slot;
  char pad;
  unsigned short tpageid;
  int num_textures;
  FE_TEXTURE textures[10];
};

typedef enum GAME_TYPE
{
  GT_NEWGAME = 0x0,
  GT_UNK1 = 0x1,
  GT_CHEATS = 0x2,
  GT_TRAINING = 0x3,
  GT_UNK4 = 0x4,
  GT_MISSION = 0x5,
  GT_DEMO = 0x7,
  GT_RENDER = 0x8,
  GT_LOADEDREPLAY = 0x10,
  GT_TRAILBLAZER = 0x11,
  GT_CHECKPOINT = 0x12,
  GT_SURVIVAL = 0x13,
  GT_PURSUIT = 0x14,
  GT_GETAWAY = 0x15,
  GT_DIRTTRACK = 0x16,
  GT_TAKEARIDE = 0x17,
  GT_AFTERMISSION = 0x20,
} GAME_TYPE;

struct HISCORE_ENTRY
{
  char name[8];
  int score;
};

struct HISCORE_TABLE
{
  HISCORE_ENTRY entry[5];
};

struct HISCORE_TABLE_LAP
{
  HISCORE_ENTRY entry[5];
  HISCORE_ENTRY bestlap;
};

struct SAVE_DATA
{
  int numCitiesOpen;
  int mladder_index;
  int mladder_level;
  int mladder_flags;
  HISCORE_TABLE survival[4];
  HISCORE_TABLE trailblazer[8];
  HISCORE_TABLE checkpoint[8];
  HISCORE_TABLE_LAP dirttrack[4];
  int checksum;
};

typedef enum MLADDER_CMD_TYPE
{
  MLC_SETCITY = 0x0,
  MLC_ROOM = 0x1,
  MLC_MISSION = 0x2,
  MLC_RENDER = 0x3,
  MLC_TRIGGER = 0x4,
  MLC_IF = 0x5,
  MLC_IFOK = 0x6,
  MLC_JUMP = 0x7,
  MLC_RETRY = 0x8,
  MLC_QUITONFAIL = 0x9,
} MLADDER_CMD_TYPE;

struct MLADDER_CMD
{
  enum MLADDER_CMD_TYPE type;
  int data;
  int next_cmd;
  int else_cmd;
};

struct MLADDER_MESSAGE_PSX
{
  short type;
  short data;
  int command;
};

struct MLADDER_ROOM_PSX
{
  MLADDER_MESSAGE_PSX messages[4];
};

struct MLADDER_RENDER
{
  int mission;
  int render;
  int xa;
};

typedef enum PAUSEMODE_PSX
{
  PM_PAUSE = 0x0,
  PM_COMPLETE = 0x1,
  PM_GAMEOVER = 0x2,
} PAUSEMODE_PSX;

struct PAD_PSX
{
  unsigned char unk0[4];
  unsigned short mapped;
  unsigned short unk6;
  unsigned char analog;
  unsigned char type;
  unsigned char unkA;
  unsigned char dsactive;
  unsigned char motors[2];
  unsigned char unkE[2];
};

struct TestBoundBox
{
  int where[3][4];
  int trans[3];
  int bounds[4][4];
};

typedef unsigned char DENT_ZONE_VERTS[6][50];

typedef unsigned char DENT_ZONE_POLYS[6][70];

struct EVENT_NODE
{
  int x;
  int z;
};

struct PATH_EVENT
{
  EVENT_NODE *node;
  unsigned int flags;
  short speed;
  short maxSpeed;
  char *modelName;
  MODEL *model;
  VECTOR_NOPAD position;
  SVECTOR rotation;
  short modelIdx;
  unsigned char nodeIdx;
  char field_2b;
  short timer;
  short waitTime;
  short startY;
  short field_32;
  short turnSpeed;
  short field_36;
  int field_38;
};

typedef enum CAR_PAD
{
  CAR_PAD_FASTSTEER = 0x4,
  CAR_PAD_HORN = 0x8,
  CAR_PAD_HANDBRAKE = 0x10,
  CAR_PAD_WHEELSPIN = 0x20,
  CAR_PAD_ACCEL = 0x40,
  CAR_PAD_BRAKE = 0x80,
  CAR_PAD_RIGHT = 0x2000,
  CAR_PAD_LEFT = 0x8000,
} CAR_PAD;

struct PAUSE_TEXT
{
  short x;
  short y;
  unsigned char justify;
  unsigned char pad[3];
  char *text;
  unsigned char r;
  unsigned char g;
  unsigned char b;
  unsigned char a;
};

struct PAUSE_ITEM
{
  void (*selfunc)();
  void (*unselfunc)();
  int (*func)();
  unsigned char l;
  unsigned char r;
  unsigned char u;
  unsigned char d;
};

struct SPL_REGIONINFO_D1
{
  unsigned short region_to_unpack;
  unsigned short target_barrel_region;
  int nsectors;
  char *cell_addr;
  char *roadm_addr;
  char *roadi_addr;
};

struct MISSION_SOUND_PSX
{
  int *position;
  short delay;
  short volume;
  short pitch;
  unsigned char flags;
  unsigned char sample;
  unsigned char bank;
  unsigned char pad[3];
};

struct MISSION_TARGET_PSX
{
  int radius;
  int outer_radius;
  int timeout;
  int flags;
  VECTOR *position;
  short field_14;
  short pad_16;
  int *field_18;
  int arrow_height;
  int offset[3];
};

struct SAVED_PLAYER_POS_PSX
{
  int vx;
  int vy;
  int vz;
  int direction;
  int felony;
  int dawn_count;
  int timer;
  short damage[6];
  short totaldamage;
  short pad;
};

struct SAVED_CAR_POS_PSX
{
  int vx;
  int vy;
  int vz;
  int direction;
  short damage[6];
  short totaldamage;
  unsigned char model;
  unsigned char palette;
};

struct MISSION_TEXT_PSX
{
  short x;
  short y;
  char *text;
  int type;
  int *value;
};

struct MISSION_PSX
{
  int *labels[5];
  MISSION_SOUND_PSX sounds[3];
  int speech_timer;
  int speech_delay;
  int speech_delay_range;
  int *speech_list;
  int speech_flags;
  SAVED_PLAYER_POS_PSX end_data;
  SAVED_PLAYER_POS_PSX start_data;
  SAVED_CAR_POS_PSX saved_car;
  int count;
  int total;
  int lap_start;
  int last_lap;
  int num_laps;
  int lap_count;
  int record_time;
  int best_lap;
  int record_lap;
  int record_count;
  CAR_DATA *targetCar;
  int *sfx_position;
  int id;
  int objective;
  int field_108;
  int failed_reason;
  int gameover_delay;
  int inform_count;
  int wait_count;
  int flags;
  int window;
  char *message;
  char *status_text;
  int player_rotation;
  MISSION_TARGET_PSX targets[6];
  VECTOR target_positions[6];
  int num_targets;
  int timer_flags;
  int timer;
  int player_position[4];
  int *script_end;
  int *script;
  int show_all_targets;
  int maxSpeedEnable;
  int max_speed;
  int field_2C8;
  int target_timeout;
  int target_mode;
  int multiple_commands;
  int targetCarId;
  short scare_meter;
  char use_start_position;
  char do_fogging;
  char restore_player;
  unsigned char bonus_seconds;
  unsigned char bonus_timer;
  unsigned char ChaseHitDelay;
  unsigned char active;
  unsigned char pad[3];
};

struct MODEL_PLOT
{
  char pad00[24];
  MODEL *model;
  short *depth_ptr;
  char pad20[24];
  unsigned char *lighting;
  unsigned char *poly;
  int pad40;
  DVECTOR verts[127];
  short depth[128];
  int pad340;
  MATRIX light_matrix;
};

struct PED_PLOT
{
  char pad00[16];
  DVECTOR screen[32];
  SVECTOR bones[48];
  int depth[32];
};

struct SHINY_PLOT
{
  DVECTOR verts[4];
  char pad10[48];
  unsigned short uv[4][2];
  char pad48[24];
  int u_offset;
  int v_offset;
};

typedef void (*MOTEL_POLYFUNC)(unsigned char *poly);

struct MOTEL_VERTEX
{
  short vx;
  short vy;
  short vz;
  unsigned char u;
  unsigned char v;
};

struct MOTEL_PLOT
{
  MOTEL_POLYFUNC polyfunc[4];
  unsigned char polyidx[4];
  unsigned char edgeidx[12];
  unsigned char subquad[4];
  signed char subquadidx[28];
  int pad40;
  MOTEL_VERTEX verts[64];
  DVECTOR sxy[4];
  unsigned char pad254[16];
  unsigned int sz[4];
  unsigned char pad274[396];
};

struct MESH_PLOT
{
  union
  {
    unsigned int ot_save[4];
    char pad00[92];
  };
  DVECTOR screen[25];
  unsigned char uv[25][2];
  short depth[25];
  DVECTOR clip_quad[4];
  unsigned char clip_uv[4][2];
  char pad13c[180];
  unsigned int clip_colour;
  unsigned int clip_colour2;
};

union SCRATCHPAD
{
  _pct plot;
  MODEL_PLOT model;
  PED_PLOT ped;
  SHINY_PLOT shiny;
  unsigned char raw[1024];
  MOTEL_PLOT motel;
  MESH_PLOT mesh;
};

struct INTERVIEW_TASK_PSX
{
  unsigned char count;
  unsigned char score;
  unsigned char zones[13];
};

struct GHOST_TRAIL_PSX
{
  VECTOR left;
  VECTOR right;
  SVECTOR view_left;
  SVECTOR view_right;
  int depth;
  unsigned char r;
  unsigned char g;
  unsigned char b;
  unsigned char pad;
};

struct JOYPAD_BUTTON_PSX
{
  int mask;
  short x;
  short y;
};

struct TRAINING_OBJECT_PSX
{
  CELL_OBJECT *cop;
  int vx;
  int vy;
  int vz;
};

struct FE_TEXT_PARAMS
{
  unsigned char justify;
  unsigned char font;
  short x;
  short y;
  short startx;
  RGB colour;
};

struct FE_FONTRANGE
{
  unsigned char first;
  unsigned char last;
  unsigned char u;
  unsigned char v;
  unsigned short tpageid;
  unsigned short clutid;
};

struct FE_FONTDEF
{
  FE_FONTRANGE ranges[2];
  short height;
  short spacing;
  FE_CHARDATA chars[256];
};

struct MCARD_FILE
{
  char filename[24];
  char title[36];
  int size;
  unsigned char first;
  unsigned char numBlocks;
  unsigned char iconFrames;
  unsigned char flags;
};

struct MCARD_SLOT
{
  unsigned short status;
  unsigned char freeBlocks;
  unsigned char dirty;
  char *message;
  MCARD_FILE blocks[15];
};

struct MCARD_ICON_TIM
{
  unsigned int id;
  unsigned int flag;
  unsigned int clutLen;
  short clutX;
  short clutY;
  short clutW;
  short clutH;
  unsigned short clut[16];
  unsigned int pixLen;
  short pixX;
  short pixY;
  short pixW;
  short pixH;
  unsigned char pixels[128];
};

struct MOTEL_CAM_FRAME
{
  int posx;
  int posy;
  int posz;
  int targetx;
  int targety;
  int targetz;
  int roll;
};

struct MOTEL_CAM_PATH
{
  int unknown[10];
  int num_frames;
  struct MOTEL_CAM_FRAME frames[1];
};

struct ANSWERPHONE_MESSAGE
{
  int xa_type;
  int mission;
  int xa_file;
  int xa_channel;
};

struct CREDITS_INFO_PSX
{
  short type;
  unsigned char data;
  unsigned char slot;
  char *text;
};

typedef void (*MOTEL_SLIDERFUNC)();

struct PLANE_PSX
{
  int a;
  int b;
  int c;
  int d;
};

struct SIPOLY
{
  XYPAIR xz[4];
  PLANE_PSX normals;
  short num_vertices;
  short pad;
};

struct SURFACEINFO
{
  short type;
  short info;
  short heading;
  short numpolys;
  /* SIPOLY polys[0]; zero-sized */
};

struct CAR_DRAW_LIST_PSX
{
  char pad00[16];
  unsigned char carIds[25];
  char pad29[7];
};

struct PING_POINT
{
  short field_00;
  char field_02;
  char field_03;
  int x;
  int z;
};

typedef void (*CIV_STATE_CALLBACK)(CIV_STATE *ai);

typedef enum CIVSTATE
{
  CIVSTATE_EMPTY = 0x0,
  CIVSTATE_PARKED = 0x1,
  CIVSTATE_MOVING = 0x2,
  CIVSTATE_TURNING = 0x3,
  CIVSTATE_PURSUIT = 0x4,
  CIVSTATE_SWERVING_LEFT = 0x5,
  CIVSTATE_SWERVING_RIGHT = 0x6,
  CIVSTATE_LEADING = 0x7,
  CIVSTATE_LEADREC = 0x8,
  CIVSTATE_BLOCKING = 0x9,
} CIVSTATE;

/* layout checks against the IDB sizes (32-bit builds; host-sized SDK members excluded) */
#if !defined(_WIN64) && !defined(__LP64__)
#define DR_SIZE(t, n) typedef char dr_size_##t[(sizeof(t) == (n)) ? 1 : -1]
DR_SIZE(CIV_ROUTE_ENTRY, 16);
DR_SIZE(CAR_COSMETICS, 100);
DR_SIZE(MENU_ITEM, 20);
DR_SIZE(XYWH, 8);
DR_SIZE(MENU_HEADER, 20);
DR_SIZE(RigidBodyState, 52);
DR_SIZE(VECTOR2, 8);
DR_SIZE(COP_ROUTE_ENTRY, 28);
DR_SIZE(COP, 1960);
DR_SIZE(ROUTE_SEARCH_NODE_PSX, 4);
DR_SIZE(WHEEL, 4);
DR_SIZE(CAR_DATA, 396);
DR_SIZE(LEAD_CAR, 104);
DR_SIZE(RVECTOR, 24);
DR_SIZE(CRVECTOR3, 88);
DR_SIZE(CRVECTOR4, 140);
DR_SIZE(SndVolume2, 4);
DR_SIZE(VECTOR_NOPAD, 12);
DR_SIZE(SVECTOR_NOPAD, 6);
DR_SIZE(BOX, 24);
DR_SIZE(BSPHERE, 20);
DR_SIZE(RGB, 4);
DR_SIZE(UV_INFO, 2);
DR_SIZE(XYPAIR, 8);
DR_SIZE(SXYPAIR, 4);
DR_SIZE(GAP_INFO, 6);
DR_SIZE(PSXBUTTON, 60);
DR_SIZE(PADRECORD, 3);
DR_SIZE(ARC_ENTRY, 4);
DR_SIZE(USVECTOR_NOPAD, 6);
DR_SIZE(DRIVER2_STRAIGHT, 28);
DR_SIZE(OLD_DRIVER2_JUNCTION, 24);
DR_SIZE(DRIVER2_JUNCTION, 12);
DR_SIZE(DRIVER2_CURVE, 28);
DR_SIZE(_sdPlane, 12);
DR_SIZE(_sdNode, 4);
DR_SIZE(OrientedBox, 36);
DR_SIZE(_HANDLING_DATA, 240);
DR_SIZE(_APPEARANCE_DATA, 100);
DR_SIZE(CIV_STATE, 80);
DR_SIZE(_COP_DATA, 16);
DR_SIZE(LEAD_PARAMETERS, 64);
DR_SIZE(_EVENT, 40);
DR_SIZE(MAPPING, 36);
DR_SIZE(SAVED_PLAYER_POS, 36);
DR_SIZE(SAVED_CAR_POS, 32);
DR_SIZE(MISSION_DATA, 228);
DR_SIZE(SCORE_ENTRY, 12);
DR_SIZE(SCORE_TABLES, 2160);
DR_SIZE(ACTIVE_CHEATS, 4);
DR_SIZE(STREAM_SOURCE, 48);
DR_SIZE(MODEL, 36);
DR_SIZE(UV, 8);
DR_SIZE(TEXTURE_DETAILS, 14);
DR_SIZE(CELL_OBJECT, 16);
DR_SIZE(ANIMATED_OBJECT, 16);
DR_SIZE(SMASHABLE_OBJECT, 20);
DR_SIZE(GARAGE_DOOR, 32);
DR_SIZE(RGB16, 8);
DR_SIZE(UnpaddedHackVector, 12);
DR_SIZE(UnpaddedCharVector, 3);
DR_SIZE(BVECTOR, 4);
DR_SIZE(ADJACENT_ROAD_INFO, 10);
DR_SIZE(__188fake, 52);
DR_SIZE(FELONY_DELAY, 4);
DR_SIZE(FELONY_VALUE, 4);
DR_SIZE(_TARGET, 64);
DR_SIZE(MR_TIMER, 12);
DR_SIZE(PEDESTRIAN, 88);
DR_SIZE(PED_PART, 16);
DR_SIZE(__skidinfo, 2);
DR_SIZE(__horninfo, 3);
DR_SIZE(CYCLE_OBJECT, 20);
DR_SIZE(__127fake, 52);
DR_SIZE(CAR_POLY, 24);
DR_SIZE(COLOUR_BAND, 12);
DR_SIZE(_PERCENTAGE_BAR, 28);
DR_SIZE(COP_SIGHT_DATA, 6);
DR_SIZE(MAPTEX, 8);
DR_SIZE(OVERMAP, 24);
DR_SIZE(REPLAY_PARAMETER_BLOCK, 20);
DR_SIZE(__133fake, 52);
DR_SIZE(REPLAY_SAVE_HEADER, 284);
DR_SIZE(REPLAY_STREAM_HEADER, 56);
DR_SIZE(REPLAY_STREAM, 68);
DR_SIZE(_PING_PACKET, 4);
DR_SIZE(__115fake, 52);
DR_SIZE(ROADBLOCK, 56);
DR_SIZE(TestResult, 36);
DR_SIZE(__130fake, 52);
DR_SIZE(BUILDING_BOX, 32);
DR_SIZE(CDATA2D, 96);
DR_SIZE(CRET2D, 40);
DR_SIZE(__tunnelcoords, 32);
DR_SIZE(_ExOBJECT, 36);
DR_SIZE(BOMB, 36);
DR_SIZE(COLLISION_PACKET, 20);
DR_SIZE(_PLAYER, 116);
DR_SIZE(XZPAIR, 8);
DR_SIZE(CELL_DATA, 4);
DR_SIZE(PACKED_CELL_OBJECT, 8);
DR_SIZE(_CARD, 512);
DR_SIZE(TIMSTRUCT, 12);
DR_SIZE(SLICEHEADER, 32);
DR_SIZE(BLOCKINFO, 1104);
DR_SIZE(CARDINFO, 16572);
DR_SIZE(MCSLOT, 16652);
DR_SIZE(MPAD, 33404);
DR_SIZE(CELL_ITERATOR, 20);
DR_SIZE(POLYFT4LIT, 20);
DR_SIZE(TEX_INFO, 13);
DR_SIZE(__161fake, 52);
DR_SIZE(TEXTURE_LOOKUP, 24);
DR_SIZE(CAR_MODEL, 60);
DR_SIZE(plotCarGlobals, 36);
DR_SIZE(_EXTRA_CIV_DATA, 20);
DR_SIZE(__234fake, 40);
DR_SIZE(__137fake, 52);
DR_SIZE(COP_DATA, 44);
DR_SIZE(FELONY_DATA, 136);
DR_SIZE(iVectNT, 8);
DR_SIZE(__141fake, 52);
DR_SIZE(PLAYBACKCAMERA, 36);
DR_SIZE(CUTSCENE_BUFFER, 8224);
DR_SIZE(CUTSCENE_INFO, 4);
DR_SIZE(CUTSCENE_HEADER, 64);
DR_SIZE(POLYFT4, 20);
DR_SIZE(TPAN, 2);
DR_SIZE(__144fake, 52);
DR_SIZE(SMOKE, 80);
DR_SIZE(DEBRIS, 40);
DR_SIZE(LEAF, 44);
DR_SIZE(DAMAGED_LAMP, 8);
DR_SIZE(DAMAGED_OBJECT, 24);
DR_SIZE(TRI_POINT, 12);
DR_SIZE(TRI_POINT_LONG, 36);
DR_SIZE(RAIN_TYPE, 20);
DR_SIZE(LAMP_STREAK, 24);
DR_SIZE(CIV_ROUTE_DATA, 24);
DR_SIZE(DENTUVS, 1);
DR_SIZE(HUBCAP, 184);
DR_SIZE(REPLAY_ICON, 16);
DR_SIZE(MVERTEX, 8);
DR_SIZE(_pct, 1024);
DR_SIZE(MATRIX2, 32);
DR_SIZE(Spool, 12);
DR_SIZE(PL_POLYFT4, 16);
DR_SIZE(__147fake, 52);
DR_SIZE(VERTEX, 8);
DR_SIZE(TRAILBLAZER_DATA, 12);
DR_SIZE(SMASHED_CONE, 20);
DR_SIZE(POLYCOORD, 12);
DR_SIZE(FixedEvent, 44);
DR_SIZE(EventGlobal, 16);
DR_SIZE(__185fake, 52);
DR_SIZE(MissionTrain, 28);
DR_SIZE(Foam, 8);
DR_SIZE(EventCarriage, 4);
DR_SIZE(MultiCar, 8);
DR_SIZE(Helicopter, 48);
DR_SIZE(Detonator, 8);
DR_SIZE(CameraDelay, 8);
DR_SIZE(EventCamera, 56);
DR_SIZE(MULTICAR_DATA, 12);
DR_SIZE(RENDER_ARG, 4);
DR_SIZE(RENDER_ARGS, 20);
DR_SIZE(__envsound, 48);
DR_SIZE(__envsoundtags, 16);
DR_SIZE(__envsoundinfo, 148);
DR_SIZE(SPEECH_QUEUE, 32);
DR_SIZE(__othercarsound, 12);
DR_SIZE(__tunnelinfo, 932);
DR_SIZE(__bitfield64, 8);
DR_SIZE(GEAR_DESC, 20);
DR_SIZE(PSXSCREEN, 484);
DR_SIZE(MISSION_STEP, 4);
DR_SIZE(BOUND_BOX, 24);
DR_SIZE(_HANDLING_TYPE, 4);
DR_SIZE(CHEATS, 24);
DR_SIZE(__125fake, 52);
DR_SIZE(BOXINFO, 60);
DR_SIZE(MAP_DATA, 32);
DR_SIZE(GAME_SAVE_HEADER, 268);
DR_SIZE(CONFIG_SAVE_HEADER, 2308);
DR_SIZE(OUT_CELL_FILE_HEADER, 44);
DR_SIZE(AREA_LOAD_INFO, 8);
DR_SIZE(__140fake, 52);
DR_SIZE(ROAD_MAP_LUMP_DATA, 16);
DR_SIZE(__io, 2);
DR_SIZE(__xa_request, 6);
DR_SIZE(_MISSION, 132);
DR_SIZE(_ROUTE_INFO, 4068);
DR_SIZE(MR_MISSION, 72);
DR_SIZE(STOPCOPS, 16);
DR_SIZE(MR_THREAD, 16);
DR_SIZE(POLYFT3, 20);
DR_SIZE(BONE, 68);
DR_SIZE(PED_DATA, 12);
DR_SIZE(tRay, 32);
DR_SIZE(tRange, 8);
DR_SIZE(tAABB, 24);
DR_SIZE(PADRAW, 8);
DR_SIZE(DUPLICATION, 8);
DR_SIZE(tNode, 16);
DR_SIZE(__237fake, 4);
DR_SIZE(__238fake, 4);
DR_SIZE(__167fake, 52);
DR_SIZE(PLAYER_SCORE, 20);
DR_SIZE(SEATED_PEDESTRIANS, 12);
DR_SIZE(CAR_COLLISION_BOX, 16);
DR_SIZE(PEDESTRIAN_ROADS, 10);
DR_SIZE(OUT_FONTINFO, 8);
DR_SIZE(FONT_DIGIT, 2);
DR_SIZE(TEXINF, 8);
DR_SIZE(SHADOWHDR, 52);
DR_SIZE(TYRE_TRACK, 52);
DR_SIZE(S_XYZ, 6);
DR_SIZE(FLAREREC, 12);
DR_SIZE(__LSBDinfo, 68);
DR_SIZE(CHANNEL_DATA, 132);
DR_SIZE(SAMPLE_DATA, 16);
DR_SIZE(__154fake, 52);
DR_SIZE(__pauseinfo, 100);
DR_SIZE(SPOOLQ, 16);
DR_SIZE(SPL_REGIONINFO, 16);
DR_SIZE(AreaDataStr, 16);
DR_SIZE(__212fake, 52);
DR_SIZE(DRAW_MODE, 16);
DR_SIZE(TARGET_ARROW_MODEL, 12);
DR_SIZE(TP, 8);
DR_SIZE(CAR_LOCALS, 100);
DR_SIZE(XA_TRACK, 8);
DR_SIZE(__198fake, 52);
DR_SIZE(FE_CHARDATA, 4);
DR_SIZE(FE_FONT, 1028);
DR_SIZE(SCREEN_LIMITS, 8);
DR_SIZE(BOTCH, 8);
DR_SIZE(FILEFORMAT, 340);
DR_SIZE(SLICE, 28);
DR_SIZE(MouseData, 4);
DR_SIZE(NegconData, 6);
DR_SIZE(AnalogjoyData, 6);
DR_SIZE(TapCtrllerData, 8);
DR_SIZE(MultiTapData, 32);
DR_SIZE(FONTTABSTRUCT, 16);
DR_SIZE(KANJILOOKUP, 20);
DR_SIZE(POINT, 8);
DR_SIZE(ControllerPacket, 34);
DR_SIZE(XMFileHeader, 336);
DR_SIZE(PAD, 72);
DR_SIZE(DMSVariable, 16);
DR_SIZE(ROUTE_DATA, 6);
DR_SIZE(JENTRY, 8);
DR_SIZE(JUNCTION, 44);
DR_SIZE(ROAD, 16);
DR_SIZE(MISSION_LOOKUP, 4);
DR_SIZE(ROADBOUNDS, 20);
DR_SIZE(ROAD_LANE_INFO, 20);
DR_SIZE(MCS_CAMERA, 56);
DR_SIZE(MCS_DATA, 212);
DR_SIZE(BIRD, 28);
DR_SIZE(POLYGT3, 24);
DR_SIZE(POLYGT4, 24);
DR_SIZE(RGBA, 4);
DR_SIZE(FE_TEXT, 16);
DR_SIZE(FE_POLY, 20);
DR_SIZE(FE_BUTTON, 16);
DR_SIZE(FE_TEXTURE, 36);
DR_SIZE(FE_TPAGE, 372);
DR_SIZE(HISCORE_ENTRY, 12);
DR_SIZE(HISCORE_TABLE, 60);
DR_SIZE(HISCORE_TABLE_LAP, 72);
DR_SIZE(SAVE_DATA, 1508);
DR_SIZE(MLADDER_CMD, 16);
DR_SIZE(MLADDER_MESSAGE_PSX, 8);
DR_SIZE(MLADDER_ROOM_PSX, 32);
DR_SIZE(MLADDER_RENDER, 12);
DR_SIZE(PAD_PSX, 16);
DR_SIZE(TestBoundBox, 124);
DR_SIZE(EVENT_NODE, 8);
DR_SIZE(PATH_EVENT, 60);
DR_SIZE(PAUSE_TEXT, 16);
DR_SIZE(PAUSE_ITEM, 16);
DR_SIZE(SPL_REGIONINFO_D1, 20);
DR_SIZE(MISSION_SOUND_PSX, 16);
DR_SIZE(MISSION_TARGET_PSX, 44);
DR_SIZE(SAVED_PLAYER_POS_PSX, 44);
DR_SIZE(SAVED_CAR_POS_PSX, 32);
DR_SIZE(MISSION_TEXT_PSX, 16);
DR_SIZE(MISSION_PSX, 744);
DR_SIZE(MODEL_PLOT, 868);
DR_SIZE(PED_PLOT, 656);
DR_SIZE(SHINY_PLOT, 112);
DR_SIZE(MOTEL_VERTEX, 8);
DR_SIZE(MOTEL_PLOT, 1024);
DR_SIZE(MESH_PLOT, 504);
DR_SIZE(SCRATCHPAD, 1024);
DR_SIZE(INTERVIEW_TASK_PSX, 15);
DR_SIZE(GHOST_TRAIL_PSX, 56);
DR_SIZE(JOYPAD_BUTTON_PSX, 8);
DR_SIZE(TRAINING_OBJECT_PSX, 16);
DR_SIZE(FE_TEXT_PARAMS, 12);
DR_SIZE(FE_FONTRANGE, 8);
DR_SIZE(FE_FONTDEF, 1044);
DR_SIZE(MCARD_FILE, 68);
DR_SIZE(MCARD_SLOT, 1028);
DR_SIZE(MCARD_ICON_TIM, 192);
DR_SIZE(MOTEL_CAM_FRAME, 28);
DR_SIZE(MOTEL_CAM_PATH, 72);
DR_SIZE(ANSWERPHONE_MESSAGE, 16);
DR_SIZE(CREDITS_INFO_PSX, 8);
DR_SIZE(PLANE_PSX, 16);
DR_SIZE(SIPOLY, 52);
DR_SIZE(SURFACEINFO, 8);
DR_SIZE(CAR_DRAW_LIST_PSX, 48);
DR_SIZE(PING_POINT, 12);
#undef DR_SIZE
#endif

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

#endif /* DR_TYPES_H */
