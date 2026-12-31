#ifndef BASH_NAS_H
#define BASH_NAS_H

/* The engine object model (NAS and its extensions) and the other types used by
 * the minigame headers (bash/tank.h, pogo.h, arkenoid.h, polar.h). The retail
 * leak names them but does not define them. Names, tags and layouts come from
 * the Oct 9 2000 prototype's debug types where it has them, each checked
 * against retail code; the rest are recovered from code. Evidence is in
 * docs/ARCHITECTURE.md (Engine types, Prototype debug types).
 *
 * A type whose layout is not known yet stays incomplete, and the minigame
 * declarations that need it complete are guarded by BASH_HAVE_<TYPE>. When a
 * layout is recovered, define the type here and define its guard next to it.
 * Members named unkXX are known only by offset and width. */

#include "common.h"
#include "bash/modelbank.h"

/* The leak uses bool but never defines it. It is 32 bits: the callees of the
 * leak's bool parameters (ArkHeroRad2ObjectCollision, FreeGrabbedObject) read
 * them as whole words, with no truncation to a char or short. */
typedef s32 bool;

/* Compile-time size check (C89): fails to compile if the size is wrong. */
#define BASH_SIZE_CHECK(type, size) _Static_assert(sizeof(type) == (size), #type " is the PS1 size")

typedef struct NAStype NAS;
typedef struct EXTtype EXT;
typedef struct EXTengtype EXTengine;
typedef struct subengine subengine;
typedef struct NASTrigger NASTrigger;
typedef struct _sfx_handler _sfx_handler;   /* defined in bash/main.h */

/* Three s32 coordinates (x, y, z); polar.h reads x and z. The prototype's
 * debug types use an anonymous 12-byte struct here. */
typedef struct SLONG_XYZ {
    s32 x;
    s32 y;
    s32 z;
} SLONG_XYZ;
BASH_SIZE_CHECK(SLONG_XYZ, 0xC);

/* The shell's other small vector types, from the Jampack Winter 2000 demo's
 * debug types (docs/PROTOTYPES.md). */
typedef struct SLONG_XY {
    s32 x;
    s32 y;
} SLONG_XY;

typedef struct SWORD_XY {
    s16 x;
    s16 y;
} SWORD_XY;
BASH_SIZE_CHECK(SWORD_XY, 0x4);

/* An SWORD_XY seen as one word (passed in a register). */
typedef union xy_w {
    SWORD_XY w;
    u32 SLONG_XY;
} xy_w;

typedef struct UBYTE_XY {
    u8 x;
    u8 y;
} UBYTE_XY;

typedef union xy_ub {
    UBYTE_XY b;
    u16 SLONG_XY;
} xy_ub;

typedef struct SWORD_XYZ {
    s16 x;
    s16 y;
    s16 z;
} SWORD_XYZ;
BASH_SIZE_CHECK(SWORD_XYZ, 0x6);

typedef struct SWORD_XYZ_MINMAX {
    SWORD_XYZ min;
    SWORD_XYZ max;
} SWORD_XYZ_MINMAX;

typedef struct SLONG_XYZ_MINMAX {
    SLONG_XYZ min;
    SLONG_XYZ max;
} SLONG_XYZ_MINMAX;

typedef struct UBYTE_RGB {
    u8 r;
    u8 g;
    u8 b;
} UBYTE_RGB;

/* Link of an object's extension chain. Every extension starts with
 * `s32 EXTid; EXTnode Extend;`. The chain starts at NAS.Extend.Child; Parent
 * is the object or extension this one was appended to (AllocExtension). */
typedef struct EXTnode {
    EXT *Parent;
    EXT *Child;
} EXTnode;
#define BASH_HAVE_EXTNODE

/* The prefix every extension shares, for code that walks a chain of mixed
 * types (FindExtension). */
struct EXTtype {
    s32 EXTid;
    EXTnode Extend;
};

/* The NAS lists: Parent is the previous object, Child the next. */
typedef struct NASnode {
    NAS *Parent;
    NAS *Child;
} NASnode;

typedef struct GRPnode {
    NAS *Parent;
    NAS *Child;
    NAS **Head;
} GRPnode;

typedef struct OBJnode {
    NAS *Parent;
    NAS *Child;
} OBJnode;

typedef struct CAMnode {
    NAS *Parent;
    NAS *Child;
    u16 flags;
    u16 width;
    u16 height;
    u16 look_ahead;
} CAMnode;

typedef struct NasUser {
    /* 0x00 */ u16 status;
    /* 0x02 */ u16 flags;
    /* 0x04 */ iptr user1;
    /* 0x08 */ iptr user2;
} NasUser;

/* A map trigger's placement data (the anonymous trigtype members). */
typedef struct {
    u32 dist;
    s32 y;
    u32 num;
} trig_path_pos;

typedef struct {
    u32 placement;
    s16 entity_num;
    s16 spare[3];
} trig_entity;

typedef struct {
    u32 placement;
    s16 num_frames;
    s16 frames_per_second;
    s16 framenum;
    s16 spare;
} trig_animation;

typedef union trigtype {
    trig_path_pos path;
    trig_entity entity;
    trig_animation animation;
    SLONG_XYZ xyz;
} trigtype;
BASH_SIZE_CHECK(trigtype, 0xC);

typedef struct trigger {
    /* 0x00 */ trigtype pos;
    /* 0x0C */ u32 type;
} trigger;
BASH_SIZE_CHECK(trigger, 0x10);

typedef struct {
    u32 num : 9;
    u32 dist : 23;
} tp_path;

typedef struct trig_path {
    union {
        tp_path tp_path;
        trigger *trig_placement;
    } tp_type;
} trig_path;

typedef struct MapTriggerInfo {
    /* 0x00 */ u16 type;
    /* 0x02 */ u16 flags;
    /* 0x04 */ u32 val1;
    /* 0x08 */ u32 val2;
    /* 0x0C */ u32 val3;
    /* 0x10 */ u32 val4;
} MapTriggerInfo;
BASH_SIZE_CHECK(MapTriggerInfo, 0x14);

/* A map trigger that TriggerNas builds a NAS from (NAS.trigger). */
struct NASTrigger {
    /* 0x00 */ SLONG_XYZ TrigXYZ;       /* copied to the engine (xyzrf +0x10) */
    /* 0x0C */ trig_path TrigPath;
    /* 0x10 */ MapTriggerInfo *InfoStruct;
    /* 0x14 */ u16 StartUp;
    /* 0x16 */ u16 cast;
    /* 0x18 */ u16 Type;                /* AST id */
    /* 0x1A */ u16 Status;              /* bit 0: spawned; 0x10: KillNAS leaves the NAS alive */
};

/* An engine object instance: an entry of the AST table ({id, Init, Plot}),
 * spawned by TriggerNas from a pool of copies of a template. */
struct NAStype {
    /* 0x00 */ s32 NASid;               /* 1 when spawned; 0x100 once it has an engine */
    /* 0x04 */ EXTnode Extend;          /* Child: the first extension */
    /* 0x0C */ NASnode Tag;             /* active list, or (Child) the free list */
    /* 0x14 */ NASnode Family;          /* ReAdoptChild appends, RemoveFamily unlinks */
    /* 0x1C */ GRPnode Group;
    /* 0x28 */ OBJnode Object;          /* list headed by HeadOfObjects (UnlinkObject unlinks) */
    /* 0x30 */ OBJnode Solid;           /* list headed by HeadOfSolids (AddSolid pushes) */
    /* 0x38 */ CAMnode Camera;          /* list headed by HeadOfCameras (RemoveCamera unlinks) */
    /* 0x48 */ void (*InitDelete)(NAS *); /* AST Init: called once when spawned */
    /* 0x4C */ void (*Handler)(NAS *);  /* AST Plot */
    /* 0x50 */ NASTrigger *trigger;     /* the trigger it was built from, or NULL */
    /* 0x54 */ EXTengine *Engine;       /* first engine extension (AddExtEngine) */
    /* 0x58 */ EXT *FUX;
    /* 0x5C */ NasUser UserInfo;
    /* 0x68 */ u16 Class;
    /* 0x6A */ u16 Failure;             /* bit 0: an extension allocation failed */
    /* 0x6C */ u16 Type;                /* index into the AST table */
    /* 0x6E */ u8 pad6E[2];
};

/* An AST table entry: an object type's id and its Init/Plot. The engine's
 * table is EngineASTTable; ASTTable points at the one in use. */
typedef struct ASTEntry {
    s32 id;
    void (*Init)(NAS *);
    void (*Plot)(NAS *);
} ASTEntry;

/* A 16-byte record with flag bits, found by FindCollisionBox: an engine has one
 * of its own (EXTengine.collision_box), and a PointList carries more after its
 * points. The prototype's type for it is anonymous and not in the fragment. */
typedef struct {
    /* 0x00 */ s16 dx;                   /* x offset from the engine's XYZ (SetEngineColBox) */
    /* 0x02 */ s16 dy;                   /* its bottom, as a y offset (CheckSolidCollision) */
    /* 0x04 */ s16 dz;                   /* z offset */
    /* 0x06 */ s16 radius;
    /* 0x08 */ s16 height;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u32 flags;
} FlagRecord;
BASH_SIZE_CHECK(FlagRecord, 0x10);

/* A rotation and scale and the matrix rotscale_update builds from them (in the order `order`
 * picks: matrix_rotation_xyz, YXZ, ZYX or a quaternion). */
typedef struct RotScale {
    /* 0x00 */ SVECTOR rot;
    /* 0x08 */ s32 unk8;     /* a subengine's +0x18 (the panels' counters clear it) */
    /* 0x0C */ s32 padC;
    /* 0x10 */ VECTOR scale;
    /* 0x20 */ MATRIX mtx;
    /* 0x40 */ u8 hasScale;
    /* 0x41 */ u8 order;
    /* 0x42 */ u16 dirty;    /* set when rot or scale change; rotscale_update clears it */
} RotScale;

/* Engine extension, made by AddExtEngine(nas, id) from a template: EXTid is
 * id | 0x100. The first one is NAS.Engine; later ones are linked through
 * Engine. 0x0C..0x60 is the prototype's `xyzrf` (an anonymous struct whose
 * layout is not in the fragment): flags, XYZ and a RotScale, by the code. */
struct EXTengtype {
    /* 0x00 */ s32 EXTid;
    /* 0x04 */ EXTnode Extend;
    /* 0x0C */ u32 flags;
    /* 0x10 */ SLONG_XYZ XYZ;            /* where it is; set from the trigger's TrigXYZ */
    /* 0x1C */ RotScale xform;           /* its rotation, scale and matrix (gfx_load_xform) */
    /* 0x60 */ SLONG_XYZ OldXYZ;
    /* 0x6C */ subengine *sub;           /* first of the engine's subengines */
    /* 0x70 */ subengine *last;          /* last of them */
    /* 0x74 */ void (*render)(EXTengine *);
    /* 0x78 */ void (*kill)(EXTengine *);
    /* 0x7C */ EXTengine *Engine;        /* next engine extension of the same NAS */
    /* 0x80 */ EXTengine *platform;      /* paired engine (its platform points back); cleared both ways by KillNAS */
    /* 0x84 */ FlagRecord collision_box; /* checked first by FindCollisionBox */
    /* 0x94 */ _sfx_handler *sfx;        /* StopSfx'd when the subengines are freed */
    /* 0x98 */ u8 boomshanka;
    /* 0x99 */ u8 direction;
    /* 0x9A */ s16 num_subs;             /* number of subengines */
};

/* A node of an engine's subengine chain (EXTengine.sub .. last, linked
 * through next/prev). They come from one pool: eng_add_subs moves n of them
 * from the free list (next_sub) onto an engine, copying the 0xA8-byte
 * template SubEngineTemplate over each; eng_release_subs_sfx returns them. Pogo's
 * PogoSquare.sub (subengine * in the leak) points at these nodes. The
 * prototype fragment names the type but does not define it. */
struct subengine {
    /* 0x00 */ u32 flags;
    /* 0x04 */ SLONG_XYZ XYZ;            /* as EXTengine's: 0x00..0x54 is the prototype's xyzrf */
    /* 0x10 */ RotScale xform;
    /* 0x54 */ void (*hook)(subengine *, void *, u32); /* render_emitter_thread calls it on each node */
    /* 0x58 */ void (*release)(subengine *); /* called when the node is freed */
    /* 0x5C */ subengine *next;
    /* 0x60 */ subengine *prev;
    /* 0x64 */ union { u8 ids[4]; void *rec; };  /* per-object bytes (mapscene_find_sub) */
    /* 0x68 */ s16 otz;  /* its depth offset */
    /* 0x6A */ u8 pad6A[2];
    /* 0x6C */ union {
        struct obj_dbase *dbase;     /* a model's: the record its entity is in */
        char *text;                  /* a text panel's */
        void *ptr;
    } u6C;                           /* a script's control info and the fx buffers start here too */
    /* 0x70 */ union {
        s32 w;
        struct {
            u16 lo;                  /* a model's morph blend (draw_object_model) */
            s16 hi;                  /* its frame, when the flags' sign bit is set */
        } h;
    } u70;
    /* 0x74 */ u16 entity;           /* the entity in the dbase (entity_address) */
    /* 0x76 */ u16 scale;  /* a signed scale or size */
    /* 0x78 */ s32 color;  /* the far colour (RenderState.farColor) */
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ s32 unk80;
    /* 0x84 */ u8 pad84[0x8A - 0x84];
    /* 0x8A */ s16 depth;
    /* 0x8C */ u8 pad8C[0x8E - 0x8C];
    /* 0x8E */ u16 flags2;
    /* 0x90 */ void *sprim;  /* a sprite prim kill_sprim_sub releases */
    /* 0x94 */ s16 unk94;
    /* 0x96 */ u8 pad96[0x9C - 0x96];
    /* 0x9C */ void *sprim2;
    /* 0xA0 */ s16 unkA0;
    /* 0xA2 */ u8 padA2[0xA8 - 0xA2];
};

/* Extension id 0x800, 0x34 bytes, made by AddMotion(nas) from the template
 * ExtMotionTemplate (it also sets 0x800 in NAS.NASid). The leak's
 * CalcArkInfluence(EXTmotion *) is passed FindExtension(nas, 0x800). */
typedef struct EXTmotion {
    /* 0x00 */ s32 EXTid;
    /* 0x04 */ EXTnode Extend;
    /* 0x0C */ u8 Ydir;
    /* 0x0D */ u8 flags;
    /* 0x0E */ s16 Xvel;
    /* 0x10 */ s16 Xacc;
    /* 0x12 */ s16 Xdec;
    /* 0x14 */ s16 Xmax;
    /* 0x16 */ s16 Xa;
    /* 0x18 */ s16 Yvel;
    /* 0x1A */ s16 Yacc;
    /* 0x1C */ s16 Ydec;
    /* 0x1E */ s16 Ymax;
    /* 0x20 */ s16 Ya;
    /* 0x22 */ s16 Zvel;
    /* 0x24 */ s16 Zacc;
    /* 0x26 */ s16 Zdec;
    /* 0x28 */ s16 Zmax;
    /* 0x2A */ s16 Za;
    /* 0x2C */ u16 Mass;
    /* 0x2E */ s16 floorheight;
    /* 0x30 */ u16 Fdist;
    /* 0x32 */ u16 Ftime;
} EXTmotion;

/* Extension id 0x400 | kind, 0x2C bytes, made by AllocExt400 (which also
 * sets 0x400 in NAS.NASid). It plays a hero_seq (Atable, set by SetHeroSeq);
 * RunNasAnim runs it: kind 1 with DoAnimCommand, kind 2 with
 * DoAnimCommand2. */
typedef struct EXTanimator {
    /* 0x00 */ s32 EXTid;
    /* 0x04 */ EXTnode Extend;
    /* 0x0C */ void *Atable;            /* the one playing: Alist[ALindex] */
    /* 0x10 */ void **Alist;            /* table GotoLinkAnim picks from, or NULL (void * in the prototype) */
    /* 0x14 */ EXTengine *Engine;       /* or NULL for NAS.Engine */
    /* 0x18 */ subengine *sub;          /* or NULL for the engine's first */
    /* 0x1C */ s16 Aspeed;
    /* 0x1E */ s16 Aindex;
    /* 0x20 */ s16 ALindex;
    /* 0x22 */ s16 Acount;
    /* 0x24 */ s16 Masterspeed;
    /* 0x26 */ s16 Currentframe;
    /* 0x28 */ s16 Seq_count;
    /* 0x2A */ s16 Seq_count_down;
} EXTanimator;

typedef struct PCoord {
    s16 angle;
    s16 dist;
} PCoord;
BASH_SIZE_CHECK(PCoord, 0x4);

/* Extension id 0x1000, 0x2C bytes, made by AddObject(nas) from the template
 * ExtTemplate1000 (it also sets 0x1000 in NAS.NASid). InitBall stores it in
 * NAS.FUX, and PlotBall passes that to the leak's AR_*_TestOutOfBounds and
 * AlignGrabBall as their EXTobject *. */
typedef struct EXTobject {
    /* 0x00 */ s32 EXTid;
    /* 0x04 */ EXTnode Extend;
    /* 0x0C */ NAS *target;
    /* 0x10 */ NAS *who;
    /* 0x14 */ u16 whatami;
    /* 0x16 */ s16 player;              /* a player index (AlignGrabBall) */
    /* 0x18 */ s16 owner;
    /* 0x1A */ u16 status;
    /* 0x1C */ u16 can_do;
    /* 0x1E */ u16 will_do;
    /* 0x20 */ s16 timer;
    /* 0x22 */ s16 countdown;
    /* 0x24 */ s16 contains;
    /* 0x26 */ PCoord coord;
    /* 0x2A */ u8 pad2A[2];
} EXTobject;

/* The hero's movement extension (HeroInfo.hero_move, 0x54 bytes). */
typedef struct EXTheromove {
    /* 0x00 */ s32 EXTid;
    /* 0x04 */ EXTnode Extend;
    /* 0x0C */ s32 forward_speed;
    /* 0x10 */ s32 reactive_speed;
    /* 0x14 */ u16 forward_angle;
    /* 0x16 */ u16 reactive_angle;
    /* 0x18 */ u16 facing_angle;
    /* 0x1A */ u8 run_walk;
    /* 0x1B */ u8 jump_ctrl;
    /* 0x1C */ u8 velocity_calc;
    /* 0x1D */ u8 velocity_enable;
    /* 0x20 */ s32 x_vel;
    /* 0x24 */ s32 x_max;
    /* 0x28 */ s16 x_acc;
    /* 0x2A */ s16 x_dec;
    /* 0x2C */ s16 x_dir;
    /* 0x30 */ s32 jump_vel;
    /* 0x34 */ s32 jump_max;
    /* 0x38 */ s16 jump_acc;
    /* 0x3A */ s16 jump_dec;
    /* 0x3C */ s16 jump_dir;
    /* 0x40 */ s32 z_vel;
    /* 0x44 */ s32 z_max;
    /* 0x48 */ s16 z_acc;
    /* 0x4A */ s16 z_dec;
    /* 0x4C */ s16 z_dir;
    /* 0x4E */ s16 mass;
    /* 0x50 */ s16 HitBy;
} EXTheromove;

/* The AI extension of a computer-controlled hero (HeroInfo.hero_ai, 0x44
 * bytes). */
typedef struct _EXTbotai {
    /* 0x00 */ s32 EXTid;
    /* 0x04 */ EXTnode Extend;
    /* 0x0C */ NAS *pTargetNas;
    /* 0x10 */ s32 TargetPlayer;
    /* 0x14 */ SLONG_XYZ TargetXYZ;
    /* 0x20 */ u16 AImode;
    /* 0x22 */ u16 AIaborted_mode;
    /* 0x24 */ u16 AItimer1;
    /* 0x26 */ u16 AItimer2;
    /* 0x28 */ u16 AItimer3;
    /* 0x2A */ u16 AIang;
    /* 0x2C */ u32 AIpad;
    /* 0x30 */ u16 AIinitial_delay;
    /* 0x32 */ u16 AIsleep;
    /* 0x34 */ u8 AIforward_left[8];
    /* 0x3C */ u8 AIforward_right[8];
} EXTbotai;

/* A hero animation sequence is a stream of halfwords: the interpreter
 * (ProcessHeroAnim) reads seq[pos] and treats 0x8000 | n as command n (27 of
 * them, some taking halfword operands; the prototype's HEROcmds enum) and
 * anything else as a frame. The leak declares the sequences as
 * `hero_seq NAME[]`. The prototype types it `short`. */
typedef u16 hero_seq;
#define BASH_HAVE_HERO_SEQ

/* A player's hero: Heroes[4] in the engine overlay, set up by InitialiseHeroes.
 * Functions take the player index (the leak's `unsigned int player`). */
typedef struct HeroInfo {
    /* 0x00 */ NAS *hero;               /* from the pool at NasPool, AST index 3 */
    /* 0x04 */ EXTengine *hero_eng;     /* AddExtEngine(nas, 1) */
    /* 0x08 */ subengine *hero_sub;     /* hero_eng->sub */
    /* 0x0C */ EXTengine *hero_shadow;  /* AddExtEngine(nas, 2) */
    /* 0x10 */ EXTengine *hero_powerup; /* AddExtEngine(nas, 3) */
    /* 0x14 */ EXTengine *hero_fx;      /* AddExtEngine(nas, 3) */
    /* 0x18 */ EXTheromove *hero_move;  /* AddExt(nas, 0x54, 0x400000F0) */
    /* 0x1C */ EXTanimator *hero_anim;  /* AllocExt400(nas) */
    /* 0x20 */ EXTbotai *hero_ai;       /* AddExt(nas, 0x44, 0x400000F4) */
    /* 0x24 */ EXTobject *hero_object;
    /* 0x28 */ NAS *hero_harm_Nas;
    /* 0x2C */ u16 hero_mode;           /* SetHeroAction (HeroMode_nums) */
    /* 0x2E */ u16 hero_name;           /* 1-8, selects the HeroSeqTables entry */
    /* 0x30 */ s16 hero_teammate;
    /* 0x32 */ u16 hero_status;
    /* 0x34 */ u16 hero_ctrl;
    /* 0x36 */ s16 hero_health;
    /* 0x38 */ s16 hero_harm_player;
    /* 0x3A */ u16 hero_harm_value;
    /* 0x3C */ u16 hero_harm_fraction;
    /* 0x3E */ u16 hero_harm_flags;
    /* 0x40 */ u16 hero_harm_sfx;
    /* 0x42 */ s16 hero_strength;
    /* 0x44 */ u16 hero_immunity;
    /* 0x46 */ u16 hero_immunity_level;
    /* 0x48 */ u16 hero_hit;
    /* 0x4A */ u16 hero_frozen;
    /* 0x4C */ u16 hero_last_mode;      /* SetHeroAction keeps the previous mode here */
    /* 0x4E */ s16 hero_idle_count;
    /* 0x50 */ s16 hero_score;
    /* 0x52 */ s16 hero_score_displayed;
    /* 0x54 */ u16 hero_pick_delay;
    /* 0x56 */ u16 hero_aseq;           /* SetHeroSeq: index into the character's table */
    /* 0x58 */ u16 hero_pu;
    /* 0x5A */ u16 hero_pu_timer;
    /* 0x5C */ u16 hero_pu_lock;
    /* 0x5E */ u16 hero_pu_action;
    /* 0x60 */ u16 hero_pu_action_timer;
    /* 0x62 */ u16 hero_weapon_count;
    /* 0x64 */ s16 hero_weapon_timer;
    /* 0x66 */ u16 hero_attack_timer;
    /* 0x68 */ u16 hero_attack_delay;
    /* 0x6A */ u16 hero_attack_counter;
} HeroInfo;

/* A level's world data (PreMap.WorldInfo). */
typedef struct WWInf {
    /* 0x00 */ s32 MapDbase;
    /* 0x04 */ char **Anims;
    /* 0x08 */ s16 *LevelDB;
    /* 0x0C */ s32 camera;
    /* 0x10 */ void *Spare1;
    /* 0x14 */ void *Spare2;
    /* 0x18 */ void *Spare3;
    /* 0x1C */ void *Spare4;
} WWInf;

typedef struct TrigLookUp {
    /* 0x00 */ u16 *LUPtab;
    /* 0x04 */ u16 LUPsize;
} TrigLookUp;

/* Each minigame's map data (TANK_PREMAP, POGO_PREMAP, ...). */
typedef struct PreMap {
    /* 0x00 */ s16 *PreLoadDB;
    /* 0x04 */ WWInf *WorldInfo;
    /* 0x08 */ TrigLookUp *LUPinfo;
    /* 0x0C */ void *Do_Not_Use1;
    /* 0x10 */ void *Do_Not_Use2;
    /* 0x14 */ void *Do_Not_Use3;
    /* 0x18 */ void *Do_Not_Use4;
} PreMap;

/* The player's options, saved with the game: volumes in percent, stereo, a pad's vibration. */
typedef struct GameOptionSet {
    /* 0x00 */ s32 music;
    /* 0x04 */ s32 sfx;
    /* 0x08 */ s32 stereo;
    /* 0x0C */ s8 vibrate[4];
} GameOptionSet;
/* GameInfo's last 0x11C bytes (0x8005A684..0x8005A7A0), the adventure's progress: per-level
 * tables of 0x21 bytes. The offsets in the comments and pads are GameInfo's. */
typedef struct AdventureState {
    /* 0x070 */ s32 flag;  /* tested for zero */
    /* 0x074 */ u8 active;          /* in the adventure (not a battle or the demo) */
    /* 0x075 */ u8 creditsDone;     /* set when the end credits finish (HubEndCredits) */
    /* 0x076 */ u8 modeFlags[0x21]; /* per mode: 0x10, 0x80 flags */
    /* 0x097 */ u8 pad97[4];
    /* 0x09B */ u8 aiSkill[4];      /* each player's AI skill, from modeSkill */
    /* 0x09F */ u8 points[4];       /* each player's total; roundPoints is added in */
    /* 0x0A3 */ u8 padA3[4];
    /* 0x0A7 */ u8 rank[4];         /* the players by standing, best first */
    /* 0x0AB */ u8 modeSkill[0x21]; /* per mode: the AI skill level it has reached */
    /* 0x0CC */ u8 roundPoints[4];
    /* 0x0D0 */ GameOptionSet options; /* GameOptions when the game was saved */
    /* 0x0E0 */ s32 stage;           /* how far the adventure is (2 at 25 trophies) */
    /* 0x0E4 */ u8 won[5][0x21];    /* per mode, by award: [0] trophies (CountTrophies); the other four kinds aren't settled */
} AdventureState;
BASH_SIZE_CHECK(AdventureState, 0x11C);

/* GameInfo's 0x18C bytes as one record (the views' fold): each field is the global of the same
 * name at that address (GameMode is .mode, GameHeroes .heroes, ...). The code reads it both ways:
 * by the globals and through a GameState * at GameInfo (or a card's saved copy of it). */
typedef struct GameState {
    /* 0x000 */ s32 bootSlot;  /* retail's boot pointer here, kept for the layout (GameBoot) */
    /* 0x004 */ s32 cheats;
    /* 0x008 */ s32 levelRecIndex;
    /* 0x00C */ s32 frames;
    /* 0x010 */ u32 pause;
    /* 0x014 */ s32 demoTimer;
    /* 0x018 */ char name[8];     /* InitGameState: spaces */
    /* 0x020 */ u8 unk20;
    /* 0x021 */ s8 fps;  /* frames a second (50 in PAL mode); the clocks roll frames into seconds by it */
    /* 0x022 */ u8 pad22[2];
    /* 0x024 */ u16 exitDelay;
    /* 0x026 */ u8 players;
    /* 0x027 */ u8 maxPlayers;
    /* 0x028 */ u8 cup;
    /* 0x029 */ u8 cupRound;
    /* 0x02A */ u8 pad2A;
    /* 0x02B */ u8 pad2B;
    /* 0x02C */ s32 language;
    /* 0x030 */ u16 exitFlags;
    /* 0x032 */ u16 levelFlags;
    /* 0x034 */ s16 mode;
    /* 0x036 */ s8 arena;
    /* 0x037 */ s8 arenaLevel;
    /* 0x038 */ s16 aiLevel;
    /* 0x03A */ u16 battleWins;
    /* 0x03C */ s16 levelLoadModel;
    /* 0x03E */ s16 unk3E;
    /* 0x040 */ s16 pad40;
    /* 0x042 */ s16 cupLeader;
    /* 0x044 */ s16 teamSide[2];
    /* 0x048 */ s16 teamLeader[2];
    /* 0x04C */ u8 heroChoice[4];
    /* 0x050 */ u8 heroes[4];
    /* 0x054 */ s8 teammateChoice[4];
    /* 0x058 */ s8 teammates[4];
    /* 0x05C */ u8 heroCpu[4];             /* a computer player: HeroHooks.HeroBot drives it, no rumble */
    /* 0x060 */ u8 winner[2];
    /* 0x062 */ u8 warpRoom;
    /* 0x063 */ s8 gateway;
    /* 0x064 */ s32 returnToHub;
    /* 0x068 */ s32 demo;
    /* 0x06C */ s32 teams;
    /* 0x070 */ AdventureState adventure;
} GameState;
/* Word i of an extension whose fields after the header are all words (the PS1's word index, 3 being the first), and one
 * that holds a pointer as its first field. */
#define EXT_W(e, i) (((s32 *)((u8 *)(e) + sizeof(EXT)))[(i) - 3])
#define EXT_P(e, i) (*(void **)((u8 *)(e) + sizeof(EXT)))
BASH_SIZE_CHECK(GameState, 0x18C);
extern GameState GameInfoState;
extern void (*GameBoot)(void *);
/* GameState has no pointers, so it keeps the PS1 layout: the byte offsets into it and the card's saved copies still hold. */
#define GameInfo ((u8 *)&GameInfoState)
#define GAME (&GameInfoState)
#define GamePause (*(s32 *)&GameInfoState.pause)
#define GameBattleWins (*(s16 *)&GameInfoState.battleWins)
#define GameTeams (&GameInfoState.teams)
#define GameCheats (GameInfoState.cheats)
#define LevelRecIndex (GameInfoState.levelRecIndex)
#define GameFrames (GameInfoState.frames)
#define GameDemoTimer (GameInfoState.demoTimer)
#define GameExitDelay (GameInfoState.exitDelay)
#define GamePlayers (GameInfoState.players)
#define GameMaxPlayers (GameInfoState.maxPlayers)
#define GameCup (GameInfoState.cup)
#define GameCupRound (GameInfoState.cupRound)
#define GameLanguage (GameInfoState.language)
#define GameExitFlags (GameInfoState.exitFlags)
#define GameLevelFlags (GameInfoState.levelFlags)
#define GameMode (GameInfoState.mode)
#define GameArena (GameInfoState.arena)
#define GameArenaLevel (GameInfoState.arenaLevel)
#define GameAiLevel (GameInfoState.aiLevel)

/* PC: a Battle on a level's crystal map, with its crystal challenge's rules for everyone in it (docs/PORT.md, Battle's crystal
 * levels): Battle's level flag, 1, with a crystal challenge's, 0x80. The level select sets it (LevelSelectInput). */
#define LEVEL_CRYSTAL 0x80
static inline s32 crystal_battle(void) {
    return (GameLevelFlags & (LEVEL_CRYSTAL | 1)) == (LEVEL_CRYSTAL | 1);
}

/* The level's flags for what asks which kind of challenge it is, how it's won and what follows it: a crystal Battle is a Battle. */
static inline u16 challenge_flags(void) {
    return crystal_battle() ? GameLevelFlags & ~LEVEL_CRYSTAL : GameLevelFlags;
}

/* Whether the level's crystal rules are for this player: in the Adventure player 1 and a teammate, and in a Battle everyone. */
static inline s32 crystal_rules_for(s32 hero) {
    return (GameLevelFlags & LEVEL_CRYSTAL)
           && (crystal_battle() || hero == 0 || (GameInfoState.teams != 0 && hero == 1));
}

void crystal_note(const char *rule, s32 player);

/* The same for a rule the Adventure has for people and not the computer. */
static inline s32 crystal_rules_for_person(s32 hero) {
    return (GameLevelFlags & LEVEL_CRYSTAL) && (crystal_battle() || GameInfoState.heroCpu[hero] == 0);
}
#define LevelLoadModel (GameInfoState.levelLoadModel)
#define GameCupLeader (GameInfoState.cupLeader)
#define GameTeamSide (GameInfoState.teamSide)
#define GameTeamLeader (GameInfoState.teamLeader)
#define GameHeroChoice (GameInfoState.heroChoice)
#define GameHeroes (GameInfoState.heroes)
#define GameTeammateChoice (GameInfoState.teammateChoice)
#define GameTeammates (GameInfoState.teammates)
#define GameHeroCpu (GameInfoState.heroCpu)
#define GameWinner (GameInfoState.winner)
#define GameWarpRoom (GameInfoState.warpRoom)
#define GameGateway (GameInfoState.gateway)
#define GameReturnToHub (GameInfoState.returnToHub)
#define GameDemo (GameInfoState.demo)
#define GameAdventure (GameInfoState.adventure)

/* Each minigame's level hooks (TANKSpecifics, POGOSpecifics, ...). */
typedef struct LevSpec {
    /* 0x00 */ void (*LevelPreInit)(void);
    /* 0x04 */ void (*LevelInit)(void);
    /* 0x08 */ void (*LevelRestartInit)(void);
    /* 0x0C */ void (*LevelRoutine)(void);
    /* 0x10 */ void (*LevelExit)(void);
    /* 0x14 */ void (*EarliestTriggers)(void);
    /* 0x18 */ void (*PostTriggers)();
    /* 0x1C */ void (*SpecTriggerFunc)();
    /* 0x20 */ s32 (*OnOffWindowTest)(); /* the return type is not recorded */
    /* 0x24 */ s32 (*GetContour)(EXTengine *);
    /* 0x28 */ void (*FinishQuick)(void);
} LevSpec;

/* Each minigame's shell settings (tank_shell_info, POGO_shell_info, ...): the
 * second pointer of the engine's per-world record, after the PreMap. */
typedef struct shell_setup {
    s32 pools[3]; /* prims_init */
} shell_setup;

/* A level's files (file_group_TANKDESERT, ...): the engine's table at
 * 0x800A0030 points at one per mode. group is an entry of the exe's file
 * groups table (0x80050010); files a list of {model slot, mdl entry, tex
 * entry} words ending in zeros (Tank's), loaded after the group. */
typedef struct FileGroup {
    /* 0x00 */ s32 first;   /* its first file in the archive */
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 size;    /* bytes */
} FileGroup;
extern FileGroup FileGroups[];

/* A model a file group loads (the games' XxxFiles lists, a NULL dbase ends one): its bank
 * record and its model's and textures' archive entries. */
typedef struct GroupFile {
    /* 0x00 */ struct obj_dbase *dbase;
    /* 0x04 */ file *file;
    /* 0x08 */ file *textureFile;
} GroupFile;

typedef struct file_group_load_info {
    /* 0x00 */ FileGroup *group;
    /* 0x04 */ GroupFile *files;
} file_group_load_info;

/* HitSfx: the hit sounds by kind, four of each (PlaySfx of one at random). */
typedef struct {
    s32 hit[4];
    s32 hit6[4];
    s32 other[4];
    s32 crate[4];
} HitSfxTable;

#endif /* BASH_NAS_H */
