/* Driver 1 PSX game types. GENERATED from the IDB local types by psx/tools/gen_types.py - */
/* change the types in the IDB and regenerate, do not edit by hand.                          */
/* A type that one file or one module uses is defined there (psx/tools/find_types.py).     */
#ifndef DR_TYPES_H
#define DR_TYPES_H

/* SDK types left to the PsyQ / PsyCross headers: $DF59013E9A4DC1A9A70DA1EE21A6B3EF CVECTOR CdlCB CdlFILE CdlFILTER CdlLOC DIRENTRY DISPENV DRAWENV DR_AREA DR_ENV DR_LOAD DR_MODE DR_MOVE DR_STP DR_TPAGE DR_TWIN DVECTOR EXEC LINE_F2 LINE_F4 LINE_G2 MATRIX MemCB OTTYPE POLY_F3 POLY_F4 POLY_FT3 POLY_FT4 POLY_G3 POLY_G4 POLY_GT3 POLY_GT4 RECT SPRT SVECTOR SpuCommonAttr SpuExtAttr SpuIRQCallbackProc SpuReverbAttr SpuStCallbackProc SpuStVoiceAttr SpuTransferCallbackProc SpuVoiceAttr SpuVolume TCB TILE TILE_1 VECTOR XMCHANNEL XMHEADER XMSONG XM_Feedback XM_HeaderInfo XM_VABInfo __builtin_va_list _physadr caddr_t daddr_t dev_t gid_t ino_t off_t qaddr_t size_t swblk_t time_t u_char u_int u_long u_short uchar uid_t uint ulong ushort va_list wchar_t */

/* 151 IDB types that only Driver 2 uses are left out (psx/tools/d2_types.txt) */

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable: 4201) /* nameless struct/union */
#endif

/* layout checks against the IDB sizes (32-bit builds; host-sized SDK members excluded);
   the files that define their own IDB types use DR_SIZE too */
#if !defined(_WIN64) && !defined(__LP64__)
#define DR_SIZE(t, n) typedef char dr_size_##t[(sizeof(t) == (n)) ? 1 : -1]
#else
#define DR_SIZE(t, n) typedef char dr_size_##t[1]
#endif

typedef struct EXEC EXEC;
typedef struct DIRENTRY DIRENTRY;
typedef struct TCB TCB;
typedef struct CAR_COSMETICS CAR_COSMETICS;
typedef union RigidBodyState RigidBodyState;
typedef struct COP_ROUTE_ENTRY COP_ROUTE_ENTRY;
typedef struct COP COP;
typedef struct ROUTE_SEARCH_NODE_PSX ROUTE_SEARCH_NODE_PSX;
typedef struct WHEEL WHEEL;
typedef struct SXYPAIR SXYPAIR;
typedef struct CAR_DATA CAR_DATA;
typedef struct RVECTOR RVECTOR;
typedef struct CRVECTOR3 CRVECTOR3;
typedef struct CRVECTOR4 CRVECTOR4;
typedef struct SndVolume2 SndVolume2;
typedef struct VECTOR_NOPAD VECTOR_NOPAD;
typedef struct RGB RGB;
typedef struct UV_INFO UV_INFO;
typedef struct XYPAIR XYPAIR;
typedef struct GAP_INFO GAP_INFO;
typedef struct PADRECORD PADRECORD;
typedef struct CIV_STATE CIV_STATE;
typedef struct LEAD_PARAMETERS LEAD_PARAMETERS;
typedef struct _EVENT _EVENT;
typedef struct MAPPING MAPPING;
typedef struct MODEL MODEL;
typedef struct UV UV;
typedef struct TEXTURE_DETAILS TEXTURE_DETAILS;
typedef struct CELL_OBJECT CELL_OBJECT;
typedef struct ADJACENT_ROAD_INFO ADJACENT_ROAD_INFO;
typedef struct __188fake __188fake;
typedef struct FELONY_DELAY FELONY_DELAY;
typedef struct FELONY_VALUE FELONY_VALUE;
typedef struct DB DB;
typedef struct PEDESTRIAN PEDESTRIAN;
typedef struct PED_PART PED_PART;
typedef struct __127fake __127fake;
typedef struct COLOUR_BAND COLOUR_BAND;
typedef struct _PERCENTAGE_BAR _PERCENTAGE_BAR;
typedef struct COP_SIGHT_DATA COP_SIGHT_DATA;
typedef struct __133fake __133fake;
typedef struct __115fake __115fake;
typedef struct __130fake __130fake;
typedef struct BUILDING_BOX BUILDING_BOX;
typedef struct CDATA2D CDATA2D;
typedef struct CELL_DATA CELL_DATA;
typedef struct _CARD _CARD;
typedef struct TIMSTRUCT TIMSTRUCT;
typedef struct SLICEHEADER SLICEHEADER;
typedef struct BLOCKINFO BLOCKINFO;
typedef struct CARDINFO CARDINFO;
typedef struct MCSLOT MCSLOT;
typedef struct MPAD MPAD;
typedef struct __161fake __161fake;
typedef struct __234fake __234fake;
typedef struct __137fake __137fake;
typedef struct __141fake __141fake;
typedef struct PLAYBACKCAMERA PLAYBACKCAMERA;
typedef struct __144fake __144fake;
typedef struct CIV_ROUTE_DATA CIV_ROUTE_DATA;
typedef struct DENTUVS DENTUVS;
typedef struct MVERTEX MVERTEX;
typedef struct _pct _pct;
typedef struct __147fake __147fake;
typedef struct __185fake __185fake;
typedef struct SPEECH_QUEUE SPEECH_QUEUE;
typedef struct __125fake __125fake;
typedef struct __140fake __140fake;
typedef struct _ROUTE_INFO _ROUTE_INFO;
typedef struct PADRAW PADRAW;
typedef struct __237fake __237fake;
typedef struct __238fake __238fake;
typedef struct __167fake __167fake;
typedef struct SEATED_PEDESTRIANS SEATED_PEDESTRIANS;
typedef struct PEDESTRIAN_ROADS PEDESTRIAN_ROADS;
typedef struct __154fake __154fake;
typedef struct __212fake __212fake;
typedef struct DRAW_MODE DRAW_MODE;
typedef struct TARGET_ARROW_MODEL TARGET_ARROW_MODEL;
typedef struct __198fake __198fake;
typedef struct FE_CHARDATA FE_CHARDATA;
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
typedef struct MCS_POINT MCS_POINT;
typedef struct MCS_CAMERA MCS_CAMERA;
typedef struct MCS_ACTOR MCS_ACTOR;
typedef struct MCS_DATA MCS_DATA;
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
typedef struct MLADDER_MESSAGE_PSX MLADDER_MESSAGE_PSX;
typedef struct MLADDER_ROOM_PSX MLADDER_ROOM_PSX;
typedef struct MISSION_SOUND_PSX MISSION_SOUND_PSX;
typedef struct MISSION_TARGET_PSX MISSION_TARGET_PSX;
typedef struct SAVED_PLAYER_POS_PSX SAVED_PLAYER_POS_PSX;
typedef struct SAVED_CAR_POS_PSX SAVED_CAR_POS_PSX;
typedef struct MISSION_TEXT_PSX MISSION_TEXT_PSX;
typedef struct MISSION_PSX MISSION_PSX;
typedef struct MOTEL_VERTEX MOTEL_VERTEX;
typedef struct SURFACEINFO SURFACEINFO;
typedef struct CAR_DRAW_LIST_PSX CAR_DRAW_LIST_PSX;

typedef int BOOL;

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
  IVECTOR location;
  IVECTOR targetHistory[2];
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

struct SXYPAIR
{
  short x;
  short y;
};

struct CAR_DATA
{
  char id;
  char field_01;
  char model;
  char phys;
  IMATRIX where;
  RigidBodyState st;
  LONGVECTOR acc;
  LONGVECTOR aacc;
  WHEEL wheel[4];
  IVECTOR shadowPoints[4];
  IVECTOR location;
  IVECTOR velocity;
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
  SXYPAIR light_trails[4][4];
  short old_clock[4];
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

struct GAP_INFO
{
  DVECTOR offset;
  char clear;
};

struct PADRECORD
{
  unsigned char pad;
  char analogue;
  unsigned char run;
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
  IVECTOR position;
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

#if 0 // [A] psx-pc: a PSX platform type (stage 4)
struct DB
{
  char *primptr;
  OTTYPE *ot;
  char *primtab;
  int id;
  DRAWENV draw;
  DISPENV disp;
};
#endif

struct PEDESTRIAN
{
  IVECTOR position;
  int field_10;
  int field_14;
  SVECTOR dir;
  SVECTOR velocity;
  IVECTOR target;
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

struct __127fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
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

struct __133fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct __115fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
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
  IVECTOR pos;
  int xsize;
  int zsize;
  int theta;
  int height;
};

struct CDATA2D
{
  IVECTOR x;
  IVECTOR axis[2];
  IVECTOR vel;
  int theta;
  int length[2];
  int dist[2];
  int limit[2];
  int avel;
};

struct CELL_DATA
{
  unsigned short num;
  unsigned short next;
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

#if 0 // [A] psx-pc: a PSX platform type (stage 4)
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
#endif

#if 0 // [A] psx-pc: a PSX platform type (stage 4)
struct CARDINFO
{
  int usedBlocks;
  BLOCKINFO blockInfo[15];
  unsigned int dirOK;
  unsigned int infoOK;
};
#endif

#if 0 // [A] psx-pc: a PSX platform type (stage 4)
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
#endif

#if 0 // [A] psx-pc: a PSX platform type (stage 4)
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
#endif

struct __161fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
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

struct __144fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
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
    IMATRIX matrix;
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

struct __147fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct __185fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct SPEECH_QUEUE
{
  int count;
  int slot[7];
};

struct __125fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct __140fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
};

struct _ROUTE_INFO
{
  int nJunctions;
  char data[1000][4];
  LEAD_PARAMETERS parameters;
};

/* [A] psx-pc: always declared here (PsyCross declares it in libpad.h; psx-pc has no PsyQ headers) */
struct PADRAW
{
  unsigned char status;
  unsigned char id;
  unsigned char buttons[2];
  unsigned char analog[4];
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

struct SEATED_PEDESTRIANS
{
  int x;
  int z;
  short rotation;
  char index;
  char pad;
};

struct PEDESTRIAN_ROADS
{
  short pos;
  short north;
  short south;
  short east;
  short west;
};

struct __154fake
{
  int fposition[3];
  int orientation[4];
  int linearVelocity[3];
  int angularVelocity[3];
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

#if 0 // [A] psx-pc: a PSX platform type (stage 4)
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
#endif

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

typedef _EVENT EVENT;

typedef void (*SsMarkCallbackProc)();

typedef short SHORTVECTOR[4];

typedef PADRAW *LPPADRAW;

typedef MAPPING *LPMAPPING;

typedef MPAD *LPPAD;

typedef char schar;

typedef void envsoundfunc();

typedef MVERTEX SV5x5[5][5];

typedef PEDESTRIAN *LPPEDESTRIAN;

typedef SEATED_PEDESTRIANS *SEATEDPTR;

typedef PEDESTRIAN_ROADS *LPPEDESTRIAN_ROADS;

typedef _PERCENTAGE_BAR PERCENTAGE_BAR;

typedef _PERCENTAGE_BAR *LPPERCENTAGE_BAR;

typedef unsigned char DAMAGEZONEVERTS[5][6][50];

typedef unsigned char HDDAMAGEZONEPOLYS[5][6][70];

typedef char HDDAMAGELEVELS[5][255];

typedef _pct plotContext;

typedef unsigned int u32;

typedef _ROUTE_INFO MS_ROUTE_INFO;

typedef short int16;

typedef int int32;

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

struct MCS_POINT
{
  IVECTOR position;
  int *path;
  char mode;
  char pad[3];
};

struct MCS_CAMERA
{
  MCS_POINT start;
  MCS_POINT end;
  int length;
  short progress;
  unsigned char flags;
  char pad;
};

struct MCS_ACTOR
{
  int x;
  int y;
  int z;
  int flags;
  unsigned char type;
  unsigned char pallet;
  unsigned char speed;
  char pad;
};

struct MCS_DATA
{
  MCS_CAMERA cameras[2];
  IVECTOR *look_target;
  IVECTOR look_offset;
  int saved_x;
  int saved_y;
  int saved_z;
  int saved_cameraview;
  MCS_ACTOR actors[3];
  unsigned char num_actors;
  unsigned char active;
  char pad[2];
};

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
  IVECTOR *position;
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
  int text;				/* [A] GTXT_*, the PSX has the string here */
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
  IVECTOR target_positions[6];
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

typedef void (*MOTEL_POLYFUNC)(unsigned char *poly);

struct MOTEL_VERTEX
{
  short vx;
  short vy;
  short vz;
  unsigned char u;
  unsigned char v;
};

typedef void (*MOTEL_SLIDERFUNC)();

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

DR_SIZE(CAR_COSMETICS, 100);
DR_SIZE(RigidBodyState, 52);
DR_SIZE(COP_ROUTE_ENTRY, 28);
DR_SIZE(COP, 1960);
DR_SIZE(ROUTE_SEARCH_NODE_PSX, 4);
DR_SIZE(WHEEL, 4);
DR_SIZE(SXYPAIR, 4);
DR_SIZE(CAR_DATA, 396);
DR_SIZE(RVECTOR, 24);
DR_SIZE(CRVECTOR3, 88);
DR_SIZE(CRVECTOR4, 140);
DR_SIZE(SndVolume2, 4);
DR_SIZE(VECTOR_NOPAD, 12);
DR_SIZE(RGB, 4);
DR_SIZE(UV_INFO, 2);
DR_SIZE(XYPAIR, 8);
DR_SIZE(GAP_INFO, 6);
DR_SIZE(PADRECORD, 3);
DR_SIZE(CIV_STATE, 80);
DR_SIZE(LEAD_PARAMETERS, 64);
DR_SIZE(_EVENT, 40);
DR_SIZE(MAPPING, 36);
DR_SIZE(MODEL, 36);
DR_SIZE(UV, 8);
DR_SIZE(TEXTURE_DETAILS, 14);
DR_SIZE(CELL_OBJECT, 16);
DR_SIZE(ADJACENT_ROAD_INFO, 10);
DR_SIZE(__188fake, 52);
DR_SIZE(FELONY_DELAY, 4);
DR_SIZE(FELONY_VALUE, 4);
DR_SIZE(PEDESTRIAN, 88);
DR_SIZE(PED_PART, 16);
DR_SIZE(__127fake, 52);
DR_SIZE(COLOUR_BAND, 12);
DR_SIZE(_PERCENTAGE_BAR, 28);
DR_SIZE(COP_SIGHT_DATA, 6);
DR_SIZE(__133fake, 52);
DR_SIZE(__115fake, 52);
DR_SIZE(__130fake, 52);
DR_SIZE(BUILDING_BOX, 32);
DR_SIZE(CDATA2D, 96);
DR_SIZE(CELL_DATA, 4);
DR_SIZE(_CARD, 512);
DR_SIZE(TIMSTRUCT, 12);
DR_SIZE(SLICEHEADER, 32);
// DR_SIZE(BLOCKINFO, 1104); // [A] psx-pc: wrapped (stage 4)
// DR_SIZE(CARDINFO, 16572); // [A] psx-pc: wrapped (stage 4)
// DR_SIZE(MCSLOT, 16652); // [A] psx-pc: wrapped (stage 4)
// DR_SIZE(MPAD, 33404); // [A] psx-pc: wrapped (stage 4)
DR_SIZE(__161fake, 52);
DR_SIZE(__234fake, 40);
DR_SIZE(__137fake, 52);
DR_SIZE(__141fake, 52);
DR_SIZE(PLAYBACKCAMERA, 36);
DR_SIZE(__144fake, 52);
DR_SIZE(CIV_ROUTE_DATA, 24);
DR_SIZE(DENTUVS, 1);
DR_SIZE(MVERTEX, 8);
DR_SIZE(_pct, 1024);
DR_SIZE(__147fake, 52);
DR_SIZE(__185fake, 52);
DR_SIZE(SPEECH_QUEUE, 32);
DR_SIZE(__125fake, 52);
DR_SIZE(__140fake, 52);
DR_SIZE(_ROUTE_INFO, 4068);
DR_SIZE(PADRAW, 8);
DR_SIZE(__237fake, 4);
DR_SIZE(__238fake, 4);
DR_SIZE(__167fake, 52);
DR_SIZE(SEATED_PEDESTRIANS, 12);
DR_SIZE(PEDESTRIAN_ROADS, 10);
DR_SIZE(__154fake, 52);
DR_SIZE(__212fake, 52);
DR_SIZE(DRAW_MODE, 16);
DR_SIZE(TARGET_ARROW_MODEL, 12);
DR_SIZE(__198fake, 52);
DR_SIZE(FE_CHARDATA, 4);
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
DR_SIZE(MCS_POINT, 24);
DR_SIZE(MCS_CAMERA, 56);
DR_SIZE(MCS_ACTOR, 20);
DR_SIZE(MCS_DATA, 212);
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
DR_SIZE(MLADDER_MESSAGE_PSX, 8);
DR_SIZE(MLADDER_ROOM_PSX, 32);
DR_SIZE(MISSION_SOUND_PSX, 16);
DR_SIZE(MISSION_TARGET_PSX, 44);
DR_SIZE(SAVED_PLAYER_POS_PSX, 44);
DR_SIZE(SAVED_CAR_POS_PSX, 32);
DR_SIZE(MISSION_TEXT_PSX, 16);
DR_SIZE(MISSION_PSX, 744);
DR_SIZE(MOTEL_VERTEX, 8);
DR_SIZE(SURFACEINFO, 8);
DR_SIZE(CAR_DRAW_LIST_PSX, 48);

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

#endif /* DR_TYPES_H */
