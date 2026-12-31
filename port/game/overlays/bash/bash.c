#include "common.h"
#include "bash/engine.h"
#include "bash/bash_ovl.h"
#include "bash/bash.h"
#include "bash/xtras.h"

/* the exe's data the tables point at, not declared in the headers yet */

/* rodata: the strings (const arrays keep their retail order; see data2c.py) */
const char BashAnimBreathe[] = "BREATHE";
const char BashAnimMedium[] = "MEDIUM";
const char BashAnimHit[] = "HIT";
const char BashAnimDie[] = "DIE";
const char BashAnimJump[] = "JUMP";
const char BashAnimAttack[] = "ATTACK";
const char BashAnimPickup[] = "PICKUP";
const char BashAnimHold[] = "HOLD";
const char BashAnimHoldSlow[] = "HOLD_SLOW";
const char BashAnimHoldThrow[] = "HOLD_THROW";
const char BashAnimTauntA[] = "TAUNT_A";
const char BashAnimSlide[] = "SLIDE";

/* data, in address order */
u16 BashJungleAiSkill[10] = { 5, 2, 1, 1, 0x18, 0x1A, 0x1C, 0x10, 0x10, 0x20 };
u16 BashJungleAiSkillAlt[10] = { 7, 4, 1, 1, 0x1C, 0x1C, 0x1C, 0x10, 0x10, 0x20 };
u16 BashJungleAiTeamSkill[6] = { 1, 0x10, 0x20, 1, 0x10, 0x20 };
u16 BashJungleAiHumanRoundTweak[12] = { 8, 0x10, 0x18, 7, 0xE, 0x15, 6, 0xC, 0x13, 5, 0xA, 0x10 };
u16 BashJungleAiBotTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 2, 0x10, 0x10, 0x10, 2 };
u16 BashJungleAiHumanTweak[10] = { 0x10, 0x12, 0x18, 0x1A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 };
u16 BashSpaceAiSkill[10] = { 0x13, 0xE, 0xA, 5, 0x18, 0x1C, 0x20, 9, 9, 0x20 };
u16 BashSpaceAiSkillAlt[10] = { 0x13, 0xE, 0xA, 5, 0x18, 0x1C, 0x20, 9, 9, 0x20 };
u16 BashSpaceAiTeamSkill[6] = { 1, 0x10, 0x20, 1, 0x10, 0x20 };
u16 BashSpaceAiHumanRoundTweak[12] = { 0xE, 0x15, 0x1C, 0xC, 0x13, 0x19, 0xA, 0xF, 0x15, 8, 0xD, 0x12 };
u16 BashSpaceAiBotTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 2, 0x10, 0x10, 0x10, 2 };
u16 BashSpaceAiHumanTweak[10] = { 0xC, 0xD, 0x12, 0x13, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 };
u16 BashSnowAiSkill[10] = { 0x1B, 0x17, 0x13, 0xF, 0x1C, 0x1E, 0x20, 0x20, 0x20, 0x20 };
u16 BashSnowAiSkillAlt[10] = { 0x1B, 0x17, 0x13, 0xF, 0x20, 0x1C, 0x20, 0x20, 0x20, 0x20 };
u16 BashSnowAiTeamSkill[6] = { 1, 0x10, 0x20, 1, 0x10, 0x20 };
u16 BashSnowAiHumanRoundTweak[12] = { 0x14, 0x1A, 0x20, 0x11, 0x17, 0x1C, 0xE, 0x13, 0x18, 0xC, 0x10, 0x14 };
u16 BashSnowAiBotTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 2, 2, 0x10, 0x10, 2 };
u16 BashSnowAiHumanTweak[10] = { 0x10, 0x12, 0x18, 0x1A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 };
u16 BashDrainsAiSkill[10] = { 0x1C, 0x18, 0x14, 0x10, 0x14, 0x1A, 0x1C, 0x10, 0x10, 0x1C };
u16 BashDrainsAiSkillAlt[10] = { 0x1C, 0x18, 0x14, 0x10, 0x1C, 0x1C, 0x1C, 0x10, 0x10, 0x20 };
u16 BashDrainsAiTeamSkill[6] = { 1, 0x10, 0x1C, 1, 0x10, 0x1C };
u16 BashDrainsAiHumanRoundTweak[12] = { 0x14, 0x1A, 0x20, 0x11, 0x17, 0x1C, 0xE, 0x13, 0x18, 0xC, 0x10, 0x14 };
u16 BashDrainsAiBotTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 2, 0x10, 0x10, 0x10, 2 };
u16 BashDrainsAiHumanTweak[10] = { 0x10, 0x12, 0x18, 0x1A, 0x20, 0x20, 0x20, 0x10, 0x10, 0x20 };
hero_seq CRA_BA_seq_slide[6] = {
    0, 0x8007, 0x17, 0x4500, 0x8000, 0,
};
hero_seq CRA_BA_seq_die[10] = {
    0, 0x8007, 0x20, 0x4400, 0x8018, 0xC, 0x441F, 0x8004, 0x13, 0,
};
hero_seq CRA_BA_seq_pickup[8] = {
    0, 0x800A, 0xF, 0x8007, 0xB, 0x4202, 0x8004, 0xF,
};
hero_seq CRA_BA_seq_hold[6] = {
    0, 0x8007, 0x14, 0x4280, 0x8000, 0,
};
hero_seq CRA_BA_seq_hold_slow[16] = {
    0, 0x8007, 7, 0x4380, 0x8008, 0xA, 0x8007, 0xC, 0x4387, 0x8008, 0xB, 0x8007, 5, 0x4393, 0x8000,
    0,
};
hero_seq CRA_BA_seq_hold_throw[18] = {
    0, 0x8007, 2, 0x4300, 0x8003, 0x12, 0x8007, 6, 0x4301, 0x8008, 0x10, 0x8003, 0x13, 0x8007, 7,
    0x4310, 0x8004, 7,
};
hero_seq COC_BA_seq_slide[6] = {
    0, 0x8007, 0x20, 0x4400, 0x8000, 0,
};
hero_seq COC_BA_seq_die[10] = {
    0, 0x8007, 0x15, 0x4580, 0x8018, 0x14, 0x4594, 0x8004, 0x13, 0,
};
hero_seq COC_BA_seq_pickup[8] = {
    0, 0x800A, 0x41, 0x8007, 0xC, 0x4201, 0x8004, 0xF,
};
hero_seq COC_BA_seq_hold[6] = {
    0, 0x8007, 0x14, 0x4380, 0x8000, 0,
};
hero_seq COC_BA_seq_hold_slow[16] = {
    0, 0x8007, 9, 0x4300, 0x8008, 0x3C, 0x8007, 0xB, 0x4309, 0x8008, 0x3D, 0x4314, 0x4315, 0x8000,
    0, 0,
};
hero_seq COC_BA_seq_hold_throw[18] = {
    0, 0x8007, 2, 0x4280, 0x8003, 0x12, 0x8007, 6, 0x4281, 0x8008, 0x42, 0x8003, 0x13, 0x8007, 8,
    0x4296, 0x8004, 7,
};
hero_seq BRO_BA_seq_slide[6] = {
    0, 0x8007, 0x20, 0x4500, 0x8000, 0,
};
hero_seq BRO_BA_seq_die[10] = {
    0, 0x8007, 0x23, 0x4400, 0x8018, 5, 0x4422, 0x8004, 0x13, 0,
};
hero_seq BRO_BA_seq_pickup[8] = {
    0, 0x800A, 0xA5, 0x8007, 0xD, 0x4201, 0x8004, 0xF,
};
hero_seq BRO_BA_seq_hold[6] = {
    0, 0x8007, 0x18, 0x4280, 0x8000, 0,
};
hero_seq BRO_BA_seq_hold_slow[14] = {
    0, 0x8008, 0xA0, 0x8007, 0xC, 0x4300, 0x8008, 0xA1, 0x8007, 0xC, 0x430B, 0x8000, 0, 0,
};
hero_seq BRO_BA_seq_hold_throw[16] = {
    0, 0x4380, 0x8003, 0x12, 0x4381, 0x800B, 0x8008, 0xA6, 0x8003, 0x13, 0x4382, 0x8007, 0xA,
    0x4383, 0x8004, 0,
};
hero_seq CTX_BA_seq_slide[6] = {
    0, 0x8007, 0x20, 0x4080, 0x8000, 0,
};
hero_seq CTX_BA_seq_die[10] = {
    0, 0x8007, 0x15, 0x4580, 0x8018, 0xF, 0x4594, 0x8004, 0x13, 0,
};
hero_seq CTX_BA_seq_pickup[8] = {
    0, 0x800A, 0x73, 0x8007, 8, 0x4300, 0x8004, 0xF,
};
hero_seq CTX_BA_seq_hold[6] = {
    0, 0x8007, 0x18, 0x4280, 0x8000, 0,
};
hero_seq CTX_BA_seq_hold_slow[14] = {
    0, 0x8008, 0x6E, 0x8007, 0xC, 0x4400, 0x8008, 0x6F, 0x8007, 0xC, 0x440B, 0x8000, 0, 0,
};
hero_seq CTX_BA_seq_hold_throw[16] = {
    0, 0x4380, 0x8003, 0x12, 0x4381, 0x800B, 0x8008, 0x74, 0x8003, 0x13, 0x4382, 0x8007, 0xA,
    0x4383, 0x8004, 0,
};
hero_seq DNG_BA_seq_slide[6] = {
    0, 0x8007, 0x1F, 0x4500, 0x8000, 0,
};
hero_seq DNG_BA_seq_die[10] = {
    0, 0x8007, 0x1F, 0x4480, 0x8018, 0xD, 0x449E, 0x8004, 0x13, 0,
};
hero_seq DNG_BA_seq_pickup[8] = {
    0, 0x800A, 0x109, 0x8007, 0x10, 0x4401, 0x8004, 0xF,
};
hero_seq DNG_BA_seq_hold[6] = {
    0, 0x8007, 0x16, 0x4280, 0x8000, 0,
};
hero_seq DNG_BA_seq_hold_slow[14] = {
    0, 0x8008, 0x104, 0x8007, 0xC, 0x430B, 0x8008, 0x105, 0x8007, 0xC, 0x4300, 0x8000, 0, 0,
};
hero_seq DNG_BA_seq_hold_throw[18] = {
    0, 0x8007, 2, 0x4380, 0x8003, 0x12, 0x8007, 6, 0x4381, 0x8008, 0x10A, 0x8003, 0x13, 0x8007,
    0x14, 0x4388, 0x8004, 0,
};
hero_seq TIN_BA_seq_slide[6] = {
    0, 0x8007, 0x20, 0x4480, 0x8000, 0,
};
hero_seq TIN_BA_seq_die[10] = {
    0, 0x8007, 0x15, 0x4600, 0x8018, 0xF, 0x4614, 0x8004, 0x13, 0,
};
hero_seq TIN_BA_seq_pickup[8] = {
    0, 0x800A, 0x13B, 0x8007, 9, 0x4401, 0x8004, 0xF,
};
hero_seq TIN_BA_seq_hold[6] = {
    0, 0x8007, 0x21, 0x4300, 0x8000, 0,
};
hero_seq TIN_BA_seq_hold_slow[14] = {
    0, 0x8008, 0x136, 0x8007, 0xA, 0x4280, 0x8008, 0x137, 0x8007, 0xA, 0x4289, 0x8000, 0, 0,
};
hero_seq TIN_BA_seq_hold_throw[26] = {
    0, 0x4382, 0x8008, 0x13C, 0x8003, 0x12, 0x4383, 0x4384, 0x4385, 0x4386, 0x8003, 0x13, 0x4387,
    0x4387, 0x4388, 0x4389, 0x438A, 0x4394, 0x4395, 0x4396, 0x4397, 0x4398, 0x4399, 0x439A, 0x8004,
    0,
};
hero_seq KAN_BA_seq_slide[6] = {
    0, 0x8007, 0x20, 0x4500, 0x8000, 0,
};
hero_seq KAN_BA_seq_die[10] = {
    0, 0x8007, 0x17, 0x4280, 0x8018, 0x17, 0x4296, 0x8004, 0x13, 0,
};
hero_seq KAN_BA_seq_pickup[8] = {
    0, 0x800A, 0xD7, 0x8007, 0x10, 0x4301, 0x8004, 0xF,
};
hero_seq KAN_BA_seq_hold[6] = {
    0, 0x8007, 0x15, 0x4380, 0x8000, 0,
};
hero_seq KAN_BA_seq_hold_slow[14] = {
    0, 0x8008, 0xD2, 0x8007, 0xA, 0x4409, 0x8008, 0xD3, 0x8007, 0xA, 0x4400, 0x8000, 0, 0,
};
hero_seq KAN_BA_seq_hold_throw[16] = {
    0, 0x8003, 0x12, 0x8007, 6, 0x4481, 0x8008, 0xD8, 0x8003, 0x13, 0x8007, 0x14, 0x4487, 0x8004, 0,
    0,
};
hero_seq KON_BA_seq_slide[6] = {
    0, 0x8007, 0x17, 0x4500, 0x8000, 0,
};
hero_seq KON_BA_seq_die[10] = {
    0, 0x8007, 0x19, 0x4200, 0x8018, 0xB, 0x4218, 0x8004, 0x13, 0,
};
hero_seq KON_BA_seq_pickup[8] = {
    0, 0x800A, 0x16D, 0x8007, 0xB, 0x430A, 0x8004, 0xF,
};
hero_seq KON_BA_seq_hold[6] = {
    0, 0x8007, 0x18, 0x4380, 0x8000, 0,
};
hero_seq KON_BA_seq_hold_slow[14] = {
    0, 0x8008, 0x168, 0x8007, 0xA, 0x4400, 0x8008, 0x169, 0x8007, 0xA, 0x4409, 0x8000, 0, 0,
};
hero_seq KON_BA_seq_hold_throw[18] = {
    0, 0x4482, 0x8003, 0x12, 0x4483, 0x4484, 0x4485, 0x4486, 0x8008, 0x16E, 0x8003, 0x13, 0x4487,
    0x8007, 0xE, 0x4488, 0x8004, 0,
};
/* the four worlds' shell settings (engine world records 0x0104, 0x0001..0x0003) */
shell_setup bash_shell_info = { { 0xC8, 0x2BC, 0x200 } };
s32 PenguinSteps0[6] = { (s32)0x80110000, 0x40150026, 0x424800B, 0x168011, (s32)0x80004000, 0 };
s32 PenguinSteps1[15] = {
    (s32)0x80110000, 0x4100001A, 0x428800B, 0x48011, (s32)0x800F4119, 0x411D0009, 0x800F,
    0x118011, (s32)0x800F411E, 0x412E0009, 0x800F, 0x68011, (s32)0x8005412F, 0x41350008,
    0x8000,
};
s32 PenguinSteps2[6] = { (s32)0x80110000, 0x4080000E, 0x425800B, 0x288011, (s32)0x8001408D, 0 };
void *PenguinAnimList[5] = { &PenguinSteps0, &PenguinSteps1, &PenguinSteps2, 0, 0 };
ScriptInit PenguinScriptInit = { 0, (void *)&PenguinAnimList, 0x401 };
s16 BashPreLoadDB[6] = { 0x1C, 0x17, 0x1A, 0x18, -1, 0 };
char *BashAnims[12] = {
    (char *)BashAnimBreathe, (char *)BashAnimMedium, (char *)BashAnimHit, (char *)BashAnimDie,
    (char *)BashAnimJump, (char *)BashAnimAttack, (char *)BashAnimPickup, (char *)BashAnimHold,
    (char *)BashAnimHoldSlow, (char *)BashAnimHoldThrow, (char *)BashAnimTauntA, NULL,
};
char *BashAnimsSlide[13] = {
    (char *)BashAnimBreathe, (char *)BashAnimSlide, (char *)BashAnimMedium, (char *)BashAnimHit,
    (char *)BashAnimDie, (char *)BashAnimJump, (char *)BashAnimAttack, (char *)BashAnimPickup,
    (char *)BashAnimHold, (char *)BashAnimHoldSlow, (char *)BashAnimHoldThrow,
    (char *)BashAnimTauntA, NULL,
};
s16 BashLevelDB0[2] = { -1, 0 };
s16 BashLevelDB1[2] = { 0x1B, -1 };
WWInf BashWorldInfo[9] = {
    { 0x24, BashAnims, BashLevelDB0, 1 },
    { 0x22, BashAnims, BashLevelDB0, 1 },
    { 0x26, BashAnimsSlide, BashLevelDB1, 1 },
    { 0x28, BashAnims, BashLevelDB0, 1 },
    { 0x25, BashAnims, BashLevelDB0, 1 },
    { 0x23, BashAnims, BashLevelDB0, 1 },
    { 0x27, BashAnimsSlide, BashLevelDB1, 1 },
    { 0x29, BashAnims, BashLevelDB0, 1 },
    { 0x2A, BashAnims, BashLevelDB0, 1 },
};
GroupFile BashFiles[7] = {
    &HeroModelBank[DB_Font], &DatIndex[605], &DatIndex[604], &HeroModelBank[DB_Loading], &DatIndex[601],
    &DatIndex[600], &HeroModelBank[DB_Interface], &DatIndex[603], &DatIndex[602], &HeroModelBank[DB_Powerups],
    &DatIndex[599], &DatIndex[598], &HeroModelBank[DB_Angel], &DatIndex[597], &DatIndex[596],
    &HeroModelBank[DB_CrateObjects], &DatIndex[595], &DatIndex[594], 0, 0, 0,
};
GroupFile BashSnowFiles[8] = {
    &HeroModelBank[DB_Font], &DatIndex[593], &DatIndex[592], &HeroModelBank[DB_Loading], &DatIndex[589],
    &DatIndex[588], &HeroModelBank[DB_Interface], &DatIndex[591], &DatIndex[590], &HeroModelBank[DB_Powerups],
    &DatIndex[587], &DatIndex[586], &HeroModelBank[DB_Angel], &DatIndex[585], &DatIndex[584],
    &HeroModelBank[DB_CrateObjects], &DatIndex[583], &DatIndex[582], &HeroModelBank[DB_Penguin], &DatIndex[581],
    &DatIndex[580], 0, 0,
};
/* the levels' files: the exe's file group and the model list (the engine's table at 0x800A001C
 * points at modes 0..3's and 0x20's) */
file_group_load_info file_group_JUNGLE = { &FileGroups[28], BashFiles };
file_group_load_info file_group_SNOW = { &FileGroups[27], BashSnowFiles };
file_group_load_info file_group_SPACE = { &FileGroups[28], BashFiles };
file_group_load_info file_group_DRAINS = { &FileGroups[28], BashFiles };
file_group_load_info file_group_BASHMODE20 = { &FileGroups[28], BashFiles };
u16 BashLUPtab[4] = { 3, 0x201, 0x20D, 0x201 };
TrigLookUp BashLUP = { BashLUPtab, 4 };
PreMap BASH_PREMAP = { BashPreLoadDB, BashWorldInfo, &BashLUP };
CrateVelocity BashSnowKickVelMid = { 0x60, 0x80, 0, 2, 0, 0, 0, 0, 0xFFFF, 0, 0 };
CrateVelocity BashSnowKickVelFast = { 0x70, 0x80, 0, 2, 0, 0, 0, 0, 0xFFFF, 0, 0 };
CrateVelocity BashSnowKickVelSlow = { 0x50, 0x80, 0, 2, 0, 0, 0, 0, 0xFFFF, 0, 0 };
CrateVelocity *BashSnowKickVels[10] = {
    (void *)&BashSnowKickVelMid, (void *)&BashSnowKickVelFast, (void *)&BashSnowKickVelFast, (void *)&BashSnowKickVelSlow,
    (void *)&BashSnowKickVelSlow, (void *)&BashSnowKickVelSlow, (void *)&BashSnowKickVelSlow, (void *)&BashSnowKickVelFast,
    (void *)&BashSnowKickVelFast, (void *)&BashSnowKickVelMid,
};
u16 BashSnowRunSpeeds[30] = {
    0, 0, 0, 0x78, 0xB4, 0x50, 0x78, 0xB4, 0x50, 0x78, 0xB4, 0x50, 0x78, 0xB4, 0x50, 0xA0,
    0xB4, 0x50, 0xA0, 0xB4, 0x50, 0xA0, 0xB4, 0x50, 0xA0, 0xB4, 0x50, 0, 0, 0,
};
Ambient_data BashJungleAmbience = { 2, 6, 0x3FC, 0, { 0x3FD, 0x3FE, 0x3FF, 0x400, 0x401, 0x402, 0x403, 0x3FD } };
Ambient_data BashDrainsAmbience = { 4, 8, 0x42E, 0, { 0x42F, 0x430, 0x431, 0x432, 0x433, 0x434, 0x435, 0x42F } };
u16 BashAIRange[10] = { 0x500, 0x400, 0x400, 0x600, 0x600, 0x600, 0x600, 0x400, 0x400, 0x500 };
SLONG_XYZ BashAITargetPoints[16] = {
    { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
    { 0, 0, 0 }, { -0x780, 0, -0x780 }, { 0, 0, -0x780 }, { 0x780, 0, -0x780 },
    { -0x780, 0, 0 }, { 0x780, 0, 0 }, { -0x780, 0, 0x780 }, { 0, 0, 0x780 },
    { 0x780, 0, 0x780 },
};
u16 BashAIHealthWeights[22] = {
    0x64, 0x14, 0xF, 0xA, 8, 5, 4, 3, 3, 2, 2, 1, 1, 1, 0, 0, 0xFFFF, 0xFFFE, 0xFFFC, 0xFFF8,
    0xFFF6, 0,
};
s32 BoingSteps[3] = { (s32)0x80110000, 0x40000026, 0x8003 };
ScriptInit BoingScriptInit = { &BoingSteps, 0, 0x401 };
s16 BashExplodeScales[7][3] = {
    { 0x5000, 0x5000, 0x5000 }, { 0x4000, 0x2000, 0x4000 }, { 0x1800, 0x1000, 0x1800 },
    { 0x800, 0xA00, 0x800 }, { 0x200, 0x200, 0x200 }, { 0, 0, 0 }, { 0, 0, 0 },
};
u16 BashCrateTimer = 0;
u16 BashPickupTimer = 0;
s16 BashUnused0 = 0;
u16 BashRainCount = 0;
u16 BashRainDelay = 0;
u16 BashRainTimer = 0;
s16 BashUnused1 = 0;
s16 BashAIVictim = 0;
u8 BashCrateMix[64] = {0};
u16 BashCrateMixPos = 0;
u16 BashDropPos = 0;
u16 BashFirstCrates = 0;
u16 BashMaxCrates[4] = {0};
u16 BashMaxNitro[4] = {0};
u8 *BashDrainsEdges[4] = {0};
BashCell BashSpaceTiles[8][8] = {0};
BashGridCell BashDropPoints[16][16] = {0};
s32 BashTumblerTimer = 0;
EXTengine *BashPenguinEng = 0;
EXTobject *BashPenguinObj = 0;

/* PC: the hook is s32 (s32, s32) and is only asked whether something was grabbed; a pointer read as an s32 is cut to 32 bits */
static s32 BashGrabHook(s32 idx, s32 arg) {
    return BashHeroGrabObject(idx, (u16)arg) != NULL;
}

void InitialiseBASHFirst(void) {
    GameState *g;
    void **p;
    void **p2;
    void **p3;
    void **p4;
    void *t;

    HeroHooks.KeepInBounds = BASH_KeepInBounds;
    HeroHooks.HeroBot = Bash_HeroBot;
    HeroHooks.HeroExtraEffects = BashHero_ExtraEffects;
    HeroHooks.HeroesTouched = BashHeroesTouched;
    HeroHooks.Hero2ObjectCollision = BashHero2ObjectCollision;
    HeroHooks.HeroGrabObject = BashGrabHook;
    HeroHooks.HeroKickCollision = BashHeroKickCollision;
    HeroHooks.HeroCarryCollision = BashHeroCarryCollision;
    BashCrateList = NULL;
    BashInitCrateHooks();
    CratePickupAst = BashASTIndex(0x206);
    BashSfxEngine = EngineTemplate;
    g = GAME;
    switch (g->mode) {
    case 1:
        AiBotTweakTable = BashSpaceAiBotTweak;
        AiHumanTweakTable = BashSpaceAiHumanTweak;
        AiHumanRoundTweakTable = BashSpaceAiHumanRoundTweak;
        p = &AiSkillTable;
        if (g->teams != 0) {
            t = BashSpaceAiSkillAlt;
        } else {
            t = BashSpaceAiSkill;
        }
        *p = t;
        AiTeamSkillTable = BashSpaceAiTeamSkill;
        if (GameLevelFlags & 0x80) {
            HeroHooks.TestAttack = BashSpacePadHook;
        }
        break;
    case 2:
        AiBotTweakTable = BashSnowAiBotTweak;
        AiHumanTweakTable = BashSnowAiHumanTweak;
        AiHumanRoundTweakTable = BashSnowAiHumanRoundTweak;
        p2 = &AiSkillTable;
        if (g->teams != 0) {
            t = BashSnowAiSkillAlt;
        } else {
            t = BashSnowAiSkill;
        }
        *p2 = t;
        AiTeamSkillTable = BashSnowAiTeamSkill;
        HeroHooks.MoveHero = BashSnowMoveHero;
        break;
    case 3:
        AiBotTweakTable = BashDrainsAiBotTweak;
        AiHumanTweakTable = BashDrainsAiHumanTweak;
        AiHumanRoundTweakTable = BashDrainsAiHumanRoundTweak;
        p3 = &AiSkillTable;
        if (g->teams != 0) {
            t = BashDrainsAiSkillAlt;
        } else {
            t = BashDrainsAiSkill;
        }
        *p3 = t;
        AiTeamSkillTable = BashDrainsAiTeamSkill;
        HeroHooks.TestAttack = BashFirePowerup;
        break;
    case 0x20:
        HeroHooks.TestAttack = BashFirePowerup;
        g->heroes[2] = 9;
        g->heroes[3] = 9;
        break;
    default:
        AiBotTweakTable = BashJungleAiBotTweak;
        AiHumanTweakTable = BashJungleAiHumanTweak;
        AiHumanRoundTweakTable = BashJungleAiHumanRoundTweak;
        p4 = &AiSkillTable;
        if (GameTeams[0] != 0) {
            t = BashJungleAiSkillAlt;
        } else {
            t = BashJungleAiSkill;
        }
        *p4 = t;
        AiTeamSkillTable = BashJungleAiTeamSkill;
        break;
    }
}


void InitialiseBASH(void) {
    GameState *g;
    s32 i;
    s16 a;
    EXTheromove *m;

    Init_Clock(0x140, 0x28, 0);
    g = GAME;
    if (g->levelFlags & 0x40) {
        if (g->teams != 0) {
            switch (g->mode) {
            case 0:
                Set_Clock(0x30, 0x81D0);
                break;
            case 1:
                Set_Clock(0x30, 0x81D0);
                break;
            case 2:
                Set_Clock(0x30, 0x81D0);
                break;
            case 3:
                Set_Clock(0x25, 0x81D0);
                break;
            }
        } else {
            switch (g->mode) {
            case 0:
                Set_Clock(0x45, 0x81D0);
                break;
            case 1:
                Set_Clock(0x40, 0x81D0);
                break;
            case 2:
                Set_Clock(0x40, 0x81D0);
                break;
            case 3:
                Set_Clock(0x30, 0x81D0);
                break;
            }
        }
    } else {
        Set_Clock(0x130, 0x81D0);
    }
    BashCrateTimer = 0;
    BashPickupTimer = 0;
    BashPowerupTimer = 0x1E;
    BashDropPos = 0;
    BashRainCount = 0;
    BashRainDelay = 0;
    BashUnused1 = 0;
    BashRainTimer = (Random(0xA) + 0xA) * 0x1E;
    BashAIVictim = -1;
    BashPenguinEng = NULL;
    BashPenguinObj = NULL;
    BashDrainsEdgePos = Random(0x12);
    BashTumblerTimer = 0x96;
    BashShuffleDropPoints();
    BashSpaceClearTiles();
    MarkHeroesOnGrid();
    for (i = 0; i < 4; i++) {
        a = get_angle(Heroes[i].hero_eng->XYZ.x, Heroes[i].hero_eng->XYZ.z);
        m = Heroes[i].hero_move;
        Heroes[i].hero_eng->xform.rot.vy = a;
        m->facing_angle = a;
        m->forward_angle = a;
    }
    BashDrainsEdges[0] = BashDrainsEdges[1] = BashDrainsEdges[2] = BashDrainsEdges[3] = 0;
    switch (GameMode) {
    case 0:
        World_floor_level = -0x10;
        BashSetCrateMix(8, 8, 0xA, 0xC, 0xA, 3, 3, 0, 0);
        BashDropFirstCrates();
        InitAmbience(&BashJungleAmbience);
        break;
    case 1:
        World_floor_level = -0x10;
        BashSpaceInitTiles();
        BashPowerupTimer = (Random(0xA) + 0xA) * 0x1E;
        HitHooks.break_tile = BashSpaceBreakTile;
        if (GameLevelFlags & 0x80) {
            BashSetCrateMix(6, 7, 8, 8, 0, 0xE, 2, 0, 0);
        } else {
            BashSetCrateMix(0xA, 0xA, 0xC, 0xE, 0xA, 4, 2, 0, 0);
        }
        BashDropFirstCrates();
        break;
    case 2:
        World_floor_level = -0x10;
        HitHooks.hit_shapes2 = BashSnowKickVels;
        HeroHooks.RunSpeeds = BashSnowRunSpeeds;
        BashPowerupTimer = (Random(0xA) + 0xA) * 0x1E;
        BashSetCrateMix(8, 8, 0xA, 0xC, 0xA, 3, 3, 0, 0);
        VelocityCalc = 3;
        for (i = 0; i < 4; i++) {
            Heroes[i].hero_move->velocity_calc = VelocityCalc;
        }
        BashSnowInitHeroMove();
        CreateNAS(0, World_floor_level, 0, 0x1101, 0x11);
        CreateNAS(0, World_floor_level, 0, 0x1102, 0x11);
        BashDropFirstCrates();
        break;
    case 3:
        World_floor_level = 0;
        BashPowerupTimer = Random(0x1E) + 0x1E;
        BashSetCrateMix(6, 6, 6, 6, 0xE, 2, 0, 0, 0);
        BashDropFirstCrates();
        InitAmbience(&BashDrainsAmbience);
        break;
    case 0x20:
        Heroes[2].hero_shadow->flags = 0;
        World_floor_level = -0x10;
        Heroes[3].hero_shadow->flags = 0;
        BashSetCrateMix(8, 8, 0xA, 0xC, 0xA, 3, 3, 0, 0);
        BashDropFirstCrates();
        SetupSceneMarks(((u8 *)MapScene->dbase));
        RenderHook = BashDrawView;
        World_floor_level = 0;
        break;
    }
}

void UpdateBASH(void) {
    s32 i;
    s16 id;
    s16 *p;

    ArenaGridClear();
    BashCountObjects();
    MarkHeroesOnGrid();
    if (HeroesAllOut != 0) {
        if (BashAIVictim == -1) {
            for (i = 0; i < 4; i++) {
                AiPlayerSkill[i].quality = 0x10;
                AiPlayerSkill[i].level = 0x1A;
            }
            p = &BashAIVictim;
            *p = BashAI_PickVictim(0x63);
            id = *p;
            if (id != -1 && id < 4) {
                AiPlayerSkill[id].quality = 0x30;
                AiPlayerSkill[id].level = 8;
            } else {
                BashAIVictim = -1;
            }
        } else if (Heroes[BashAIVictim].hero_status & 0xFA00) {
            BashAIVictim = -1;
        }
    }
    switch (GameMode) {
    case 0:
    case 3:
        DoAmbience();
        BashCrateMaster();
        break;
    case 1:
        BashSpaceMarkHoles();
        BashSpaceTileEdges();
        BashCrateMaster();
        break;
    case 2:
        BashSnowMarkPenguin();
        BashCrateMaster();
        break;
    case 32:
        BashCrateMaster();
        break;
    }
}

void BashSnowMoveHero(s32 arg0) {
    EXTengine *e = Heroes[arg0].hero_eng;
    EXTheromove *m = Heroes[arg0].hero_move;
    s32 step;

    HeroHooks.HeroFacing(arg0);
    HeroApplyJump(arg0);
    if (m->velocity_calc == 3) {
        if (m->x_vel != m->x_max) {
            if (m->x_max != 0) {
                step = m->x_acc;
            } else {
                step = m->x_dec;
            }
            if (Heroes[arg0].hero_eng->XYZ.y < World_floor_level) {
                step = 0x80;
            }
            if (m->x_vel < m->x_max) {
                m->x_vel += step;
                if (m->x_vel > m->x_max) {
                    m->x_vel = m->x_max;
                }
            } else {
                m->x_vel -= step;
                if (m->x_vel < m->x_max) {
                    m->x_vel = m->x_max;
                }
            }
        }
        if (m->z_vel != m->z_max) {
            if (m->z_max != 0) {
                step = m->z_acc;
            } else {
                step = m->z_dec;
            }
            if (Heroes[arg0].hero_eng->XYZ.y < World_floor_level) {
                step = 0x80;
            }
            if (m->z_vel < m->z_max) {
                m->z_vel += step;
                if (m->z_vel > m->z_max) {
                    m->z_vel = m->z_max;
                }
            } else {
                m->z_vel -= step;
                if (m->z_vel < m->z_max) {
                    m->z_vel = m->z_max;
                }
            }
        }
        e->XYZ.z += m->z_vel >> 2;
        e->XYZ.x += m->x_vel >> 2;
    }
}

s32 BashAI_EscapeAngle(s32 arg0) {
    s32 i;
    s32 dx;
    s32 dz;

    for (i = 0; i < 4; i++) {
        if (i != arg0 && !(Heroes[i].hero_status & 0xFA00) && Heroes[i].hero_pu == 0x14) {
            dx = Heroes[arg0].hero_eng->XYZ.x - Heroes[i].hero_eng->XYZ.x;
            dz = Heroes[arg0].hero_eng->XYZ.z - Heroes[i].hero_eng->XYZ.z;
            if (dx * dx + dz * dz < 0x100000) {
                return get_angle(dx, dz);
            }
        }
    }
    if (BashPenguinObj != NULL && BashPenguinObj->status == 3) {
        dx = BashPenguinEng->XYZ.x - Heroes[arg0].hero_eng->XYZ.x;
        dz = BashPenguinEng->XYZ.z - Heroes[arg0].hero_eng->XYZ.z;
        if (dx * dx + dz * dz < 0x240000) {
            return get_angle(-dx, -dz);
        }
    }
    return 0;
}

/* PC: how a computer player uses a crate it's come to, in a crystal Battle, where the crystal rules are for it too: Space Bash's crates
   can't be picked up, so it kicks them, and a kicked power-up crate blows up, so it picks it up, and it opens where it's thrown (in Space
   Bash, where that's no use, it jumps on it, which does nothing) */
static u32 bash_ai_take(void) {
    return crystal_battle() && GameMode == 1 ? 0x8000 : 0x2000;
}

static u32 bash_ai_open(void) {
    return !crystal_battle() ? 0x8000 : GameMode == 1 ? 0x4000 : 0x2000;
}

void BashAI_CheckShot(s32 arg0, s32 arg1, s32 arg2, BashAiState *ai, s32 prev) {
    HeroInfo *base;
    HeroInfo *h;
    HeroInfo *o;
    s32 i;
    s32 best;
    s32 min;
    s32 dx;
    s32 dz;
    s32 d;

    base = Heroes;
    h = base + arg0;
    if (h->hero_weapon_count == 0 || h->hero_attack_timer != 0) {
        return;
    }
    best = -1;
    switch (h->hero_pu) {
    case 0x1C:
        min = 0x51000;
        for (i = 0; i < 4; i++) {
            o = &Heroes[i];
            if (arg0 != i && i != arg1 && !(o->hero_status & 0xFA00)) {
                dx = base[arg0].hero_eng->XYZ.x - o->hero_eng->XYZ.x;
                dz = dx * dx;
                dx = base[arg0].hero_eng->XYZ.z - o->hero_eng->XYZ.z;
                d = dz + dx * dx;
                if (d < min) {
                    best = i;
                    min = d;
                }
            }
        }
        break;
    case 0x1B:
        min = 0x800;
        goto loop2;
    case 0 ... 0x1A:
    default:
        min = 0x800;
    loop2:
        for (i = 0; i < 4; i++) {
            if (i != arg0 && i != arg1) {
                d = angle_diff_abs(arg2, get_angle(Heroes[i].hero_eng->XYZ.x - Heroes[arg0].hero_eng->XYZ.x,
                                                  Heroes[i].hero_eng->XYZ.z - Heroes[arg0].hero_eng->XYZ.z));
                if (d < min) {
                    min = d;
                    best = i;
                }
            }
        }
        break;
    }
    if (best == prev && prev != -1) {
        ai->target = -1;
        ai->unk20 = 1;
        ai->flags |= 0x8000;
    } else if (best != -1 && (GameTeams[0] == 0 || best != arg1)) {
        ai->target = -1;
        ai->unk20 = 1;
        ai->flags |= 0x8000;
    }
}

/* the AI's debug printf format; nothing prints with it in retail. Its place in .rodata is
 * between functions' jump tables, so it is defined here */
const char BashAiDebugFormat[] = "%d ai mode %d target %x player %d angle %x dist %x- %x %x %x %x\n";

void Bash_HeroBot(s32 arg0) {
    EXTbotai *ai;
    u32 *dirs;
    u32 *tbl;
    NAS *nas;
    EXTengine *neng;
    EXTengine *e;
    EXTobject *fux;
    EXTobject *nfux;
    EXTobject *obj;
    PadState *pad;
    s32 mate;
    s32 dist;
    s32 target;
    s32 ang;
    s32 rnd;
    s32 ok;
    s32 dx;
    s32 dz;
    s32 r;
    s32 d;
    s32 tmp;
    s32 i;

    if (GamePause & 0x04000000) {
        return;
    }
    ai = Heroes[arg0].hero_ai;
    if (ai->AIinitial_delay != 0) {
        ai->AIinitial_delay--;
    }
    if (ai->AIsleep != 0) {
        ai->AIsleep--;
    }
    if (ai->AItimer1 != 0) {
        ai->AItimer1--;
    }
    if (ai->AItimer2 != 0) {
        ai->AItimer2--;
    }
    ai->AIpad = 0;
    mate = Heroes[arg0].hero_teammate;
    if (Heroes[arg0].hero_mode == (u16)HeroActHit || Heroes[arg0].hero_mode == (u16)HeroActDead) {
        ai->TargetPlayer = -1;
        ai->AIsleep = 5;
        ai->pTargetNas = NULL;
        ai->AImode = 6;
    }
    neng = NULL;
    dist = 0;
    nas = ai->pTargetNas;
    target = ai->TargetPlayer;
    ang = Heroes[arg0].hero_move->facing_angle;
    rnd = Random(0x100);
    ok = 0;
    if (nas != NULL) {
        if (nas->NASid != 0 && (neng = nas->Engine) != NULL && (fux = (EXTobject *)nas->FUX) != NULL &&
            (fux->status == 1 || fux->status == 4 || fux->status == 5)) {
            ok = 1;
        }
        if (ok) {
            e = Heroes[arg0].hero_eng;
            dx = neng->XYZ.x - e->XYZ.x;
            dz = neng->XYZ.z - e->XYZ.z;
            dist = dx * dx + dz * dz;
            ang = get_angle(dx, dz);
        } else {
            nas = NULL;
            ai->pTargetNas = NULL;
            ai->AImode = 1;
        }
    }
    ok = 0;
    if (target != -1) {
        if (target >= 4) {
            if (target == 6) {
                if (BashPenguinObj->status != 1) {
                    ai->TargetPlayer = -1;
                    target = -1;
                    ai->AImode = 1;
                } else {
                    dx = BashPenguinEng->XYZ.x - Heroes[arg0].hero_eng->XYZ.x;
                    dz = BashPenguinEng->XYZ.z - Heroes[arg0].hero_eng->XYZ.z;
                    dist = dx * dx + dz * dz;
                    ang = get_angle(dx, dz);
                }
            } else {
                dx = BashAITargetPoints[target].x - Heroes[arg0].hero_eng->XYZ.x;
                dz = BashAITargetPoints[target].z - Heroes[arg0].hero_eng->XYZ.z;
                dist = dx * dx + dz * dz;
                ang = get_angle(dx, dz);
            }
        } else {
            if (!(Heroes[target].hero_status & 0xFA00)) {
                ok = 1;
            }
            if (ok) {
                dx = Heroes[target].hero_eng->XYZ.x - Heroes[arg0].hero_eng->XYZ.x;
                dz = Heroes[target].hero_eng->XYZ.z - Heroes[arg0].hero_eng->XYZ.z;
                dist = dx * dx + dz * dz;
                ang = get_angle(dx, dz);
            } else {
                ai->TargetPlayer = -1;
                target = -1;
                ai->AImode = 1;
            }
        }
    }
    BashAI_ScanAhead(arg0);
    switch (ai->AImode) {
    case 21:
        tmp = BashAI_EscapeAngle(arg0);
        if (tmp != 0) {
            u32 *t;

            ang = tmp;
            ai->AImode = 4;
            t = (u32 *)DirPadBits;
            ai->AIang = ang;
            ai->AIpad |= t[(ang >> 9) & 7];
            break;
        }
        if (ai->AIsleep != 0) {
            break;
        }
        if (Heroes[arg0].hero_mode != 2) {
            ai->TargetPlayer = -1;
            ai->AImode = 1;
            ai->AIpad = 0;
            Heroes[arg0].hero_move->forward_speed = 0;
            break;
        }
        for (i = 0; i < 4; i++) {
            if (i != arg0 && Heroes[i].hero_ai->TargetPlayer == arg0) {
                dx = Heroes[i].hero_eng->XYZ.x - Heroes[arg0].hero_eng->XYZ.x;
                dz = Heroes[i].hero_eng->XYZ.z - Heroes[arg0].hero_eng->XYZ.z;
                if (dx * dx + dz * dz < 0x240000) {
                    ai->TargetPlayer = -1;
                    ai->AImode = 1;
                }
            }
        }
        goto steer;
    case 6:
        if (ai->AIsleep != 0) {
            break;
        }
        if (Heroes[arg0].hero_mode != 0) {
            break;
        }
        ai->AIsleep = 5;
        ai->AImode = 7;
        break;
    case 7:
        if (BashAI_HazardAhead(arg0) != 0) {
            ai->AIpad |= 0x100;
            break;
        }
        if (Heroes[arg0].hero_mode != 0) {
            break;
        }
        ai->AItimer2 = 0xB4;
        ai->AIsleep = 0x14;
        ai->TargetPlayer = -1;
        ai->pTargetNas = NULL;
        ai->AImode = 5;
        break;
    case 3:
        if (Heroes[arg0].hero_move->jump_max != 0) {
            goto steer;
        }
        if (nas != NULL) {
            ai->AImode = 2;
            break;
        }
        if (target == -1) {
            ai->AImode = 1;
            break;
        }
        if (target >= 5) {
            ai->AImode = 4;
            break;
        }
        tmp = BashAI_EscapeAngle(arg0);
        if (tmp != 0) {
            ang = tmp;
        }
        if (BashAI_AvoidAhead(arg0) != 0) {
            u32 *t;

            t = (u32 *)DirPadBits;
            ai->AIang = ang;
            ai->AIpad |= t[(ang >> 9) & 7];
            goto done;
        }
        BashAI_CheckShot(arg0, mate, ang, (BashAiState *)ai, target);
        r = HeroTestBox(arg0, 0x40);
        if (r == target) {
            ai->TargetPlayer = -1;
            ai->AImode = 1;
            ai->AIpad |= 0x8000;
        } else if (r != -1 && (GameTeams[0] == 0 || r != mate) &&
                   (Heroes[r].hero_object != NULL || !(rnd & 0x10))) {
            ai->AIpad |= 0x8000;
        }
        fux = BashHeroObjectAhead(arg0, 3);
        if (fux == NULL) {
            u32 *t;

            t = (u32 *)DirPadBits;
            ai->AIang = ang;
            ai->AIpad |= t[(ang >> 9) & 7];
            goto done;
        }
        ((PadState *)Pads)[arg0].lastHeld &= ~0x2000;
        switch (fux->whatami) {
        case 3:
        case 4:
        case 5:
        case 7:
        case 14:
            if ((rnd & 1) == 0) {
                ai->AIpad |= 0x8000;
            } else {
                ai->AIpad |= 0x8000;
            }
            break;
        case 17:
        case 18:
        case 19:
            break;
        default:
            ai->AIpad |= 0x4000;
            break;
        }
        goto steer;
    case 2:
        if (Heroes[arg0].hero_move->jump_max != 0) {
            goto steer;
        }
        if (target != -1) {
            ai->AImode = 3;
            break;
        }
        if (nas == NULL) {
            ai->AImode = 1;
            break;
        }
        if (Heroes[arg0].hero_object != NULL) {
            ai->AImode = 10;
            break;
        }
        tmp = BashAI_EscapeAngle(arg0);
        if (tmp != 0) {
            ang = tmp;
        }
        if (Heroes[arg0].hero_eng->platform == nas->Engine) {
            ai->AImode = 1;
            break;
        }
        if (BashAI_AvoidAhead(arg0) != 0) {
            u32 *t;

            t = (u32 *)DirPadBits;
            ai->AIang = ang;
            ai->AIpad |= t[(ang >> 9) & 7];
            goto done;
        }
        if (OVLG->mode == 3) {
            BashAI_CheckShot(arg0, mate, ang, (BashAiState *)ai, target);
        }
        r = HeroTestBox(arg0, 0x40);
        if (r != target && (Heroes[r].hero_immunity | Heroes[r].hero_frozen) == 0 &&
            (OVLG->teams == 0 || r != mate) && Random(3) == 0) {
            ai->AIpad |= 0x8000;
        }
        fux = BashHeroObjectAhead(arg0, 3);
        if (fux == NULL) {
            u32 *t;

            t = (u32 *)DirPadBits;
            ai->AIang = ang;
            ai->AIpad |= t[(ang >> 9) & 7];
            goto done;
        }
        ((PadState *)Pads)[arg0].lastHeld &= ~0x2000;
        if (((NAS **)fux)[-1] == nas) {
            switch (fux->whatami) {
            case 2:
                ai->AIpad |= bash_ai_open();
                goto steer;
            case 3:
            case 4:
            case 5:
            case 17:
            case 18:
            case 19:
                ai->AImode = 1;
                ai->AIpad |= bash_ai_take();
                goto steer;
            case 7:
            case 14:
                ai->AImode = 1;
                ai->AIpad |= 0x8000;
                goto steer;
            }
        } else if ((nfux = (EXTobject *)nas->FUX) != NULL) {
            if (nfux->whatami == fux->whatami) {
                switch (nfux->whatami) {
                case 2:
                    ai->AIpad |= bash_ai_open();
                    goto steer;
                case 3:
                case 4:
                case 5:
                case 17:
                case 18:
                case 19:
                    ai->AImode = 1;
                    ai->AIpad |= bash_ai_take();
                    goto steer;
                case 7:
                case 14:
                    ai->AImode = 1;
                    ai->AIpad |= 0x8000;
                    goto steer;
                }
            } else {
                switch (fux->whatami) {
                case 2:
                case 3:
                case 4:
                case 5:
                case 7:
                case 14:
                    ai->AImode = 1;
                    ai->AIpad |= 0x8000;
                    goto steer;
                case 17:
                case 18:
                case 19:
                    goto steer;
                }
            }
        } else {
            switch (fux->whatami) {
            case 2:
            case 3:
            case 4:
            case 5:
            case 7:
            case 14:
                ai->AImode = 1;
                ai->AIpad |= 0x8000;
                goto steer;
            case 17:
            case 18:
            case 19:
                goto steer;
            }
        }
        ai->AIpad |= 0x4000;
        goto steer;
    case 4:
        if (target == -1) {
            ai->AImode = 1;
            break;
        }
        tmp = BashAI_EscapeAngle(arg0);
        if (tmp != 0) {
            ang = tmp;
        }
        if (BashAI_AvoidAhead(arg0) != 0) {
            u32 *t;

            t = (u32 *)DirPadBits;
            ai->AIang = ang;
            ai->AIpad |= t[(ang >> 9) & 7];
            goto done;
        }
        BashAI_CheckShot(arg0, mate, ang, (BashAiState *)ai, -1);
        if (dist < 0x4000) {
            r = BashAI_PickVictim(arg0);
            if (r != -1) {
                ai->AImode = 0x15;
                ai->AIsleep = 4;
                ai->TargetPlayer = r;
                ai->AItimer2 = 0x12C;
                ai->AIpad |= 0x1000;
                break;
            }
            ai->AImode = 1;
            ai->TargetPlayer = r;
            ai->pTargetNas = NULL;
        }
        r = HeroTestBox(arg0, 0x40);
        if (r != -1 && (GameTeams[0] == 0 || r != mate)) {
            ai->TargetPlayer = -1;
            ai->AImode = 1;
            ai->AIpad |= 0x8000;
        }
        fux = BashHeroObjectAhead(arg0, 3);
        if (fux == NULL) {
            u32 *t;

            t = (u32 *)DirPadBits;
            ai->AIang = ang;
            ai->AIpad |= t[(ang >> 9) & 7];
            goto done;
        }
        switch (fux->whatami) {
        case 3:
        case 4:
        case 5:
        case 7:
        case 14:
            ai->AIpad |= 0x8000;
            break;
        case 17:
        case 18:
        case 19:
            break;
        default:
            ai->AIpad |= 0x4000;
            break;
        }
        goto steer;
    case 5:
        if (ai->AIsleep != 0) {
            tmp = BashAI_EscapeAngle(arg0);
            if (tmp != 0) {
                ang = tmp;
            }
            if (BashAI_AvoidAhead(arg0) != 0) {
                break;
            }
            BashAI_CheckShot(arg0, mate, ang, (BashAiState *)ai, -1);
            r = HeroTestBox(arg0, 0x40);
            if (r != -1 && (GameTeams[0] == 0 || r != mate)) {
                ai->TargetPlayer = -1;
                ai->AImode = 1;
                ai->AIpad |= 0x8000;
            }
            fux = BashHeroObjectAhead(arg0, 3);
            if (fux != NULL) {
                switch (fux->whatami) {
                case 3:
                case 4:
                case 5:
                case 7:
                case 14:
                    ai->AIpad |= 0x8000;
                    break;
                case 17:
                case 18:
                case 19:
                    break;
                default:
                    ai->AIpad |= 0x4000;
                    break;
                }
            }
            tbl = (u32 *)DirPadBits;
            ang = Heroes[arg0].hero_move->forward_angle + 0x800;
            ang &= 0xFFF;
            ai->AIang = ang;
            ai->AIpad |= tbl[(ang >> 9) & 7];
        } else {
            ai->TargetPlayer = -1;
            ai->pTargetNas = NULL;
            ai->AImode = 1;
        }
        break;
    case 12:
        if (target == -1 || nas != NULL) {
            ai->AImode = 10;
            break;
        }
        if (Heroes[arg0].hero_object == NULL) {
            ai->AImode = 1;
            ai->TargetPlayer = -1;
            ai->pTargetNas = NULL;
            break;
        }
        tmp = BashAI_EscapeAngle(arg0);
        if (tmp != 0) {
            ang = tmp;
        }
        if (BashAI_AvoidAhead(arg0) != 0) {
            u32 *t;

            t = (u32 *)DirPadBits;
            ai->AIang = ang;
            ai->AIpad |= t[(ang >> 9) & 7];
            goto done;
        }
        r = HeroTestBox(arg0, 0x40);
        if (r != -1 && (GameTeams[0] == 0 || r != mate)) {
            ai->AImode = 13;
            ai->AIsleep = 5;
        }
        if (BashHeroObjectAhead(arg0, 3) != NULL) {
            ai->AImode = 13;
            ai->AIsleep = 5;
        }
        if (ai->AIsleep != 0) {
            goto steer;
        }
        d = int_sqrt(dist) >> 6;
        if (ai->AItimer1 != 0) {
            ang += 0x800;
            ang &= 0xFFF;
        } else {
            tmp = BashAIRange[arg0] + ((0x10 - AiPlayerSkill[arg0].level) << 5);
            if (tmp < d) {
                if (d < tmp + 0x100) {
                    ai->AImode = 13;
                    ai->AIsleep = 5;
                }
            } else {
                if (Heroes[arg0].hero_eng->XYZ.x < -0x780 || Heroes[arg0].hero_eng->XYZ.x > 0x780 ||
                    Heroes[arg0].hero_eng->XYZ.z > 0x780 || Heroes[arg0].hero_eng->XYZ.z < -0x780) {
                    if (angle_diff_abs(get_angle(Heroes[arg0].hero_eng->XYZ.x, Heroes[arg0].hero_eng->XYZ.z),
                                      Heroes[arg0].hero_move->forward_angle) > 0x400) {
                        ai->AImode = 13;
                        ai->AIsleep = 5;
                    }
                } else {
                    ang += 0x800;
                    ang &= 0xFFF;
                    ai->AItimer1 = 10;
                }
            }
        }
        obj = Heroes[arg0].hero_object;
        if (obj->whatami == 7 && obj->countdown < (s16)Random(4)) {
            ai->AImode = 13;
            ai->AIsleep = 5;
        }
        goto steer;
    case 13:
        if (Heroes[arg0].hero_weapon_count != 0) {
            if (Heroes[arg0].hero_object == NULL) {
                if (ai->AIsleep != 0) {
                    goto steer;
                }
                if (Heroes[arg0].hero_pu == 0x19 || Heroes[arg0].hero_pu == 0x1B) {
                    if (angle_diff_abs(Heroes[arg0].hero_move->facing_angle + 0x800, ang) < 0x155) {
                        ai->AIpad |= 0x8000;
                    }
                } else {
                    ai->AIpad |= 0x8000;
                }
                goto steer;
            }
        } else if (Heroes[arg0].hero_object == NULL) {
            ai->AImode = 1;
            ai->TargetPlayer = -1;
            ai->pTargetNas = NULL;
            break;
        }
        if (ai->AIsleep == 0) {
            if ((Heroes[arg0].hero_mode == (u16)HeroActHold || Heroes[arg0].hero_mode == (u16)HeroActCarry) &&
                angle_diff_abs(Heroes[arg0].hero_move->facing_angle + 0x800, ang) < 0x155) {
                ai->AIpad |= 0x2000;
            }
        }
    steer:
        dirs = (u32 *)DirPadBits;
        ai->AIang = ang;
        ai->AIpad |= dirs[(ang >> 9) & 7];
        break;
    case 10:
        if (Heroes[arg0].hero_object == NULL) {
            ai->AImode = 1;
        }
        r = BashAI_PickVictim(arg0);
        if (r != -1) {
            ai->TargetPlayer = r;
            ai->pTargetNas = NULL;
            ai->AImode = 12;
        }
        break;
    default:
        ai->AIpad = 0;
        if (Heroes[arg0].hero_object != NULL) {
            ai->AImode = 10;
        }
        if (Heroes[arg0].hero_mode != 0) {
            break;
        }
        if (ai->AIinitial_delay == 0 && ai->AItimer2 == 0 &&
            BashAI_NearestEnemy(arg0) > (AiPlayerSkill[arg0].level << 5) + 0x400) {
            r = BashAI_PickVictim(arg0);
            if (r != -1) {
                ai->AImode = 0x15;
                ai->AIsleep = 4;
                ai->TargetPlayer = r;
                ai->AItimer2 = 0x12C;
                ai->AIpad |= 0x1000;
                break;
            }
        }
        if (GameMode == 3) {
            BashAI_CheckShot(arg0, mate, ang, (BashAiState *)ai, -1);
        }
        if (ai->AIsleep == 0 && BashAI_ChooseTarget(arg0) != 0) {
            if (ai->pTargetNas != NULL) {
                ai->AImode = 2;
            } else {
                ai->AImode = 3;
            }
            ai->AIaborted_mode = 0;
        }
        break;
    }
done:
    pad = &((PadState *)Pads)[arg0];
    set_joypad((u8 *)pad, ai->AIpad);
    pad->angle.w = ai->AIang;
}

void BashAI_ScanAhead(s32 arg0) {
    EXTengine *eng;
    EXTheromove *mv;
    s32 rx;
    s32 rz;
    s32 lx;
    s32 lz;
    s32 dx;
    s32 dz;
    s32 ang;
    s32 c;
    s32 s;
    s32 gx;
    s32 gz;
    s32 id;
    s32 i;
    u8 v;

    eng = Heroes[arg0].hero_eng;
    rx = eng->XYZ.x;
    rz = eng->XYZ.z;
    mv = Heroes[arg0].hero_move;
    dx = sin_cos_table[mv->forward_angle & 0xFFF].unk2 * 15 >> 9;
    ang = mv->forward_angle;
    c = sin_cos_table[(ang + 0x400) & 0xFFF].unk2;
    s = sin_cos_table[(ang + 0x800) & 0xFFF].unk2;
    dz = c * 15 >> 9;
    lx = rx + dx;
    rx = rx - dx;
    lz = rz + dz;
    rz = rz - dz;
    dx = c * 11 >> 7;
    dz = s * 11 >> 7;
    lx += dx;
    lz += dz;
    rx += dx;
    rz += dz;
    dx = c * 256 >> 12;
    dz = s * 256 >> 12;
    id = (arg0 << 5) | 0x80;
    i = 0;
    while ((u32)(lx + 0x7FF) < 0xFFF && lz < 0x800 && lz >= -0x7FF && i < 8) {
        gx = (lx >> 8) + 10;
        gz = 9 - (lz >> 8);
        v = ArenaGrid[gz * 20 + gx].flags;
        if ((v & 0xF0) == id) {
            v &= 0x1F;
        }
        lx += dx;
        lz += dz;
        Heroes[arg0].hero_ai->AIforward_left[i] = v;
        i++;
    }
    for (; i < 8; i++) {
        Heroes[arg0].hero_ai->AIforward_left[i] = 0xFE;
    }
    i = 0;
    while ((u32)(rx + 0x7FF) < 0xFFF && rz < 0x800 && rz >= -0x7FF && i < 8) {
        gx = (rx >> 8) + 10;
        gz = 9 - (rz >> 8);
        v = ArenaGrid[gz * 20 + gx].flags;
        if ((v & 0xF0) == id) {
            v &= 0x1F;
        }
        rx += dx;
        rz += dz;
        Heroes[arg0].hero_ai->AIforward_right[i] = v;
        i++;
    }
    for (; i < 8; i++) {
        Heroes[arg0].hero_ai->AIforward_right[i] = 0xFE;
    }
}

s32 BashAI_AvoidAhead(s32 arg0) {
    EXTbotai *ai;
    u16 w[3];
    s32 i;
    s32 l;
    s32 r;
    s32 a;
    s32 b;
    u16 *p;
    s32 ff;
    s32 fe;

    ai = Heroes[arg0].hero_ai;
    i = 0;
    ff = 0xFF;
    fe = 0xFE;
    p = w;
    for (; i < 3; i++) {
        *p = 0;
        a = ai->AIforward_left[i];
        b = ai->AIforward_right[i];
        l = a & 0x3F;
        r = b & 0x3F;
        if (a == ff || b == ff) {
            *p = ff;
        }
        if (a == fe || b == fe) {
            *p = fe;
        }
        if (l >= 6) {
            if (l < 8) {
                goto setl;
            }
            if (l < 0x16) {
                if (l >= 0x14) {
                setl:
                    *p = ff;
                }
            }
        }
        if (r >= 6) {
            if (r < 8) {
                goto setr;
            }
            if (r < 0x16) {
                if (r >= 0x14) {
                setr:
                    *p = ff;
                }
            }
        }
        p++;
    }
    if (w[0] != 0) {
        if (Heroes[arg0].hero_object != NULL) {
            Heroes[arg0].hero_move->velocity_enable = 0;
            ai->AImode = 0xD;
            return 1;
        }
        if (w[1] != 0 || w[2] != 0) {
            Heroes[arg0].hero_move->forward_angle += 0x31C;
            ai->AIaborted_mode = ai->AImode;
            ai->AImode = 5;
            ai->AIsleep = 0x1E;
            ai->TargetPlayer = -1;
            ai->pTargetNas = NULL;
            return 1;
        }
        Heroes[arg0].hero_move->velocity_enable = 1;
        ai->AIpad |= 0x4000;
    }
    return 0;
}

s32 BashAI_ChooseTarget(s32 player) {
    NAS *bestNas;
    s32 bestHeroScore;
    s32 r;
    s32 bestHero;
    s32 bestCell;
    s32 px;
    s32 mate;
    s32 pz;
    s32 wRnd;
    s32 bestNasScore;
    EXTbotai *ai;
    EXTengine *e;
    EXTengine *he;
    NAS *n;
    EXTobject *f;
    EXTobject *obj;
    u16 wNear;
    u16 wFar;
    u16 wHero;
    s16 wHealth;
    s16 wNas;
    s16 w;
    s32 lvl;
    s32 inv;
    s32 rnd;
    s32 d;
    s32 dh;
    s32 dx;
    s32 dz;
    s32 d2;
    s32 cnt;
    s32 i;
    s32 k;
    s32 wt;

    n = HeadOfObjects;
    bestNas = NULL;
    bestHero = -1;
    bestCell = -1;
    bestHeroScore = 0;
    mate = Heroes[player].hero_teammate;
    he = Heroes[player].hero_eng;
    ai = Heroes[player].hero_ai;
    px = he->XYZ.x;
    pz = he->XYZ.z;
    Random(0x100);
    bestNasScore = 0;
    if (BashAI_NearestEnemy(player) < 0x300) {
        wNear = 0;
        wFar = 8;
    } else {
        wNear = 8;
        wFar = 0;
    }
    r = Random(0x1000);
    if (Heroes[player].hero_weapon_count != 0) {
        wHero = 0xA0;
        switch (Heroes[player].hero_pu) {
        case 0x19:
        case 0x1B:
            wNear = 0;
            wFar = 0xA;
            break;
        case 0x1C:
        default:
            wNear = 0xA;
            wFar = 0;
            break;
        }
    } else {
        wHero = 0;
    }
    wNas = 0x20;
    lvl = AiPlayerSkill[player].level;
    i = Heroes[player].hero_health;
    w = ((lvl - 0x10) * 2) | 1;
    if (i < 0) {
        i = 0;
    }
    if (i > 0x14) {
        i = 0x14;
    }
    inv = 0x10 - lvl;
    wHealth = BashAIHealthWeights[i] + inv * 4;
    if (Heroes[player].hero_pu == 0x14) {
        wHero = 0xA0;
        wNas = 0;
        w = wNear = 0x200;
        wFar = 0;
        wHealth = 0;
    }
    i = 0x180 - inv * 0x10;
    wRnd = i;
    switch (GameMode) {
    case 1:
        if (Random(3) == 0) {
            rnd = (s16)i * wHealth + 0x2000;
        } else {
            rnd = 0;
        }
        break;
    case 2:
        if (Random(4) == 0) {
            rnd = (s16)i * wHealth + 0x3000;
        } else {
            rnd = 0;
        }
        break;
    case 3:
        if (Random(8) == 0) {
            rnd = (s16)i * wHealth + 0x4000;
        } else {
            rnd = 0;
        }
        break;
    default:
        if (Random(6) == 0) {
            rnd = (s16)wRnd * wHealth + 0x4000;
        } else {
            rnd = 0;
        }
        break;
    }
    if (ai->AIinitial_delay != 0) {
        r = Random(0x400);
        w = 0;
        wNear = 0;
        wFar = 0;
    }
    if (n != NULL) {
    do {
        wRnd = wNas;
        wt = wRnd + 8;
        e = n->Engine;
        if (e == NULL) continue;
        f = (EXTobject *)n->FUX;
        if (f == NULL) continue;
        switch (f->whatami) {
        case 1: case 3: case 4: case 5:
            if (f->status != 1) continue;
            dx = px - e->XYZ.x;
            dz = pz - e->XYZ.z;
            d = int_sqrt(dx * dx + dz * dz) >> 6;
            d = (0x1000 - abs(d - r)) * wt;
            cnt = 0;
            for (i = 0; i < 4; i++) {
                if (ai->pTargetNas == n) cnt += 2;
            }
            if (cnt != 0) d >>= cnt;
            if (bestNasScore < d) {
                bestNas = n;
                bestNasScore = d;
            }
            continue;
        case 14:
            if (f->status != 1) continue;
            dx = px - e->XYZ.x;
            dz = pz - e->XYZ.z;
            d2 = int_sqrt(dx * dx + dz * dz) >> 6;
            d = 0x800 - d2;
            if (d < 0) d = 0;
            d *= wNear + wRnd;
            d2 *= wFar | wRnd;
            cnt = 0;
            for (i = 0; i < 4; i++) {
                if (ai->pTargetNas == n) cnt += 2;
            }
            if (cnt != 0) {
                d >>= cnt;
                d2 >>= cnt;
            }
            if (bestNasScore < d) {
                bestNas = n;
                bestNasScore = d;
            }
            if (bestNasScore < d2) {
                bestNas = n;
                bestNasScore = d2;
            }
            continue;
        case 18: case 19: case 25: case 27: case 28:
            dx = px - e->XYZ.x;
            dz = pz - e->XYZ.z;
            d = int_sqrt(dx * dx + dz * dz) >> 6;
            d = abs(d - r) * 0xFA;
            cnt = 0;
            for (i = 0; i < 4; i++) {
                if (ai->pTargetNas == n) cnt += 2;
            }
            if (cnt != 0) d >>= cnt;
            if (bestNasScore < d) {
                bestNas = n;
                bestNasScore = d;
            }
            continue;
        case 2:
            dx = px - e->XYZ.x;
            dz = pz - e->XYZ.z;
            d = int_sqrt(dx * dx + dz * dz) >> 6;
            d = abs(d - r) * 0x190;
            if (Heroes[player].hero_pu != 0) {
                d >>= 8;
            }
            cnt = 0;
            for (i = 0; i < 4; i++) {
                if (ai->pTargetNas == n) cnt += 1;
            }
            if (cnt != 0) d >>= cnt;
            if (bestNasScore < d) {
                bestNas = n;
                bestNasScore = d;
            }
            continue;
        case 17:
            dx = px - e->XYZ.x;
            dz = pz - e->XYZ.z;
            d2 = int_sqrt(dx * dx + dz * dz) >> 6;
            d = 0xE00 - d2;
            if (d < 0) d = 0;
            cnt = 0;
            d *= wNear + wHealth;
            for (i = 0; i < 4; i++) {
                if (ai->pTargetNas == n) cnt += 3;
            }
            if (cnt != 0) d >>= cnt;
            if (bestNasScore < d) {
                bestNas = n;
                bestNasScore = d;
            }
            continue;
        default:
            continue;
        }
    } while ((n = n->Object.Child) != NULL);
    }
    for (i = 0; i < 4; i++) {
        s32 wn = (s16)wNear;
        wRnd = (s16)wHero;
        if (i == player) continue;
        if (OVLG->teams != 0 && i == mate) continue;
        if (Heroes[i].hero_status & 0xFA00) continue;
        do {
            dx = px - Heroes[i].hero_eng->XYZ.x;
            dz = pz - Heroes[i].hero_eng->XYZ.z;
        } while (0);
        if (Heroes[player].hero_pu != 0x14) {
            obj = Heroes[i].hero_object;
            if (obj != NULL) {
                if (OVLG->mode == 1) {
                    if (obj->whatami == 7) {
                        w += 1;
                    } else {
                        w += 5;
                    }
                } else if (obj->whatami == 7) {
                    w += 8;
                } else {
                    w += 0x10;
                }
            } else {
                w = 0;
            }
        }
        if (Heroes[i].hero_mode == 2) {
            w += 0x20;
        }
        d2 = int_sqrt(dx * dx + dz * dz) >> 6;
        dh = 0x800 - d2;
        if (dh < 0) dh = 0;
        dh *= wn + w + wRnd;
        d2 *= wFar - w - wRnd;
        cnt = 0;
        for (k = 0; k < 4; k++) {
            if (ai->TargetPlayer == k) cnt += 6;
        }
        if (cnt != 0) {
            dh >>= cnt;
            d2 >>= cnt;
        }
        if (bestHeroScore < dh) {
            bestHero = i;
            bestHeroScore = dh;
        }
        if (bestHeroScore < d2) {
            bestHero = i;
            bestHeroScore = d2;
        }
    }
    switch (ai->AIaborted_mode) {
    case 2:
        bestNasScore = 0;
        break;
    case 3:
        bestHeroScore = 0;
        break;
    case 4:
        rnd = 0;
        break;
    }
    if (bestNasScore < rnd && bestHeroScore < rnd) {
        d2 = 0;
        for (i = 7; i < 0x10; i++) {
            d = 0x7FFFFF;
            for (k = 0; k < 4; k++) {
                if (k == player) continue;
                dx = BashAITargetPoints[i].x - Heroes[k].hero_eng->XYZ.x;
                dz = BashAITargetPoints[i].z - Heroes[k].hero_eng->XYZ.z;
                if (dx * dx + dz * dz < d) {
                    d = d2;
                }
            }
            if (d2 < d) {
                d2 = d;
                bestCell = i;
            }
        }
        ai->TargetPlayer = bestCell;
        ai->pTargetNas = NULL;
        return 1;
    }
    if (bestHeroScore < bestNasScore) {
        ai->pTargetNas = bestNas;
        ai->TargetPlayer = -1;
        return 1;
    }
    if (bestHeroScore > 0x14) {
        ai->TargetPlayer = bestHero;
        ai->pTargetNas = NULL;
        return 1;
    }
    return 0;
}

s32 BashAI_PickVictim(s32 arg0) {
    s32 i;
    s32 sum;
    s32 r;
    s32 mate;

    mate = Heroes[arg0].hero_teammate;
    sum = 0;
    for (i = 0; i < 4; i++) {
        if (i != arg0 && i != mate && !(Heroes[i].hero_status & 0xFA00)) {
            sum += AiPlayerSkill[i].quality;
        }
    }
    if (BashPenguinObj != NULL && (u32)arg0 < 4 && BashPenguinObj->status == 1) {
        if (Random(10) == 0) {
            return 6;
        }
    }
    if (sum == 0) {
        return -1;
    }
    r = Random(sum);
    sum = 0;
    for (i = 0; i < 4; i++) {
        if (i != arg0 && i != mate && !(Heroes[i].hero_status & 0xFA00)) {
            sum += AiPlayerSkill[i].quality;
            if (r < sum) {
                return i;
            }
        }
    }
    return -1;
}

void FinishBashLevel(void) {
    HeroInfo *h;
    s32 i;
    s32 best;
    s32 max;

    max = 0;
    best = -1;
    for (i = 0; i < 4; i++) {
        h = &Heroes[i];
        if (!(h->hero_status & 0xFA00) && max < h->hero_health) {
            max = h->hero_health;
            best = i;
        }
    }
    if (best != -1) {
        for (i = 0; i < 4; i++) {
            h = &Heroes[i];
            if (!(h->hero_status & 0xFA00) && i != best) {
                HeroTakeHit(i, 0, -1, 0x1000, 0);
            }
        }
    }
}

s32 BashAI_NearestEnemy(s32 arg0) {
    HeroInfo *base;
    HeroInfo *o;
    HeroInfo *h;
    EXTengine *a;
    EXTengine *b;
    s32 i;
    s32 dx;
    s32 dz;
    s32 d;
    s32 min;

    GameState *g;
    s32 mate;
    s32 r;

    mate = Heroes[arg0].hero_teammate;
    min = 0x7FFFFF;
    i = 0;
    g = GAME;
    base = Heroes;
    h = &Heroes[arg0];
    for (i = 0; (u16)i < 4; i++) {
        if ((u16)i != arg0 && (g->teams == 0 || (u16)i != mate)) {
            o = (HeroInfo *)((u8 *)base + (u16)i * sizeof(HeroInfo));
            if (!(o->hero_status & 0xFA00)) {
                a = h->hero_eng;
                b = o->hero_eng;
                dx = a->XYZ.x - b->XYZ.x;
                dz = a->XYZ.z - b->XYZ.z;
                d = dx * dx + dz * dz;
                if (d < min) {
                    min = d;
                }
            }
        }
    }
    if (min != 0x7FFFFF) {
        r = int_sqrt(min) >> 6;
    } else {
        r = 0;
    }
    return r;
}

void BashSetCrateMix(u16 arg0, u16 arg1, u16 arg2, u16 arg3, u16 arg4, u16 arg5,
                   u16 arg6, u16 arg7, u16 arg8) {
    s32 i;
    s32 k;
    s32 b;
    u16 c;
    u8 t;

    BashMaxNitro[3] = arg1 * arg6 / 16 + 1;
    BashMaxNitro[2] = arg2 * arg6 / 16 + 1;
    BashMaxNitro[1] = arg3 * arg6 / 16 + 1;
    BashMaxNitro[0] = arg3 * arg6 / 16 + 1;
    BashFirstCrates = arg0;
    BashMaxCrates[3] = arg1;
    BashMaxCrates[2] = arg2;
    BashMaxCrates[0] = BashMaxCrates[1] = arg3;
    arg4 *= 4;
    arg5 *= 4;
    c = arg6 * 4;
    arg7 *= 4;
    arg8 *= 4;
    k = 0;
    for (i = 0; i < arg4; i++) {
        BashCrateMix[k++] = 4;
    }
    for (i = 0; i < arg5; i++) {
        BashCrateMix[k++] = 5;
    }
    for (i = 0; i < c; i++) {
        BashCrateMix[k++] = 6;
    }
    for (i = 0; i < arg7; i++) {
        BashCrateMix[k++] = 1;
    }
    for (i = 0; i < arg8; i++) {
        BashCrateMix[k++] = 2;
    }
    for (i = 0; i < 600; i++) {
        k = Random(0x40);
        b = Random(0x40);
        t = BashCrateMix[k];
        BashCrateMix[k] = BashCrateMix[b];
        BashCrateMix[b] = t;
    }
    BashCrateMixPos = Random(0x20) + 0x14;
}

void BashCrateMaster(void) {
    u32 n;
    s32 left;
    BashGridCell *c;
    s32 pu;
    s32 i;
    s32 s;
    s32 r;
    s32 z;
    u8 **pp;
    BashEdgeSub *sub;

    if (OVLG->exitFlags & 0x801) {
        return;
    }
    if (BashCrateTimer != 0) {
        BashCrateTimer--;
    } else {
        if (CrateCounts[0] < BashMaxCrates[HeroesInPlay - 1]) {
            n = BashMaxCrates[HeroesInPlay - 1];
            left = n - CrateCounts[0];
            r = 4;
            if ((u16)n < 4) {
                r = n;
            }
            if (left < r) {
                pu = Random(left) + 1;
                BashCrateTimer = Random(20) + 8;
            } else {
                pu = r;
                BashCrateTimer = Random(10) + 2;
            }
            BashDropCrates(pu);
        } else {
            BashCrateTimer = Random(40) + 5;
        }
    }
    if (BashRainTimer != 0) {
        BashRainTimer--;
    }
    if (PickupCounts[0] < 3) {
        if (BashPickupTimer != 0) {
            BashPickupTimer--;
        } else {
            c = (BashGridCell *)BashFindDropPoint(&BashDropPos);
            if (c != NULL) {
                CreateNAS(c->x, World_floor_level, c->z, 0x20C, 0x11);
            }
            BashPickupTimer = Random(30) + 10;
        }
    }
    if (GameMode != 3) {
        if (BashRainCount != 0) {
            if (BashRainDelay != 0) {
                BashRainDelay--;
            } else {
                c = BashDropPoints[0];
                c += Random(256);
                s = (c->x >> 8) + 10;
                z = 9 - (c->z >> 8);
                if (ArenaGrid[z * 20 + s].flags < 16) {
                    CreateNAS(c->x, -0x800, c->z, 0x20C, 0x11);
                    BashRainCount--;
                    BashRainDelay = Random(4) + 2;
                }
            }
        } else if (BashRainTimer == 0) {
            if (PickupCounts[0] < 5) {
                BashRainCount = Random(4) + 6;
                BashRainTimer = (Random(20) + 30) * 30;
            } else {
                BashRainTimer = 60;
            }
        }
    }
    if (GameMode == 1 || GameMode == 2) {
        if (BashPowerupTimer != 0) {
            BashPowerupTimer--;
        } else if (PickupCounts[18] + PickupCounts[19] + PickupCounts[20] + PickupCounts[21] == 0) {
            pu = Random(4) + 18;
            for (i = 0; i < 4; i++) {
                if (Heroes[i].hero_pu == pu) {
                    pu = 0;
                }
            }
            if (pu != 0) {
                c = BashDropPoints[0];
                c += Random(256);
                s = (c->x >> 8) + 10;
                z = 9 - (c->z >> 8);
                if (ArenaGrid[z * 20 + s].flags == 0) {
                    switch (pu) {
                    case 18:
                        CreateNAS(c->x, -0x800, c->z, 0x208, 0x11);
                        BashPowerupTimer = (Random(10) + 10) * 30;
                        break;
                    case 19:
                        CreateNAS(c->x, -0x800, c->z, 0x209, 0x11);
                        BashPowerupTimer = (Random(10) + 10) * 30;
                        break;
                    case 20:
                        CreateNAS(c->x, -0x800, c->z, 0x20A, 0x11);
                        BashPowerupTimer = (Random(10) + 10) * 30;
                        break;
                    case 21:
                        CreateNAS(c->x, -0x800, c->z, 0x20B, 0x11);
                        BashPowerupTimer = (Random(10) + 10) * 30;
                        break;
                    }
                }
            }
        } else {
            BashPowerupTimer = (Random(10) + 5) * 30;
        }
    }
    if (GameMode == 3) {
        if (BashPowerupTimer != 0) {
            BashPowerupTimer--;
        } else if (CrateCounts[2] == 0) {
            s = (Random(12) << 8) - 0x580;
            BashDrainsEdges[0] = BashSpawnEdge(-s, -0x700, 1, 0);
            BashDrainsEdges[1] = BashSpawnEdge(s, 0x600, 1, 0);
            BashDrainsEdges[2] = BashSpawnEdge(-0x700, s, 0, 1);
            BashDrainsEdges[3] = BashSpawnEdge(0x600, -s, 0, 1);
            s = Random(4);
            pp = BashDrainsEdges;
            for (i = 0; i < 4; i++, pp++) {
                if (*pp != NULL) {
                    sub = ((BashEdgeObj *)*pp)->edge;
                    if (sub != NULL) {
                        if (i == s) {
                            sub->unk24 = BashDrainsEdgeCrates[BashDrainsEdgePos];
                            BashDrainsEdgePos++;
                            BashDrainsEdgePos %= 18;
                        } else {
                            sub->unk24 = 17;
                        }
                    }
                }
            }
        }
    }
    if (OVLG->mode == 0 && (OVLG->levelFlags & 0x80)) {
        if (BashTumblerTimer != 0) {
            BashTumblerTimer--;
        } else {
            if (!(OVLG->exitFlags & 0x801)) {
                CreateNAS(0, 0, 0, 0x1107, 0x11);
            }
            BashTumblerTimer = Random(90) + 30;
        }
    }
}

void BashDropCrates(u16 arg0) {
    s32 i;
    BashPair *p;
    s32 t;
    s32 c;
    s32 a;
    s32 b;

    for (i = 0;; i++) {
        if (i >= arg0) {
            return;
        }
        p = BashFindDropPoint(&BashDropPos);
        if (p != NULL) {
            a = p->a;
            b = p->b;
            c = BashCrateMix[BashCrateMixPos];
            BashCrateMixPos = (BashCrateMixPos + 1) & 0x3F;
            t = c;
            if (t == 6) {
                if (!(OVLG->levelFlags & 0x80) || OVLG->mode != 1) {
                    if (CrateCounts[6] >= BashMaxNitro[HeroesInPlay - 1]) {
                        t = 4;
                    }
                }
            }
            if (OVLG->mode == 3 && t == 4) {
                t = 3;
            }
            CreateCrate(a, 0, b, t, -1);
        }
    }
}

void BashShuffleDropPoints(void) {
    s32 i;
    s32 j;
    s32 x;
    s32 z;
    s32 n;
    s32 tx;
    s32 tz;

    if (GameMode == 3) {
        for (i = 0; i < 16; i++) {
            z = i * 256 - 0x780;
            for (j = 0; j < 16; j++) {
                x = j * 256 - 0x780;
                if ((u32)(i - 2) >= 12) {
                    z = Random(11) * 256 - 0x580;
                }
                if ((u32)(j - 2) >= 12) {
                    x = Random(11) * 256 - 0x580;
                }
                BashDropPoints[i][j].x = x;
                BashDropPoints[i][j].z = z;
            }
        }
        n = 0;
    } else {
        for (i = 0; i < 16; i++) {
            z = i * 256 - 0x780;
            for (j = 0; j < 16; j++) {
                x = j * 256 - 0x780;
                BashDropPoints[i][j].x = x;
                BashDropPoints[i][j].z = z;
            }
        }
        n = 0;
    }
    do {
        i = Random(16);
        j = Random(16);
        tx = Random(16);
        tz = Random(16);
        x = BashDropPoints[i][j].x;
        z = BashDropPoints[i][j].z;
        BashDropPoints[i][j].x = BashDropPoints[tx][tz].x;
        BashDropPoints[i][j].z = BashDropPoints[tx][tz].z;
        BashDropPoints[tx][tz].x = x;
        BashDropPoints[tx][tz].z = z;
        n++;
    } while (n < 0x258);
}

BashPair *BashFindDropPoint(u16 *arg0) {
    BashGridCell *best;
    BashGridCell *cell;
    u16 bestn;
    u16 tries;
    u16 besti;
    s32 i;
    s32 x;
    s32 z;
    s32 xlo;
    s32 xhi;
    s32 zlo;
    s32 zhi;
    u16 n;

    cell = BashDropPoints[0];
    bestn = 9;
    tries = 9;
    i = *arg0;
    best = cell = &cell[i];
    besti = i;
    i++;
    i &= 0xFF;
    x = (cell->x >> 8) + 10;
    z = 9 - (cell->z >> 8);
    do {
        while (ArenaGrid[z * 20 + x].flags != 0) {
            if (i == *arg0) {
                return NULL;
            }
            cell = BashDropPoints[0];
            cell = &cell[i];
            i++;
            i &= 0xFF;
            x = (cell->x >> 8) + 10;
            z = 9 - (cell->z >> 8);
        }
        xhi = x;
        xlo = x;
        zhi = z;
        zlo = z;
        if (x > 0) {
            xlo = x - 1;
        }
        if (x < 19) {
            xhi = x + 1;
        }
        if (z > 0) {
            zlo = z - 1;
        }
        if (z < 19) {
            zhi = z + 1;
        }
        n = ArenaGrid[zlo * 20 + xlo].flags != 0;
        if (ArenaGrid[zlo * 20 + x].flags != 0) {
            n++;
        }
        if (ArenaGrid[zlo * 20 + xhi].flags != 0) {
            n++;
        }
        if (ArenaGrid[z * 20 + xlo].flags != 0) {
            n++;
        }
        if (ArenaGrid[z * 20 + xhi].flags != 0) {
            n++;
        }
        if (ArenaGrid[zhi * 20 + xlo].flags != 0) {
            n++;
        }
        if (ArenaGrid[zhi * 20 + x].flags != 0) {
            n++;
        }
        if (ArenaGrid[zhi * 20 + xhi].flags != 0) {
            n++;
        }
        if (n == 0) {
            *arg0 = i;
            return (BashPair *)cell;
        }
        if (n < bestn) {
            bestn = n;
            best = cell;
            besti = i;
        }
        if (i == *arg0) {
            return NULL;
        }
        cell = BashDropPoints[0];
        cell = &cell[i];
        i++;
        i &= 0xFF;
        x = (cell->x >> 8) + 10;
        z = 9 - (cell->z >> 8);
        if (--tries == 0xFFFF) {
            break;
        }
    } while (1);
    *arg0 = besti;
    return (BashPair *)best;
}

void BashSpaceInitTiles(void) {
    s32 j;
    s32 i;
    BashCell *p;
    subengine *obj;
    u16 *id;
    s16 v;
    BashCell *base;
    BashCell *base2;
    s32 x;
    s32 z;
    s32 off;
    s32 colOff;

    z = 0;
    x = 0;
    obj = (subengine *)((u8 *)MapScene->subs);
    primpool_init(200);
    if (obj != NULL) {
        base = BashSpaceTiles[0];
        do {
            id = (u16 *)model_entry_data(obj->u6C.dbase, obj->entity);
            if ((u16)(*id - 10) < 78) {
                v = *id;
                i = 7 - (s16)(v % 10);
                j = (s16)(v / 10) - 1;
                p = (BashCell *)((u8 *)base + i * sizeof(BashCell) + j * sizeof(BashSpaceTiles[0]));
                p->obj = obj;
                sub_use_quad_model((u8 *)obj);
                obj->flags |= 0x1000000;
            }
            if (*(s16 *)id == 10) {
                x = obj->XYZ.x;
                z = obj->XYZ.z;
            }
            obj = obj->next;
        } while (obj != NULL);
    }
    if (x | z) {
        obj = (subengine *)((u8 *)MapScene->subs);
        if (obj != NULL) {
            do {
                if (*(s16 *)model_entry_data(obj->u6C.dbase, obj->entity) == 5) {
                    j = obj->XYZ.x - x;
                    i = obj->XYZ.z - z;
                    j = (j + 0x80) >> 9;
                    i = ((i + 0x80) >> 9) + 7;
                    obj->flags = (obj->flags | 0x1000000) & ~0x8000;
                    BashSpaceTiles[j][i].obj2 = obj;
                }
                obj = obj->next;
            } while (obj != NULL);
        }
    }
    i = 0;
    base2 = BashSpaceTiles[0];
    for (colOff = 0; i < 8; i++, colOff += sizeof(BashCell)) {
        for (j = 0, off = colOff; j < 8; j++, off += sizeof(BashSpaceTiles[0])) {
            p = (BashCell *)((u8 *)base2 + off);
            obj = p->obj;
            if (obj != NULL) {
                p->flag = obj->entity;
                p->flags = 0;
            } else {
                p->flag = 0;
                p->flags |= 0x100;
            }
        }
    }
}

void BashSpaceTileEdges(void) {
    s32 i;
    s32 j;
    subengine *obj;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            obj = BashSpaceTiles[i][j].obj2;
            if (obj != NULL) {
                obj->flags &= ~0x8000;
                if (BashSpaceTiles[i][j].flag != 0) {
                    if (i > 0 && BashSpaceTiles[i - 1][j].flag == 0) {
                        obj->flags |= 0x01008000;
                    }
                    if (i < 7 && BashSpaceTiles[i + 1][j].flag == 0) {
                        obj->flags |= 0x01008000;
                    }
                    if (j > 0 && BashSpaceTiles[i][j - 1].flag == 0) {
                        obj->flags |= 0x01008000;
                    }
                }
            }
        }
    }
}

void PlotSnowGlint(NAS *nas) {
    EXTengine *eng;
    subengine *sub;
    SnowGlint *g;
    s32 i;

    eng = nas->Engine;
    if (eng != NULL) {
        sub = eng->sub;
        g = FindExtension(nas, 0x20000002);
        if (g != NULL && sub != NULL) {
            i = 0;
            do {
                if (g->on[i] == 0) {
                    if (g->timer[i] != 0) {
                        g->timer[i]--;
                        sub->flags &= 0xFFFF7FFF;
                    } else {
                        sub->XYZ.x = Random(0xF00) - 0x780;
                        sub->XYZ.z = Random(0xF00) - 0x780;
                        sub->flags |= 0x8000;
                        g->timer[i] = Random(3);
                        g->on[i] = 1;
                    }
                } else {
                    if (g->timer[i] != 0) {
                        g->timer[i]--;
                    } else {
                        g->timer[i] = Random(0xF);
                        g->on[i] = 0;
                    }
                }
                sub = sub->next;
                i++;
            } while (sub != NULL);
        }
    }
}

void PlotBashPenguin(NAS *nas) {
    EXTengine *eng;
    EXTanimator *anim;
    EXTobject *fux;
    s32 t;
    s32 r;
    s32 ang;
    s32 d;

    eng = nas->Engine;
    if (eng == NULL) {
        return;
    }
    anim = FindExtension(nas, 0x400);
    if (anim != NULL) {
        fux = (EXTobject *)nas->FUX;
        if (fux != NULL) {
            switch (fux->status) {
            case 0:
                if (GameExitFlags & 0x801) {
                    goto stop;
                }
                fux->status = 1;
                fux->can_do |= 0xA;
                eng->xform.rot.vy = 0xE3;
                eng->XYZ.x = 0;
                eng->XYZ.z = 0;
                RunNasAnim(nas);
                break;
            case 2:
                if (GameExitFlags & 0x801) {
                    GotoLinkAnim(anim, 0);
                    goto stop;
                }
                if (RunNasAnim(nas) == 8) {
                    fux->status = 3;
                    nas->UserInfo.user1 = 0x800;
                    PlaySfx(0x427, &eng->sfx, &eng->XYZ, 0x1000, 0x1E00, 0);
                }
                break;
            case 3:
                if (GameExitFlags & 0x801) {
                    /* a value-returning call: keeps it from being cross-jumped into case 2's */
                    GotoLinkAnim(anim, 0);
                    goto stop;
                }
                t = nas->UserInfo.user1;
                if (t > 0) {
                    r = (sin_cos_table[(t - 0x400) & 0xFFF].unk2 * 3) >> 3;
                    if (r > 0x500) {
                        r = 0x500;
                    }
                    nas->UserInfo.user1 = t - 4;
                    d = ((0x500 - abs(r)) >> 6) + 0x28;
                    ang = (nas->UserInfo.user2 + d) & 0xFFF;
                    nas->UserInfo.user2 = ang;
                    eng->XYZ.x = (r * sin_cos_table[(ang - 0x400) & 0xFFF].unk2) >> 12;
                    eng->XYZ.z = (r * sin_cos_table[ang].unk2) >> 12;
                    eng->sub->entity = 0x2002;
                } else {
                    GotoLinkAnim(anim, 2);
                    fux->status = 0;
                    fux->will_do &= 0xFFF5;
                    if (eng->sfx != NULL) {
                        StopSfx(eng->sfx);
                    }
                    RunNasAnim(nas);
                }
                BashPenguinPush(eng);
                eng->xform.rot.vy += 0x1C7;
                break;
            case 4:
                eng->xform.rot.vy = 0xE3;
                RunNasAnim(nas);
                break;
            case 1:
            default:
                if (GameExitFlags & 0x801) {
                stop:
                    fux->status = 4;
                    if (eng->sfx != NULL) {
                        StopSfx(eng->sfx);
                    }
                    break;
                }
                if (fux->will_do & 2) {
                    fux->status = 2;
                    fux->countdown = 0x3C;
                    GotoLinkAnim(anim, 1);
                    PlaySfx(0x426, NULL, NULL, 0x1000, 0x1E00, 0);
                    BashRainCount = 0;
                    BashRainTimer += 0x258;
                }
                RunNasAnim(nas);
                break;
            }
        }
    }
    eng->xform.dirty = 1;
}

void BashSnowMarkPenguin(void) {
    s32 lo, hi;
    u32 x, z;
    u32 xhi, zhi;

    lo = 8;
    hi = 12;
    for (x = lo; (s32)x < hi; x++) {
        for (z = lo; (s32)z < hi; z++) {
            ArenaGrid[z * 20 + x].flags = 0xF0;
        }
    }
    x = ((BashPenguinEng->XYZ.x - 0x80) >> 8) + 10;
    z = 9 - ((BashPenguinEng->XYZ.z - 0x80) >> 8);
    xhi = ((BashPenguinEng->XYZ.x + 0x80) >> 8) + 10;
    zhi = 9 - ((BashPenguinEng->XYZ.z + 0x80) >> 8);
    if (x < 20) {
        if (z < 20) {
            ArenaGrid[z * 20 + x].flags |= 0x40;
        }
        if (zhi < 20) {
            ArenaGrid[zhi * 20 + x].flags |= 0x40;
        }
    }
    if (xhi < 20) {
        if (z < 20) {
            ArenaGrid[z * 20 + xhi].flags |= 0x40;
        }
        if (zhi < 20) {
            ArenaGrid[zhi * 20 + xhi].flags |= 0x40;
        }
    }
}

void BashPenguinPush(EXTengine *self) {
    FlagRecord *rec;
    FlagRecord *r;
    s32 etop;
    s32 ebot;
    EXTengine *eng;
    NAS *nas;
    EXTobject *obj;
    s32 i;
    s32 radius;
    s32 top;
    s32 bot;
    s32 dx;
    s32 dz;
    s32 rr;
    s32 dist;
    s32 ang;

    rec = FindCollisionBox(self, 0x400);
    i = 0;
    if (rec == NULL) {
        return;
    }
    radius = rec->radius;
    top = self->XYZ.y + rec->dy;
    bot = self->XYZ.y + rec->height;
    for (; i < 4; i++) {
        if (!(Heroes[i].hero_status & 0xF800)) {
            eng = Heroes[i].hero_eng;
            if (eng != NULL) {
                r = FindCollisionBox(eng, 0x40);
                if (r == NULL) {
                    continue;
                }
                etop = eng->XYZ.y + r->dy;
                ebot = eng->XYZ.y + r->height;
                if (bot < etop && ebot < top) {
                    dx = eng->XYZ.x - self->XYZ.x;
                    dz = eng->XYZ.z - self->XYZ.z;
                    rr = r->radius;
                    rr += radius;
                    dist = dx * dx + dz * dz;
                    rr *= rr;
                    if (dist < rr) {
                        Heroes[i].hero_move->reactive_angle = get_angle(self->XYZ.x, self->XYZ.z);
                        Heroes[i].hero_move->reactive_speed = 0x60;
                        HeroTakeHit(i, NULL, -1, 0x8005, 0x446);
                    }
                }
            }
        }
    }
    for (nas = HeadOfSolids; nas != NULL; nas = nas->Solid.Child) {
        if (!(nas->Class & 0x200)) {
            continue;
        }
        eng = nas->Engine;
        if (eng == NULL || eng == self) {
            continue;
        }
        r = FindCollisionBox(eng, 0x40);
        if (r == NULL) {
            continue;
        }
        etop = eng->XYZ.y + r->dy;
        ebot = eng->XYZ.y + r->height;
        if (bot < etop && ebot < top) {
            dx = eng->XYZ.x - self->XYZ.x;
            dz = eng->XYZ.z - self->XYZ.z;
            rr = r->radius;
            rr += radius;
            dist = dx * dx + dz * dz;
            if (dist < rr * rr) {
                ang = get_angle(-dx, -dz);
                dist = int_sqrt(dist) >> 6;
                dist = rr - dist;
                eng->XYZ.x -= (dist * sin_cos_table[(ang - 0x400) & 0xFFF].unk2) >> 12;
                eng->XYZ.z -= (dist * sin_cos_table[ang & 0xFFF].unk2) >> 12;
                obj = FindExtension(nas, 0x1000);
                if (obj != NULL) {
                    if (obj->can_do & 8) {
                        obj->player = 6;
                        obj->will_do |= 8;
                    }
                    if (obj->can_do & 2) {
                        obj->player = 6;
                        obj->will_do |= 2;
                    }
                }
            }
        }
    }
}

void InitTumbler(NAS *nas) {
    EXTengine *eng;
    EXTmotion *mot;
    EXTobject *obj;
    subengine *sub;
    NAS *puff;

    eng = nas->Engine;
    if (eng != NULL) {
        sub = eng->sub;
        sub->u6C.dbase = MapScene->dbase;
        eng->sub->entity = 0x200A;
        eng->flags &= 0xFFFF7FFF;
        eng->XYZ = MapPoints[8].pos;
        eng->xform.order = 1;
        eng->xform.hasScale = 1;
        eng_add_subs_n(eng, 1);
        sub = sub->next;
        if (sub != NULL) {
            sub->u6C.dbase = MapScene->dbase;
            sub->entity = 0x2001;
            sub->flags |= 0x40008041;
            sub->xform.hasScale = 1;
            sub->scale = 0xB00;
        }
        puff = BashSpawnPuff(&MapPoints[8].pos);
        if (puff != NULL) {
            AppendExtension((NAS *)nas, (NAS *)puff);
        }
        obj = (EXTobject *)AddObject(nas);
        if (obj != NULL) {
            nas->FUX = (EXT *)obj;
            obj->status = 1;
            obj->whatami = 6;
        }
        mot = AddMotion(nas);
        if (mot != NULL) {
            mot->Xvel = 0x80;
            mot->Xmax = 0x80;
            mot->Yvel = 0xA0;
            mot->Ymax = 0xA0;
            mot->Ydec = 6;
            mot->Xacc = 0;
            mot->Xdec = 0;
            mot->Yacc = 0;
            mot->Ydir = 0xFF;
        }
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void PlotTumbler(NAS *nas) {
    EXTengine *eng;
    subengine *sub;
    EXTmotion *move;
    EXTobject *obj;
    NAS *child;
    EXTengine *ceng;
    s32 hero;
    s32 dy;

    eng = nas->Engine;
    if (eng == NULL) {
        return;
    }
    sub = eng->sub;
    move = FindExtension(nas, 0x800);
    if (move == NULL) {
        return;
    }
    obj = (EXTobject *)nas->FUX;
    if (obj == NULL) {
        return;
    }
    switch (nas->UserInfo.status) {
    case 1:
        hero = 0;
        if (crystal_battle()) {
            /* PC: in a Battle the idol's wrath is for anyone still in */
            s32 in[4], n = 0, i;

            for (i = 0; i < 4; i++) {
                if (!(Heroes[i].hero_status & 0xFA00)) {
                    in[n++] = i;
                }
            }
            if (n != 0) {
                hero = in[Random(n)];
            }
        } else if (GameTeams[0] != 0) {
            hero = Random(2);
            if (Heroes[hero].hero_status & 0xFA00) {
                hero = Heroes[hero].hero_teammate;
                if (hero == -1) {
                    hero = 0;
                }
            } else {
                goto spawn;
            }
        }
        if (Heroes[hero].hero_status & 0xFA00) {
            PlayHitEffect(&eng->XYZ.x, (HitInfo *)obj, 1);
            KillTriggerNas(nas);
            return;
        }
    spawn:
        crystal_note("idol", hero);
        BashTumblerAim((BashTumbler *)eng, move, hero);
        child = CreateNAS(eng->XYZ.x, eng->XYZ.y, eng->XYZ.z, 0x1108, 0x11);
        if (child != NULL) {
            ceng = child->Engine;
            if (ceng != NULL) {
                ceng->xform.rot.vy = eng->xform.rot.vy;
            }
        }
        eng->flags |= 0x8000;
        nas->UserInfo.status = 2;
        PlaySfx(0x409, NULL, &eng->XYZ, 0x1000, 0x1E00, 0);
        return;
    case 2:
        if (GravitateNas(nas) != 0) {
            eng->XYZ.y += 0x20;
            CrateCollide(eng, 0, -1, 0);
            eng->XYZ.y -= 0x20;
            PlayHitEffect(&eng->XYZ.x, (HitInfo *)obj, 0);
            KillTriggerNas(nas);
            return;
        }
        if (CrateCollide(eng, 0, obj->player, 1) != 0) {
            eng->XYZ.y += 0x80;
            PlayHitEffect(&eng->XYZ.x, (HitInfo *)obj, 1);
            KillTriggerNas(nas);
            return;
        }
        sub = sub->next;
        if (sub != NULL) {
            dy = ApplyContour(eng);
            sub->XYZ.y = -dy;
            dy = 0x1000 - dy;
            if (dy < 0x10) {
                dy = 0x10;
            }
            sub->xform.scale.vx = dy;
            sub->xform.scale.vy = dy;
            sub->xform.scale.vz = dy;
        }
        return;
    case 9:
        KillNAS(nas);
        return;
    default:
        if (nas->Family.Child == NULL) {
            nas->UserInfo.status = 1;
        }
        return;
    }
}

void BashGivePowerup(s32 arg0, u16 arg1) {
    HeroInfo *h2;
    HeroInfo *base2;

    crystal_note("power-up", arg0);
    (&Heroes[arg0])->hero_pu = arg1;
    (&Heroes[arg0])->hero_weapon_count = 1;
    (&Heroes[arg0])->hero_status |= 0x10;
    switch (arg1) {
    case 25:
        (&Heroes[arg0])->hero_powerup->sub->entity = 0x200B;
        (&Heroes[arg0])->hero_weapon_count = 2;
        break;
    case 27:
        (&Heroes[arg0])->hero_powerup->sub->entity = 0x200F;
        (&Heroes[arg0])->hero_weapon_count = 3;
        break;
    default:
        base2 = Heroes;
        h2 = base2 + arg0;
        h2->hero_powerup->sub->entity = 0x200C;
        h2->hero_weapon_count = 1;
        break;
    }
    switch (arg1) {
    case 25:
        PlaySfx(0x438, NULL, NULL, 0x1000, 0x1E00, 0);
        break;
    case 27:
        PlaySfx(0x437, NULL, NULL, 0x1000, 0x1E00, 0);
        break;
    default:
        PlaySfx(0x439, NULL, NULL, 0x1000, 0x1E00, 0);
        break;
    }
}

s32 BashFirePowerup(s32 arg0) {
    HeroInfo *h;
    PadState *p;
    NAS *n;

    HeroInfo *ht;
    PadState *pt;

    ht = Heroes;
    h = &ht[arg0];
    if (h->hero_weapon_count != 0) {
        pt = (PadState *)Pads;
        p = &pt[arg0];
        if (p->dir & 0x8000) {
            if (h->hero_attack_timer != 0) {
                p->lastDir &= ~0x8000;
            } else {
            RoundWinner = arg0;
            switch (h->hero_pu) {
            case 0x19:
                n = CreateNAS(h->hero_eng->XYZ.x, h->hero_eng->XYZ.y, h->hero_eng->XYZ.z, 0x1103, 0x11);
                if (n != NULL) {
                    n->UserInfo.user1 = arg0;
                    h->hero_attack_timer = 0x14;
                    h->hero_weapon_timer = 0x1E;
                    h->hero_weapon_count -= 1;
                }
                break;
            case 0x1B:
                n = CreateNAS(h->hero_eng->XYZ.x, h->hero_eng->XYZ.y, h->hero_eng->XYZ.z, 0x1104, 0x11);
                if (n != NULL) {
                    n->UserInfo.user1 = arg0;
                    h->hero_attack_timer = 0x14;
                    h->hero_weapon_timer = 0x1E;
                    h->hero_weapon_count -= 1;
                }
                break;
            case 0x1C:
                n = CreateNAS(h->hero_eng->XYZ.x, h->hero_eng->XYZ.y, h->hero_eng->XYZ.z, 0x1105, 0x11);
                if (n != NULL) {
                    n->UserInfo.user1 = arg0;
                    h->hero_attack_timer = 0x28;
                    h->hero_weapon_timer = 0x3C;
                    h->hero_weapon_count -= 1;
                }
                break;
            default:
                return 0;
            }
            }
        } else {
            return 0;
        }
    }
    return 0;
}

s32 BashMissileHitTest(s32 x, s32 y, s32 z, u16 size, s32 skip, u16 mask) {
    s32 ret;
    u32 i;
    EXTengine *eng;
    NAS *nas;
    EXTobject *obj;
    FlagRecord *rec;
    s32 top;
    s32 bot;
    s32 dx;
    s32 dz;
    s32 rr;
    s32 dist;

    ret = -1;
    for (i = 0; i < 4; i++) {
        if (skip == i) {
            continue;
        }
        if (Heroes[i].hero_status & 0xFA00) {
            continue;
        }
        eng = Heroes[i].hero_eng;
        if (eng == NULL) {
            continue;
        }
        rec = FindCollisionBox(eng, 0x40);
        if (rec == NULL) {
            continue;
        }
        top = eng->XYZ.y + rec->dy + size;
        bot = eng->XYZ.y + rec->height - size;
        if (y < top && bot < y) {
            dx = eng->XYZ.x - x;
            dist = dx * dx;
            dz = eng->XYZ.z - z;
            dist += dz * dz;
            rr = rec->radius + size;
            rr *= rr;
            if (dist < rr) {
                ret = i;
            }
        }
    }
    for (nas = HeadOfSolids; nas != NULL; nas = nas->Solid.Child) {
        if (!(nas->Class & 0x200)) {
            continue;
        }
        eng = nas->Engine;
        if (eng == NULL) {
            continue;
        }
        rec = FindCollisionBox(eng, 0x40);
        if (rec == NULL) {
            continue;
        }
        top = eng->XYZ.y + rec->dy + size;
        bot = eng->XYZ.y + rec->height - size;
        if (y < top && bot < y) {
            dx = eng->XYZ.x - x;
            dist = dx * dx;
            dz = eng->XYZ.z - z;
            dist += dz * dz;
            rr = rec->radius + size;
            rr *= rr;
            if (dist < rr) {
                obj = FindExtension(nas, 0x1000);
                if (obj != NULL && (obj->can_do & mask)) {
                    obj->player = skip;
                    obj->will_do |= mask;
                }
                if (ret != -1) {
                    ret = -1;
                }
            }
        }
    }
    return ret;
}

void InitBash8way(NAS *nas) {
    EXTengine *eng;
    EXTmotion *mot;
    subengine *sub;

    eng = nas->Engine;
    if (eng != NULL) {
        nas->UserInfo.user1 = RoundWinner;
        nas->UserInfo.user2 = Heroes[RoundWinner].hero_move->facing_angle;
        eng_add_subs_n(eng, 7);
        sub = eng->sub;
        eng->xform.order = 0;
        for (; sub != NULL; sub = sub->next) {
            sub->xform.order = 0;
            sub->u6C.dbase = &HeroModelBank[DB_Powerups];
            sub->entity = 0x200E;
        }
        mot = AddMotion(nas);
        if (mot != NULL) {
            mot->Xvel = 0x20;
            mot->Xmax = 0xA0;
            mot->Xacc = 8;
            mot->Ymax = 0x80;
            mot->Xdec = 0;
            mot->Yvel = 0;
            mot->Yacc = 1;
            mot->Ydec = 0;
            mot->Ydir = 0;
        }
        eng->XYZ.y -= 0xE0;
        PlaySfx(0x43C, NULL, &eng->XYZ, 0x1000, 0x1E00, 0);
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void PlotBash8way(NAS *nas) {
    EXTengine *eng;
    EXTmotion *mot;
    subengine *sub;
    s32 dead;
    s32 ang;
    s32 a;
    s32 speed;
    s32 t;
    s32 x, y, z;
    s32 kind;

    eng = nas->Engine;
    if (eng != NULL) {
        dead = 1;
        kind = 0x19;
        mot = FindExtension(nas, 0x800);
        if (mot != NULL) {
            mot->Xvel += mot->Xacc;
            if (mot->Xvel > mot->Xmax) {
                mot->Xvel = mot->Xmax;
            }
            mot->Yvel += mot->Yacc;
            if (mot->Yvel > mot->Ymax) {
                mot->Yvel = mot->Ymax;
            }
            ang = nas->UserInfo.user2;
            sub = eng->sub;
            speed = mot->Xvel;
            for (; sub != NULL; ang += 0x200, sub = sub->next, ang &= 0xFFF) {
                if (sub->flags != 0) {
                    a = (ang - 0x400) & 0xFFF;
                    sub->XYZ.x -= (speed * sin_cos_table[a].unk2) >> 12;
                    sub->XYZ.z -= (speed * sin_cos_table[ang & 0xFFF].unk2) >> 12;
                    t = sub->XYZ.y + mot->Yvel;
                    sub->XYZ.y = t;
                    x = eng->XYZ.x + sub->XYZ.x;
                    y = eng->XYZ.y + t;
                    z = eng->XYZ.z + sub->XYZ.z;
                    dead = 0;
                    sub->xform.rot.vy = a;
                    if (y >= World_floor_level) {
                        BashSpawnMissileExplode(x, World_floor_level, z, nas->UserInfo.user1, kind);
                        sub->flags = 0;
                    }
                    if (BashMissileHitTest(x, y, z, 0x20, nas->UserInfo.user1, 0xA) != -1) {
                        BashSpawnMissileExplode(x, World_floor_level, z, nas->UserInfo.user1, kind);
                        sub->flags = 0;
                    }
                    sub->xform.dirty = 1;
                }
            }
        }
        if (dead) {
            KillNAS(nas);
        }
    }
}

void InitBashHomer(NAS *nas) {
    EXTengine *eng;
    EXTmotion *mot;
    subengine *sub;
    s32 i, best, bestd, d, u1;

    eng = nas->Engine;
    if (eng != NULL) {
        nas->UserInfo.user1 = RoundWinner;
        nas->UserInfo.user2 = Heroes[RoundWinner].hero_move->facing_angle;
        eng->sub->u6C.dbase = &HeroModelBank[DB_Powerups];
        eng->sub->entity = 0x200F;
        eng_add_subs_n(eng, 1);
        eng->xform.order = 0;
        eng->xform.hasScale = 1;
        eng->flags |= 0x21;
        sub = eng->sub;
        sub = sub->next;
        if (sub != NULL) {
            sub->xform.scale.vx = 0x4000;
            sub->xform.scale.vy = 0x4000;
            sub->xform.scale.vz = 0x4000;
            sub->xform.hasScale = 1;
            sub->xform.order = 0;
            sub->u6C.dbase = &HeroModelBank[DB_Powerups];
            sub->entity = 0x2010;
            sub->flags |= 0x21;
            sub = sub->next;
            if (sub != NULL) sub->xform.dirty = 1;
        }
        mot = AddMotion(nas);
        if (mot != NULL) {
            mot->Xvel = 0x20;
            mot->Xmax = 0xA0;
            mot->Xacc = 8;
            mot->Ymax = 0x80;
            mot->Xdec = 0;
            mot->Yvel = 0;
            mot->Yacc = 1;
            mot->Ydec = 0;
            mot->Ydir = 0;
        }
        PlaySfx(0x43B, &eng->sfx, &eng->XYZ, 0x1000, 0x1E00, 0);
        best = -1;
        bestd = 0x800;
        for (i = 0; i < 4; i++) {
            u1 = nas->UserInfo.user1;
            if (i != u1 && (OVLG->teams == 0 || Heroes[i].hero_teammate != u1)) {
                d = angle_diff_abs(nas->UserInfo.user2,
                                  get_angle(eng->XYZ.x - Heroes[i].hero_eng->XYZ.x,
                                            eng->XYZ.z - Heroes[i].hero_eng->XYZ.z));
                if (d < bestd) {
                    bestd = d;
                    best = i;
                }
            }
        }
        nas->UserInfo.status = best;
        nas->UserInfo.flags = 0x64;
        eng->XYZ.y -= 0x180;
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void PlotBashHomer(NAS *nas) {
    EXTengine *eng;
    EXTengine *he;
    EXTmotion *mot;
    s32 dead;
    s32 ang;
    s32 d;
    s32 dx, dz;
    s32 x, y, z;
    s16 target;

    eng = nas->Engine;
    dead = 1;
    if (eng != NULL) {
        mot = FindExtension(nas, 0x800);
        if (mot != NULL) {
            mot->Xvel += mot->Xacc;
            dead = 0;
            if (mot->Xvel > mot->Xmax) {
                mot->Xvel = mot->Xmax;
            }
            ang = nas->UserInfo.user2;
            target = nas->UserInfo.status;
            if (target != -1) {
                d = angle_diff(get_angle(eng->XYZ.x - Heroes[target].hero_eng->XYZ.x,
                                            eng->XYZ.z - Heroes[target].hero_eng->XYZ.z), ang);
                if (abs(d) < 0x40) {
                    if (d < 0) {
                        ang += 0x40;
                    } else {
                        ang -= 0x40;
                    }
                } else {
                    ang -= d >> 3;
                }
                nas->UserInfo.user2 = ang;
                he = Heroes[target].hero_eng;
                dx = eng->XYZ.x - he->XYZ.x;
                dz = eng->XYZ.z - he->XYZ.z;
                if (dx * dx + dz * dz < 0x40000) {
                    eng->XYZ.y -= (eng->XYZ.y - (he->XYZ.y - 0xA0)) >> 2;
                }
            }
            eng->XYZ.x -= (mot->Xvel * sin_cos_table[(ang - 0x400) & 0xFFF].unk2) >> 12;
            eng->XYZ.z -= (mot->Xvel * sin_cos_table[ang & 0xFFF].unk2) >> 12;
            x = eng->XYZ.x;
            y = eng->XYZ.y;
            z = eng->XYZ.z;
            if (y >= World_floor_level || nas->UserInfo.flags == 0) {
                BashSpawnMissileExplode(x, World_floor_level, z, nas->UserInfo.user1, 0x1B);
                dead = 1;
            }
            if (BashMissileHitTest(x, y, z, 0x80, nas->UserInfo.user1, 0xA) != -1) {
                BashSpawnMissileExplode(x, y, z, nas->UserInfo.user1, 0x1B);
                dead = 1;
            }
            nas->UserInfo.flags--;
            if ((u32)(eng->XYZ.x + 0x1000) > 0x2000) {
                dead = 1;
            }
            if ((u32)(eng->XYZ.z + 0x1000) > 0x2000) {
                dead = 1;
            }
        }
        if (dead) {
            KillNAS(nas);
        }
    }
}


void InitBashShox(NAS *nas) {
    EXTengine *eng;
    BashShoxExt *x;
    subengine *sub;
    s32 i;

    eng = nas->Engine;
    if (eng != NULL) {
        nas->UserInfo.user1 = RoundWinner;
        x = AddExt(nas, sizeof(BashShoxExt), 0x20000000);
        if (x != NULL) {
            nas->FUX = (void *)x;
            eng_add_subs_n(eng, 6);
            sub = eng->sub;
            eng->xform.order = 0;
            eng->xform.hasScale = 1;
            eng->flags |= 0x21;
            if (sub != NULL) {
                i = 0;
                do {
                    sub->xform.order = 0;
                    sub->xform.hasScale = 1;
                    sub->u6C.dbase = &HeroModelBank[DB_CrateObjects];
                    sub->entity = 0x2015;
                    sub->flags = (sub->flags & 0xFFFF7FFF) | 0x21;
                    sub->XYZ.y = -0x100;
                    x->a[i] = i * 5;
                    x->b[i] = 0xC;
                    x->c[i] = 0x1000;
                    sub = sub->next;
                    i++;
                } while (sub != NULL);
            }
            PlaySfx(0x43A, NULL, &eng->XYZ, 0x1000, 0x1E00, 0);
        }
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void PlotBashShox(NAS *nas) {
    EXTengine *eng;
    EXTengine *he;
    BashShoxExt *x;
    subengine *sub;
    HeroInfo *h;
    HeroInfo *base;
    EXTheromove *mv;
    s32 dead;
    s32 px, py, pz;
    s32 size;
    s32 r;
    s32 hit;
    s32 ang;
    s32 vc;
    s32 i;

    eng = nas->Engine;
    dead = 1;
    if (eng != NULL) {
        px = eng->XYZ.x;
        x = nas->FUX;
        pz = eng->XYZ.z;
        py = eng->XYZ.y - 0x100;
        if (x != NULL) {
            eng->XYZ = Heroes[nas->UserInfo.user1].hero_eng->XYZ;
            sub = eng->sub;
            size = 0;
            for (i = 0; sub != NULL; i++, sub = sub->next) {
                if (sub->flags != 0) {
                    dead = 0;
                    if (x->a[i] != 0) {
                        x->a[i]--;
                    } else {
                        sub->flags |= 0x40008000;
                        x->c[i] += 0x500;
                        sub->xform.scale.vx = x->c[i];
                        sub->xform.scale.vz = x->c[i];
                        sub->scale += 0x100;
                        r = x->c[i] * 128 >> 12;
                        if (size < r) {
                            size = r;
                        }
                        if (x->b[i] != 0) {
                            x->b[i]--;
                        } else {
                            sub->flags = 0;
                        }
                    }
                }
                sub->xform.dirty = 1;
            }
            hit = BashMissileHitTest(px, py, pz, (size + 0x40) & 0xFFFF, nas->UserInfo.user1, 0xA);
            if (hit != -1 && hit < 4) {
                base = Heroes;
                h = &base[hit];
                if ((h->hero_immunity | h->hero_hit) == 0) {
                    he = h->hero_eng;
                    ang = get_angle(px - he->XYZ.x, pz - he->XYZ.z);
                    mv = h->hero_move;
                    vc = mv->velocity_calc;
                    if (vc == 1) {
                    } else if (vc == 0) {
                    } else if (vc < 4) {
                        mv->x_vel -= (sin_cos_table[(ang - 0x400) & 0xFFF].unk2 * 3) >> 8;
                        h->hero_move->z_vel -= (sin_cos_table[ang & 0xFFF].unk2 * 3) >> 8;
                    }
                    Heroes[hit].hero_move->reactive_angle = ang;
                    Heroes[hit].hero_move->reactive_speed = 0x30;
                    HeroTakeHit(hit, NULL, nas->UserInfo.user1, 0x8008, 0x446);
                }
            }
        }
        if (dead) {
            KillNAS(nas);
        }
    }
}

void PlotMissileExplode(NAS *nas) {
    EXTengine *eng;
    subengine *sub;
    s16 *row;
    s16 (*tbl)[3];
    s32 z;
    u16 idx;

    eng = nas->Engine;
    if (eng != NULL) {
        idx = nas->UserInfo.flags;
        tbl = BashExplodeScales;
        row = tbl[idx];
        sub = eng->sub;
        if (row[0] != 0) {
            sub->xform.scale.vx = row[0];
            sub->xform.scale.vy = row[1];
            z = row[2];
            sub->xform.dirty = 1;
            sub->xform.scale.vx = z;
            nas->UserInfo.flags++;
            if (idx == 1) {
                HurtHeroesInRadius(nas, 0x280, nas->UserInfo.user1, nas->UserInfo.user2, 0);
            }
        } else {
            KillNAS(nas);
        }
    }
}

void InitMissileExplode(NAS *nas) {
    EXTengine *eng;
    subengine *sub;

    eng = nas->Engine;
    if (eng != NULL) {
        sub = eng->sub;
        sub->u6C.dbase = &HeroModelBank[DB_Powerups];
        sub->entity = 0x2010;
        sub->xform.hasScale = 1;
        sub->xform.order = 0;
        eng->flags |= 0x21;
        nas->UserInfo.flags = 0;
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void BashSpawnMissileExplode(s32 x, s32 y, s32 z, s32 arg3, s32 arg4) {
    NAS *n;

    n = CreateNAS(x, y - 0x80, z, 0x1106, 0x11);
    if (n != NULL) {
        n->UserInfo.user1 = arg3;
        if (arg4 != 0x19) {
            if (arg4 != 0x1B) {
                return;
            }
        } else if (Random(4) != 0) {
            goto set;
        }
        PlaySfx(HitSfx.hit[Random(4)], NULL, NULL, 0x1000, 0x1E00, 0);
set:
        n->UserInfo.user2 = 0x208;
    }
}

void PlotBoing(NAS *arg0) {
    if ((arg0->Engine) != 0) {
        RunNasAnim((NAS *)arg0);
    }
}

void InitBoing(NAS *nas) {
    EXTengine *eng;

    eng = nas->Engine;
    if (eng != NULL) {
        eng->XYZ.y -= 0x100;
        eng->sub->u6C.dbase = MapScene->dbase;
        eng->xform.order = 1;
        eng->xform.hasScale = 1;
        ScriptCursorFirst(nas, &BoingScriptInit);
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void InitBashPenguin(NAS *nas) {
    EXTengine *eng;
    EXTobject *obj;

    eng = nas->Engine;
    if (eng != NULL) {
        BashPenguinEng = eng;
        ScriptCursorFirst(nas, &PenguinScriptInit);
        eng->sub->u6C.dbase = &HeroModelBank[DB_Penguin];
        eng->sub->entity = 0x2001;
        obj = (EXTobject *)AddObject(nas);
        if (obj != NULL) {
            LinkObject(nas);
            AddSolid(nas, 0x200);
            BashPenguinObj = obj;
            nas->FUX = (EXT *)obj;
            obj->whatami = 0xE;
            obj->can_do |= 2;
        }
        eng->xform.order = 1;
        FetchDefaultColBox(eng, 0x50);
        BashSnowMarkPenguin();
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void InitSnowGlint(NAS *nas) {
    EXTengine *eng;
    subengine *sub;
    SnowGlint *g;
    s32 i;

    eng = nas->Engine;
    if (eng != NULL) {
        eng->sub->u6C.dbase = MapScene->dbase;
        eng_add_subs_n(eng, 9);
        sub = nas->Engine->sub;
        g = AddExt(nas, sizeof(SnowGlint), 0x20000002);
        if (g != NULL && sub != NULL) {
            i = 0;
            do {
                obj_dbase *v = MapScene->dbase;
                sub->entity = 0x2001;
                sub->flags = (sub->flags | 0x21) & 0xFFFF7FFF;
                sub->u6C.dbase = v;
                g->on[i] = 0;
                g->timer[i] = Random(0xF);
                sub = sub->next;
                i++;
            } while (sub != NULL);
        }
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void BashDrawView(void) {
    u8 *vp = (u8 *)&GameViewport;
    RenderGameScene();
    gfx_set_viewport((GfxViewport *)vp, &MainCamera);
    RenderState.modelDp = ScreenFade.amount;
    DrawSceneMarks();
}

s32 GetBashContour(EXTengine *eng) {
    s32 x = (eng->XYZ.x + 0x800) >> 9;
    s32 z = (eng->XYZ.z + 0x800) >> 9;
    s32 dy = eng->XYZ.y - World_floor_level;

    if ((u32)x >= 8 || (u32)z >= 8) {
        return dy;
    }
    if (BashSpaceTiles[x][z].flags & 0x100) {
        return 0x7FFFFFFF;
    }
    return AddPlatformContour(eng, dy);
}

u16 BashSpaceTileAt(s32 arg0, s32 arg1) {
    s32 x = (arg0 + 0x800) >> 9;
    s32 y = (arg1 + 0x800) >> 9;

    if ((u32)x >= 8) {
        return 0;
    }
    if ((u32)y >= 8) {
        return 0;
    }
    return BashSpaceTiles[x][y].flag;
}

void BashSpaceMarkHoles(void) {
    s32 i, j;

    for (j = 2; j < 18; j++) {
        for (i = 2; i < 18; i++) {
            if (BashSpaceTiles[(j - 2) >> 1][7 - ((i - 2) >> 1)].flag == 0) {
                ArenaGrid[i * 20 + j].flags = 0xFF;
            }
        }
    }
}

void BashSpaceDropTile(s32 arg0) {
    EXTengine *eng = Heroes[arg0].hero_eng;
    BashCell *base = BashSpaceTiles[0];
    s32 xi = (eng->XYZ.x + 0x800) >> 9;
    s32 zi = (eng->XYZ.z + 0x800) >> 9;
    BashCell *cell = (BashCell *)((char *)base + (zi * sizeof(BashCell) + xi * sizeof(BashSpaceTiles[0])));  /* matching: base[xi * 8 + zi] is two insns longer */
    subengine *obj = cell->obj;

    if (obj != NULL) {
        obj->flags &= 0xFFFF7FFF;
        cell->flag = 0;
    }
}

void BashSpaceBreakTile(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    GameState *g = GAME;

    if (!(g->exitFlags & 0x801) && !(g->cheats & 0x1000) &&
        arg1 == World_floor_level && arg5 < 8 && arg5 >= 5) {
        arg0 = (arg0 + 0x800) >> 9;
        arg2 = (arg2 + 0x800) >> 9;
        if ((u32)arg0 < 8 && (u32)arg2 < 8) {
            if (((BashCell *)((char *)BashSpaceTiles + arg2 * sizeof(BashCell) + arg0 * sizeof(BashSpaceTiles[0])))->obj != NULL) {  /* matching: &BashSpaceTiles[arg0][arg2] is CSE'd and allocated differently */
                *(s32 *)((BashCell *)((char *)BashSpaceTiles + arg2 * sizeof(BashCell) + arg0 * sizeof(BashSpaceTiles[0])))->obj &= 0xFFFF7FFF;  /* matching: as above */
                ((BashCell *)((char *)BashSpaceTiles + arg2 * sizeof(BashCell) + arg0 * sizeof(BashSpaceTiles[0])))->flag = 0;  /* matching: as above */
                ((BashCell *)((char *)BashSpaceTiles + arg2 * sizeof(BashCell) + arg0 * sizeof(BashSpaceTiles[0])))->flags |= 0x100;  /* matching: as above */
            }
        }
    }
}

void BashSpaceClearTiles(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            BashSpaceTiles[j][i].flag = 0;
            BashSpaceTiles[j][i].flags = 0;
        }
    }
}

void BashDropFirstCrates(void) {
    BashDropCrates(BashFirstCrates);
}

u8 *BashDropCrateNear(s32 x, s32 unused, s32 z, u16 flag) {
    s32 step;
    s32 neg;
    s32 nz;
    s32 zi;
    s32 xi;
    u8 *res;

    step = 1;
    xi = (x >> 8) + 10;
    zi = 9 - (z >> 8);

    do {
        if (ArenaGrid[zi * 20 + xi].flags != 0) {
            xi = (x >> 8) + 10;
            zi = 9 - (z >> 8);
            if (flag != 0) {
                zi += step;
            } else {
                xi += step;
            }
            neg = ~step;
            step = neg + 1;
            if (step > 0) {
                step = neg + 2;
            }
            if (step >= 9) {
                step = 0;
            }
        } else {
            step = 0;
        }
    } while (step != 0);
    xi = xi - 10;
    xi <<= 8;
    zi = 19 - zi;
    zi = zi - 10;
    nz = zi << 8;
    if ((u32)(xi + 0x700) > 0xE00U) {
        xi = x;
    }
    if ((u32)(nz + 0x700) > 0xE00U) {
        nz = z;
    }
    res = CreateCrate(xi, 0, nz, 2, -1);
    if (res != NULL) {
        AddToGroup(&BashCrateList, res);
    }
    return res;
}

s32 BashAI_HazardAhead(s32 arg0) {
    EXTbotai *ai = Heroes[arg0].hero_ai;
    s32 i;
    s32 l;
    s32 r;

    for (i = 0; i < 3; i++) {
        l = ai->AIforward_left[i] & 0x3F;
        r = ai->AIforward_right[i] & 0x3F;
        if (ai->AIforward_left[i] == 0xFF || ai->AIforward_right[i] == 0xFF) {
        ret1:
            return 1;
        }
        if (l >= 6) {
            if (l < 8) {
                goto ret1;
            }
            if (l < 0x16) {
                if (l >= 0x14) {
                    goto ret1;
                }
            }
        }
        if (r >= 6) {
            if (r < 8) {
                goto ret1;
            }
            if (r < 0x16) {
                if (r >= 0x14) {
                    goto ret1;
                }
            }
        }
    }
    return 0;
}

s32 BASH_KeepInBounds(EXTengine *arg0) {
    s32 temp_a0;
    s32 temp_v1;
    s32 var_a2;

    var_a2 = 0;
    if ((arg0->collision_box.flags) & 0x40) {
        temp_a0 = 0x800 - (arg0->collision_box.radius);
        if (temp_a0 < (arg0->XYZ.x)) {
            (arg0->XYZ.x) = temp_a0;
            var_a2 = 1;
        }
        temp_v1 = -temp_a0;
        if ((arg0->XYZ.x) < temp_v1) {
            (arg0->XYZ.x) = temp_v1;
            var_a2 = 1;
        }
        if (temp_a0 < (arg0->XYZ.z)) {
            (arg0->XYZ.z) = temp_a0;
            var_a2 = 1;
        }
        if ((arg0->XYZ.z) < temp_v1) {
            (arg0->XYZ.z) = temp_v1;
            goto block_17;
        }
    } else {
        if ((arg0->XYZ.x) >= 0x801) {
            (arg0->XYZ.x) = 0x800;
            var_a2 = 1;
        }
        if ((arg0->XYZ.x) < -0x800) {
            (arg0->XYZ.x) = -0x800;
            var_a2 = 1;
        }
        if ((arg0->XYZ.z) >= 0x801) {
            (arg0->XYZ.z) = 0x800;
            var_a2 = 1;
        }
        if ((arg0->XYZ.z) < -0x800) {
            (arg0->XYZ.z) = -0x800;
block_17:
            var_a2 = 1;
        }
    }
    return var_a2;
}

void BashSnowInitHeroMove(void) {
    s32 i;
    EXTheromove *m;
    for (i = 0; i < 4; i++) {
        m = Heroes[i].hero_move;
        if (m != NULL) {
            m->z_acc = 8;
            m->x_acc = 8;
            m->z_dec = 4;
            m->x_dec = 4;
            if (crystal_rules_for(i)) {
                crystal_note("slippery", i);
                m->z_acc = 4;
                m->x_acc = 4;
                m->z_dec = 1;
                m->x_dec = 1;
            }
            m->velocity_calc = 3;
        }
    }
}

void FirstTriggersBASH(void) {
}

void BashRestartLevel(void) {
}

void BASHSetUp(void) {
    LevelSpecs.LevelPreInit = InitialiseBASHFirst;
    LevelSpecs.LevelInit = InitialiseBASH;
    LevelSpecs.LevelRestartInit = InitialiseBASH;
    LevelSpecs.LevelRoutine = UpdateBASH;
    LevelSpecs.EarliestTriggers = FirstTriggersBASH;
    LevelSpecs.GetContour = GetBashContour;
    LevelSpecs.SpecTriggerFunc = 0;
    LevelSpecs.OnOffWindowTest = 0;
    LevelSpecs.FinishQuick = FinishBashLevel;
}

void BashInitCrateHooks(void) {
    CrateAstType = BashASTIndex(0x201);
    CrateAstType2 = BashASTIndex(0x202);
    HitHooks.hit_shapes = CrateHitShapes;
    HitHooks.break_tile = NULL;
    HitHooks.explo_range = 0;
    HitHooks.hit_shapes2 = CrateHitShapes2;
}

void BashTumblerAim(BashTumbler *arg0, EXTmotion *arg1, s32 arg2) {
    s32 y;
    s32 vel;
    s32 v2;
    s32 sum;
    s32 d1;
    s32 d2;
    s32 max;
    s32 max2;
    s32 steps;
    s32 dir;
    s32 dx;
    s32 dz;
    s32 ang;
    s32 dist;

    dist = arg0->y;
    if (dist >= World_floor_level) {
        dist = World_floor_level - 1;
    }
    y = dist;
    sum = 0;
    vel = arg1->Xvel;
    v2 = arg1->Yvel;
    dir = arg1->Ydir;
    d1 = arg1->Xacc - arg1->Xdec;
    d2 = arg1->Yacc - arg1->Ydec;
    max = arg1->Xmax;
    max2 = arg1->Ymax;
    steps = 0;
    while (y < World_floor_level) {
        vel += d1;
        if (vel < 0) {
            vel = 0;
        }
        if (vel > max) {
            vel = max;
        }
        v2 += d2;
        sum += vel;
        if (v2 < 0) {
            v2 = 0;
        }
        if (v2 > max2) {
            v2 = max2;
        }
        if (dir != 0) {
            y -= v2;
        } else {
            y += v2;
        }
        if (v2 == 0) {
            d2 = arg1->Ydec;
            dir = 0;
        }
        steps++;
    }
    arg1->Fdist = sum;
    arg1->Ftime = steps;
    dx = arg0->x - Heroes[arg2].hero_eng->XYZ.x;
    dz = arg0->z - Heroes[arg2].hero_eng->XYZ.z;
    ang = get_angle(dx, dz);
    dist = int_sqrt(dx * dx + dz * dz);
    arg0->angle = ang;
    /* already on the floor, it's there in the one step */
    arg1->Xvel = steps != 0 ? (u32)(dist >> 6) / steps : dist >> 6;
}
