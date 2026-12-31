#include "common.h"
#include "bash/engine.h"
#include "bash/main.h"
#include "bash/arkenoid_ovl.h"
#include "bash/arkenoid.h"
#include "bash/draw.h"
#include "bash/extraheroes.h"

/* the exe's data the tables point at, not declared in the headers yet */

/* rodata: the strings (const arrays keep their retail order; see data2c.py) */
const char ArkAnimBreathe[] = "BREATHE";
const char ArkAnimBank[] = "BANK";
const char ArkAnimIdleA[] = "IDLE_A";
const char ArkAnimTauntA[] = "TAUNT_A";
const char ArkAnimDie[] = "DIE";
const char ArkAnimWin[] = "WIN";

/* data, in address order */
s16 ArkPreLoadDB[6] = { 0x1C, 0x17, 0x1A, 0x7B, 0x7A, -1 };
char *ArkAnims[7] = {
    (char *)ArkAnimBreathe, (char *)ArkAnimBank, (char *)ArkAnimIdleA, (char *)ArkAnimTauntA,
    (char *)ArkAnimDie, (char *)ArkAnimWin, NULL,
};
s16 ArkLevelDB0[2] = { -1, 0 };
s16 ArkLevelDB1[2] = { 0x7C, -1 };
WWInf ArkWorldInfo[8] = {
    { 0x6A, ArkAnims, ArkLevelDB0, 7 },
    { 0x6C, ArkAnims, ArkLevelDB0, 7 },
    { 0x6E, ArkAnims, ArkLevelDB1, 7 },
    { 0x70, ArkAnims, ArkLevelDB0, 7 },
    { 0x6B, ArkAnims, ArkLevelDB0, 7 },
    { 0x6D, ArkAnims, ArkLevelDB0, 7 },
    { 0x6F, ArkAnims, ArkLevelDB1, 7 },
    { 0x71, ArkAnims, ArkLevelDB0, 7 },
};
GroupFile ArkFiles[8] = {
    &HeroModelBank[DB_Font], &DatIndex[517], &DatIndex[516], &HeroModelBank[DB_Loading], &DatIndex[513],
    &DatIndex[512], &HeroModelBank[DB_Interface], &DatIndex[515], &DatIndex[514], &HeroModelBank[DB_Powerups],
    &DatIndex[511], &DatIndex[510], &HeroModelBank[DB_Angel], &DatIndex[509], &DatIndex[508],
    &HeroModelBank[DB_BallsVehicle], &DatIndex[505], &DatIndex[504], &HeroModelBank[DB_BallsEffects], &DatIndex[507],
    &DatIndex[506], 0, 0, 0,
};
GroupFile ArkNginFiles[9] = {
    &HeroModelBank[DB_Font], &DatIndex[503], &DatIndex[502], &HeroModelBank[DB_Loading], &DatIndex[499],
    &DatIndex[498], &HeroModelBank[DB_Interface], &DatIndex[501], &DatIndex[500], &HeroModelBank[DB_Powerups],
    &DatIndex[497], &DatIndex[496], &HeroModelBank[DB_Angel], &DatIndex[495], &DatIndex[494],
    &HeroModelBank[DB_BallsVehicle], &DatIndex[493], &DatIndex[492], &HeroModelBank[DB_BallsEffects], &DatIndex[491],
    &DatIndex[490], &HeroModelBank[DB_Ngin], &DatIndex[489], &DatIndex[488], 0, 0,
};
/* the four levels' files (modes 14..17; the engine's table at 0x800A0030): the exe's file group
 * and the model list; N. Gin's has more models */
file_group_load_info file_group_BALLS = { &FileGroups[21], ArkFiles };
file_group_load_info file_group_BEACHBALL = { &FileGroups[21], ArkFiles };
file_group_load_info file_group_NGINBALL = { &FileGroups[20], ArkNginFiles };
file_group_load_info file_group_SKYBALL = { &FileGroups[21], ArkFiles };
u16 ArkLUPtab[4] = { 3, 0x1605, 0x1508, 0 };
TrigLookUp ArkLUP = { ArkLUPtab, 3 };
PreMap ARKENOID_PREMAP = { ArkPreLoadDB, ArkWorldInfo, &ArkLUP };
shell_setup arkenoid_shell_info = { { 0xC8, 0x2BC, 0x200 } };
u16 ArkHeroModels[10] = { 0, 0x72, 0x73, 0x74, 0x75, 0x78, 0x79, 0x76, 0x77, 0 };
u16 ArkBallsAiSkill[10] = { 9, 6, 3, 1, 8, 0x12, 0x10, 0x10, 0x10, 0x14 };
u16 ArkBallsAiSkillAlt[10] = { 9, 6, 3, 1, 0xE, 0x15, 0x12, 0x10, 0x10, 0x15 };
u16 ArkBallsAiTeamSkill[6] = { 2, 0xA, 0x12, 2, 0xA, 0x12 };
u16 ArkBallsAiHumanRoundTweak[12] = { 8, 0x10, 0x18, 7, 0xE, 0x15, 6, 0xC, 0x13, 5, 0xA, 0x10 };
u16 ArkBallsAiBotTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
u16 ArkBallsAiHumanTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
u16 ArkBeachAiSkill[10] = { 0xD, 0xA, 7, 4, 9, 0x13, 0x10, 0x10, 0x10, 0x18 };
u16 ArkBeachAiSkillAlt[10] = { 0x10, 0xD, 0xA, 7, 0x11, 0x16, 0x10, 0x10, 0x10, 0x1A };
u16 ArkBeachAiTeamSkill[6] = { 2, 0xB, 0x13, 2, 0xB, 0x13 };
u16 ArkBeachAiHumanRoundTweak[12] = { 0xE, 0x15, 0x1C, 0xC, 0x13, 0x19, 0xA, 0xF, 0x15, 8, 0xD, 0x12 };
u16 ArkBeachAiBotTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
u16 ArkBeachAiHumanTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
u16 ArkNginAiSkill[10] = { 0x10, 0xD, 0xA, 7, 0xE, 0x12, 0x14, 0x10, 0x10, 0x15 };
u16 ArkNginAiSkillAlt[10] = { 0x10, 0xD, 0xA, 7, 0xE, 0x14, 0x14, 0x10, 0x10, 0x15 };
u16 ArkNginAiTeamSkill[6] = { 2, 0xB, 0x12, 2, 0xB, 0x12 };
u16 ArkNginAiHumanRoundTweak[12] = { 0x14, 0x1A, 0x20, 0x11, 0x17, 0x1C, 0xE, 0x13, 0x18, 0xC, 0x10, 0x14 };
u16 ArkNginAiBotTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
u16 ArkNginAiHumanTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
u16 ArkSkyAiSkill[10] = { 0x12, 0xF, 0xC, 8, 0x13, 0x14, 0x12, 0x10, 0x10, 0x16 };
u16 ArkSkyAiSkillAlt[10] = { 0x14, 0x11, 0xE, 0xA, 0x15, 0x15, 0x12, 0x10, 0x10, 0x18 };
u16 ArkSkyAiTeamSkill[6] = { 6, 0xE, 0x14, 6, 0xE, 0x14 };
u16 ArkSkyAiHumanRoundTweak[12] = { 0x14, 0x16, 0x20, 0x12, 0x15, 0x1C, 0x10, 0x14, 0x18, 0xC, 0x12, 0x14 };
u16 ArkSkyAiBotTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
u16 ArkSkyAiHumanTweak[10] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 };
VictorySeq ArkVictorySeqs[4] = {
    { &ArkAnimWin, 0x1F },
    { &ArkAnimWin, 0x1F },
    { &ArkAnimWin, 0x1F },
    { &ArkAnimWin, 0x1F },


};
ArkenoidCircle ArkBallsPosts[4] = {
    { 0x800, 0x800, 0x200 }, { 0x800, -0x800, 0x200 }, { -0x800, 0x800, 0x200 },
    { -0x800, -0x800, 0x200 },
};
ArkenoidCircle ArkBallsCircles[4] = { { 0, -0x1000, 0x200 }, { 0, 0x1000, 0x200 }, { 0x1000, 0, 0x200 }, { -0x1000, 0, 0x200 } };
ArkenoidCircle ArkBallsBumpers[8] = {
    { -0x800, -1, -0x20 }, { -1, -0x800, -1 }, { 0x800, 0, -0x20 }, { -1, -0x800, -1 },
    { -0x800, -1, -0x20 }, { -1, 0x800, 0 }, { 0x800, 0, -0x20 }, { -1, 0x800, 0 },
};
ArkenoidCircle ArkBeachPosts[4] = {
    { 0x800, 0x800, 0x200 }, { 0x800, -0x800, 0x200 }, { -0x800, 0x800, 0x200 },
    { -0x800, -0x800, 0x200 },
};
ArkenoidCircle ArkBeachCircles[4] = { { 0, -0x1000, 0x200 }, { 0, 0x1000, 0x200 }, { 0x1000, 0, 0x200 }, { -0x1000, 0, 0x200 } };
ArkenoidCircle ArkBeachBumpers[8] = {
    { -0x800, -1, -0x20 }, { -1, -0x800, -1 }, { 0x800, 0, -0x20 }, { -1, -0x800, -1 },
    { -0x800, -1, -0x20 }, { -1, 0x800, 0 }, { 0x800, 0, -0x20 }, { -1, 0x800, 0 },
};
ArkenoidCircle ArkNginPosts[4] = {
    { 0x850, 0x850, 0x1A0 }, { 0x850, -0x850, 0x1A0 }, { -0x850, 0x850, 0x1A0 },
    { -0x850, -0x850, 0x1A0 },
};
ArkenoidCircle ArkNginCircles[4] = { { 0, -0x1000, 0x200 }, { 0, 0x1000, 0x200 }, { 0x1000, 0, 0x200 }, { -0x1000, 0, 0x200 } };
ArkenoidCircle ArkNginBumpers[8] = {
    { -0x900, -1, -0x500 }, { -1, -0x900, -1 }, { 0x900, 0, -0x500 }, { -1, -0x900, -1 },
    { -0x900, -1, -0x500 }, { -1, 0x900, 0 }, { 0x900, 0, -0x500 }, { -1, 0x900, 0 },
};
ArkenoidCircle ArkSkyPosts[4] = {
    { 0x74D, 0x74D, 0x1D0 }, { 0x74D, -0x74D, 0x1D0 }, { -0x74D, 0x74D, 0x1D0 },
    { -0x74D, -0x74D, 0x1D0 },
};
ArkenoidCircle ArkSkyCircles[4] = { { 0, -0x1000, 0x1B3 }, { 0, 0x1000, 0x1B3 }, { 0x1000, 0, 0x1B3 }, { -0x1000, 0, 0x1B3 } };
ArkenoidCircle ArkSkyBumpers[8] = {
    { -0x800, -1, -0x800 }, { -1, -0x800, -1 }, { 0x800, 0, -0x800 }, { -1, -0x800, -1 },
    { -0x800, -1, -0x800 }, { -1, 0x800, 0 }, { 0x800, 0, -0x800 }, { -1, 0x800, 0 },
};
u16 BallSpeedFrames[4][2] = { { 0, 1 }, { 2, 3 }, { 1, 3 }, { 0, 2 } };
u16 BallSpeedTable[10][10] = {
    { 0x40, 0x40, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x40, 0x40 },
    { 0x40, 0x40, 0xFFE0, 0, 0, 0, 0, 0xFFE0, 0x40, 0x40 },
    { 0xFFE0, 0xFFE0, 0xFFF0, 0, 0, 0, 0, 0xFFF0, 0xFFE0, 0xFFE0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x20, 0x20, 0x10, 0, 0, 0, 0, 0x10, 0x20, 0x20 },
    { 0x40, 0x40, 0x20, 0, 0, 0, 0, 0x20, 0x40, 0x40 },
    { 0xFFC0, 0xFFC0, 0xFFE0, 0xFFE0, 0xFFE0, 0xFFE0, 0xFFE0, 0xFFE0, 0xFFC0, 0xFFC0 },
};
s16 ArkUnusedShorts[30] = {
    0x12, 0x17, 0x12, 0x17, 0x12, 0x17, 0x12, 0x17, 0x5000, 0x5000, 0x5000, 0x4000, 0x2000,
    0x4000, 0x1800, 0x1000, 0x1800, 0x800, 0xA00, 0x800, 0x200, 0x200, 0x200, 0, 0, 0, 0, 0, 0,
    0,
};
u16 CrateMasterTimes[16] = { 0xA, 8, 4, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
ArkenoidRiseCfg FloorRiseCfg[8] = {
    { 2, -0x3800, 0x4000 }, { 4, -0x3800, 0x3800 }, { 0, -0x1000, 0x1000 },
    { 8, -0x3800, 0x3800 }, { 0xF, -0x2800, 0x2800 }, { 0, -0x1000, 0x1000 },
    { 0, -0x1000, 0x1000 }, { 0, -0x1000, 0x1000 },
};
u16 BallFramesA[4] = { 0x58D, 0x58E, 0x58F, 0x590 };
u16 ArkGrabFrames[4] = { 0x57C, 0x57D, 0x57E, 0x57F };
u16 BallFramesB[10] = { 0x587, 0x588, 0x589, 0x58A, 0x58B, 0x58C, 0x58D, 0x58E, 0x58F, 0x590 };
u16 CornerFailFrames[4] = { 0x5CA, 0x5CB, 0x5CC, 0x5CD };
u16 BallFramesC[4] = { 0x578, 0x579, 0x57A, 0x57B };
u16 ArkHeroSpeeds[10][5] = {
    { 0, 0, 0, 0, 0 }, { 0x18, 0xA, 0xF, 0x1C, 0x417F }, { 0x18, 0xA, 0xF, 0x1C, 0x41FF },
    { 0x18, 0xA, 0xF, 0x1C, 0x41FF }, { 0x18, 0xA, 0xF, 0x1C, 0x41FF },
    { 0x15, 7, 0xE, 0x1C, 0x407F }, { 0x15, 7, 0xE, 0x1C, 0x417F },
    { 0x15, 7, 0xE, 0x1C, 0x41FF }, { 0x18, 0xA, 0xF, 0x1C, 0x407F }, { 0, 0, 0, 0, 0 },
};
u16 FloorFramesA[8] = { 0x2010, 0x2012, 0x200F, 0x2011, 0x2016, 0x2014, 0x2015, 0x2013 };
u16 FloorFramesB[8] = { 0x200C, 0x200C, 0x200E, 0x200D, 0x201B, 0x2019, 0x201A, 0x2018 };
u16 FloorFramesC[8] = { 0x2022, 0x2020, 0x2021, 0x201F, 0x2026, 0x2024, 0x2025, 0x2023 };
s16 ArkPickupSpots[18] = { 0, 1, 2, 3, 1, 3, 0, 1, 0, 3, 2, 1, 2, 0, 2, 3, -1, 0 };
u16 FloorLayout[6][3] = {
    { 0x201E, 0x201F, 0x2020 }, { 0x2021, 0x2022, 0x2023 }, { 0x201E, 0x201F, 0x2020 },
    { 0x2021, 0x2022, 0x2023 }, { 0, 0x8011, 0x14 }, { 0x4000, 0x8001, 0 },
};
s32 NGinSteps[4] = { (s32)0x80110000, 0x4080003C, 0x88005, 0x8001 };
void *NGinAnimList[4] = { &NGinSteps, &NGinSteps, 0, 0 };
ScriptInit NGinScriptInit = { 0, (void *)&NGinAnimList, 0x401 };
s32 SeaweedSteps0[7] = { 0x41000000, 0x41024101, 0x41044103, 0x41064105, 0x41084107, 0x458011, (s32)0x80004109 };
s32 SeaweedSteps1[7] = { 0x41800000, 0x41824181, 0x41844183, 0x41864185, 0x41884187, 0x458011, (s32)0x80004189 };
s32 SeaweedSteps2[7] = { 0x42800000, 0x42824281, 0x42844283, 0x42864285, 0x42884287, 0x458011, (s32)0x80004289 };
s32 SeaweedSteps3[3] = { (s32)0x80110000, 0x4200004F, 0x8000 };
s32 SeaweedSteps4[3] = { (s32)0x80110000, 0x4300004F, 0x8000 };
s32 SeaweedSteps5[3] = { (s32)0x80110000, 0x40800020, 0x8000 };
s32 SeaweedSteps6[3] = { (s32)0x80110000, 0x40000020, 0x8000 };
void *SeaweedAnimList[7] = {
    &SeaweedSteps0, &SeaweedSteps1, &SeaweedSteps2, &SeaweedSteps3, &SeaweedSteps4,
    &SeaweedSteps5, &SeaweedSteps6,
};
ScriptInit SeaweedScriptInit = { 0, (void *)&SeaweedAnimList, 0x401 };
hero_seq CRA_seq_arkbreathe[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq CRA_seq_arkmove[6] = {
    0, 0x8007, 0x1C, 0x4180, 0x8000, 0,
};
hero_seq CRA_seq_arkidle[6] = {
    0, 0x8007, 0x6D, 0x4080, 0x8005, 0x19,
};
hero_seq CRA_seq_arktaunt[6] = {
    0, 0x8007, 0x34, 0x4200, 0x8004, 0x1C,
};
hero_seq CRA_seq_arkkick[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq CRA_seq_arkwin[6] = {
    0, 0x8007, 0x6D, 0x4200, 0x8000, 0,
};
hero_seq CRA_seq_arkvictory[6] = {
    0, 0x8007, 0x44, 0x4100, 0x8000, 0,
};
hero_seq CRA_seq_arklose[10] = {
    0, 0x8007, 0x13, 0x4280, 0x8007, 0x14, 0x4293, 0x8000, 3, 0,
};
hero_seq COC_seq_arkbreathe[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq COC_seq_arkmove[6] = {
    0, 0x8007, 0x1C, 0x4200, 0x8000, 0,
};
hero_seq COC_seq_arkidle[6] = {
    0, 0x8007, 0x29, 0x4080, 0x8005, 0x19,
};
hero_seq COC_seq_arktaunt[6] = {
    0, 0x8007, 0x31, 0x4180, 0x8004, 0x1C,
};
hero_seq COC_seq_arkkick[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq COC_seq_arkwin[6] = {
    0, 0x8007, 0x31, 0x4180, 0x8000, 0,
};
hero_seq COC_seq_arkvictory[6] = {
    0, 0x8007, 0x40, 0x4100, 0x8000, 0,
};
hero_seq COC_seq_arklose[10] = {
    0, 0x8007, 0x1E, 0x4280, 0x8007, 0x14, 0x429E, 0x8000, 3, 0,
};
hero_seq TIN_seq_arkbreathe[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq TIN_seq_arkmove[6] = {
    0, 0x8007, 0x1C, 0x4080, 0x8000, 0,
};
hero_seq TIN_seq_arkidle[6] = {
    0, 0x8007, 0x2E, 0x4200, 0x8005, 0x19,
};
hero_seq TIN_seq_arktaunt[6] = {
    0, 0x8007, 0x2A, 0x4180, 0x8004, 0x1C,
};
hero_seq TIN_seq_arkkick[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq TIN_seq_arkwin[6] = {
    0, 0x8007, 0x2A, 0x4200, 0x8000, 0,
};
hero_seq TIN_seq_arkvictory[10] = {
    0, 0x8007, 0xE, 0x4100, 0x8007, 0x1F, 0x410E, 0x8000, 3, 0,
};
hero_seq TIN_seq_arklose[10] = {
    0, 0x8007, 0x1E, 0x4280, 0x8007, 0x13, 0x429E, 0x8000, 3, 0,
};
hero_seq CTX_seq_arkbreathe[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq CTX_seq_arkmove[6] = {
    0, 0x8007, 0x1C, 0x4200, 0x8000, 0,
};
hero_seq CTX_seq_arkidle[6] = {
    0, 0x8007, 0x3C, 0x4080, 0x8005, 0x19,
};
hero_seq CTX_seq_arktaunt[6] = {
    0, 0x8007, 0x34, 0x4180, 0x8004, 0x1C,
};
hero_seq CTX_seq_arkkick[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq CTX_seq_arkwin[6] = {
    0, 0x8007, 0x34, 0x4180, 0x8000, 0,
};
hero_seq CTX_seq_arkvictory[6] = {
    0, 0x8007, 0x51, 0x4100, 0x8000, 0,
};
hero_seq CTX_seq_arklose[10] = {
    0, 0x8007, 0x23, 0x4280, 0x8018, 0x63, 0x42A2, 0x8000, 3, 0,
};
hero_seq BRO_seq_arkbreathe[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq BRO_seq_arkmove[6] = {
    0, 0x8007, 0x1C, 0x4200, 0x8000, 0,
};
hero_seq BRO_seq_arkidle[6] = {
    0, 0x8007, 0x38, 0x4080, 0x8005, 0x19,
};
hero_seq BRO_seq_arktaunt[6] = {
    0, 0x8007, 0x32, 0x4180, 0x8004, 0x1C,
};
hero_seq BRO_seq_arkkick[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq BRO_seq_arkwin[6] = {
    0, 0x8007, 0x3C, 0x4180, 0x8000, 0,
};
hero_seq BRO_seq_arkvictory[6] = {
    0, 0x8007, 0x4B, 0x4100, 0x8000, 0,
};
hero_seq BRO_seq_arklose[10] = {
    0, 0x8007, 0x23, 0x4280, 0x8018, 0x63, 0x42A2, 0x8000, 3, 0,
};
hero_seq DNG_seq_arkbreathe[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq DNG_seq_arkmove[6] = {
    0, 0x8007, 0x1C, 0x4200, 0x8000, 0,
};
hero_seq DNG_seq_arkidle[6] = {
    0, 0x8007, 0x1F, 0x4080, 0x8005, 0x19,
};
hero_seq DNG_seq_arktaunt[6] = {
    0, 0x8007, 0x3D, 0x4180, 0x8004, 0x1C,
};
hero_seq DNG_seq_arkkick[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq DNG_seq_arkwin[6] = {
    0, 0x8007, 0x3D, 0x4180, 0x8000, 0,
};
hero_seq DNG_seq_arkvictory[6] = {
    0, 0x8007, 0x1E, 0x4100, 0x8000, 0,
};
hero_seq DNG_seq_arklose[10] = {
    0, 0x8007, 0xC, 0x4280, 0x8007, 0xE, 0x428B, 0x8000, 3, 0,
};
hero_seq KON_seq_arkbreathe[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq KON_seq_arkmove[6] = {
    0, 0x8007, 0x1C, 0x4180, 0x8000, 0,
};
hero_seq KON_seq_arkidle[6] = {
    0, 0x8007, 0x3C, 0x4100, 0x8005, 0x19,
};
hero_seq KON_seq_arktaunt[6] = {
    0, 0x8007, 0x2A, 0x4200, 0x8004, 0x1C,
};
hero_seq KON_seq_arkkick[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq KON_seq_arkwin[6] = {
    0, 0x8007, 0x2A, 0x4200, 0x8000, 0,
};
hero_seq KON_seq_arkvictory[6] = {
    0, 0x8007, 0x44, 0x4080, 0x8000, 0,
};
hero_seq KON_seq_arklose[10] = {
    0, 0x8007, 0xC, 0x4280, 0x8007, 0x26, 0x428C, 0x8000, 3, 0,
};
hero_seq KAN_seq_arkbreathe[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq KAN_seq_arkmove[6] = {
    0, 0x8007, 0x1C, 0x4080, 0x8000, 0,
};
hero_seq KAN_seq_arkidle[6] = {
    0, 0x8007, 0x4B, 0x4180, 0x8005, 0x19,
};
hero_seq KAN_seq_arktaunt[6] = {
    0, 0x8007, 0x28, 0x4200, 0x8004, 0x1C,
};
hero_seq KAN_seq_arkkick[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq KAN_seq_arkwin[6] = {
    0, 0x8007, 0x14, 0x4000, 0x8000, 0,
};
hero_seq KAN_seq_arkvictory[6] = {
    0, 0x8007, 0x40, 0x4280, 0x8000, 0,
};
hero_seq KAN_seq_arklose[10] = {
    0, 0x8007, 0x23, 0x4100, 0x8018, 0xA, 0x4122, 0x8000, 3, 0,
};
s32 ArkHeroStarts[4][3] = { { 0, 0x1C, -0x880 }, { 0, 0x1C, 0x880 }, { 0x880, 0x1C, 0 }, { -0x880, 0x1C, 0 } };
s32 ArkUnused2[2] = { 0x20001, 0x80004 };
u16 ArkKickFrames[4] = { 0x581, 0x582, 0x583, 0x584 };
u16 ArkGrabTimes[12] = { 0x5AB, 0x5AC, 0x5AD, 0x5AE, 0x5AF, 0x5B0, 0x5B1, 0x5B2, 0x5B3, 0x5B4, 0x5B5, 0x5B6 };
ArkenoidEdge ArkBotEdgesA[4] = {
    { -0x800, -1, -0x7A0, -1, 0x800, 0, -0x7A0, -1 },
    { -0x800, -1, 0x7A0, 0, 0x800, 0, 0x7A0, 0 }, { 0x7A0, 0, -0x800, -1, 0x7A0, 0, 0x800, 0 },
    { -0x7A0, -1, -0x800, -1, -0x7A0, -1, 0x800, 0 },
};
ArkenoidEdge ArkBotEdgesB[4] = {
    { -0x500, -1, -0x800, -1, 0x500, 0, -0x800, -1 },
    { -0x500, -1, 0x800, 0, 0x500, 0, 0x800, 0 }, { 0x800, 0, -0x500, -1, 0x800, 0, 0x500, 0 },
    { -0x800, -1, -0x500, -1, -0x800, -1, 0x500, 0 },
};
/* PC: and a 33rd, 0x271C: the skill can make the index 32, and the PS1 read on there into the next word, ArkWallTargets[0][0]
 * (&ArkSidePlayer1, 0x800C271C), its low half */
u16 ArkBotAimAngles[33] = {
    0x100, 0x140, 0x180, 0x1C0, 0x280, 0x240, 0x280, 0x2C0, 0x300, 0x340, 0x380, 0x3C0, 0x480,
    0x440, 0x480, 0x4C0, 0x500, 0x540, 0x580, 0x5C0, 0x680, 0x640, 0x680, 0x6C0, 0x700, 0x740,
    0x780, 0x7C0, 0x880, 0x840, 0x880, 0x8C0, 0x271C,
};
s32 *ArkWallTargets[4][3] = {
    { (void *)&ArkSidePlayer1, (void *)&ArkSidePlayer0, (void *)&ArkSidePlayer2 },
    { (void *)&ArkSidePlayer2, (void *)&ArkSidePlayer3, (void *)&ArkSidePlayer1 },
    { (void *)&ArkSidePlayer3, (void *)&ArkSidePlayer1, (void *)&ArkSidePlayer0 },
    { (void *)&ArkSidePlayer0, (void *)&ArkSidePlayer2, (void *)&ArkSidePlayer3 },
};
s16 ArkBotWaits[6] = { -0x40, 0, 0x40, 0, 0x20, 0 };
u16 CrateMasterSpotsX[18] = { 1, 2, 3, 2, 3, 1, 3, 1, 2, 1, 2, 3, 2, 3, 1, 3, 1, 2 };
u16 CrateMasterSpotsZ[18] = { 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3 };
ArkenoidCircle CameraFlashCircles[9] = {
    { 0x5000, 0x5000, 0x5000 }, { 0x4000, 0x2000, 0x4000 }, { 0x1800, 0x1000, 0x1800 },
    { 0x800, 0xA00, 0x800 }, { 0x200, 0x200, 0x200 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
    { 0, 0, 0 },
};
ArkenoidCircle *ArkPosts = 0;
ArkenoidCircle *ArkCircles = 0;
ArkenoidCircle *ArkBumpers = 0;
ArkenoidHeroBox ArkHeroBoxes[4] = {0};
EXTengine *ArkBallSpawner = 0;
EXTobject *ArkNGin = 0;
EXTengine ArkCornerEngine = {0};
EXTengine ArkDieEngine = {0};
s32 ArkFloorTiltX = 0;
s32 ArkFloorTiltZ = 0;
s32 CrateMasterState = 0;
s32 CrateMasterTimer = 0;
s32 CrateMasterCount = 0;
s32 CrateMasterNext = 0;
s32 ArkBallTimer = 0;
s32 ArkDeadWalls = 0;
u16 ArkFloorState = 0;
void *ArkBounceOnBounds = 0;
void *ArkTestOutOfBounds = 0;
void *ArkTestLaunchBounds = 0;
ArkenoidScnObj *FloorObjectsA[10] = {0};
ArkenoidScnObj *FloorObjectsB[10] = {0};
ArkenoidLink FloorLinks[4] = {0};
ArkenoidDoor ArkDoorsA[4] = {0};
ArkenoidDoor ArkDoorsB[4] = {0};
ArkenoidWallObj ArkWallObjects[4] = {0};
ArkenoidSlot ArkGoals[4] = {0};
ArkenoidWall ArkWalls[4] = {0};
u16 ArkHeroSpeed[4] = {0};
s16 ArkHeroSpeedDelta[4] = {0};
u16 CrateMasterWordA = 0;
u16 CrateMasterWordB = 0;
u16 NGinState = 0;
u16 ArkPickupBounce = 0;
s16 ArkBotSkill = 0;
s16 ArkInitWord0 = 0;
s16 ArkInitWord1 = 0;
s16 ArkInitWord2 = 0;
s16 ArkInitWord3 = 0;
u16 CrateMasterWordC = 0;
u16 ArkRedKickTimer = 0;
s16 ArkUnused3[2] = {0};
u16 ArkWallFlags = 0;
s16 ArkBallCount = 0;
s16 ArkUnusedBuffer[1024] = {0};
u16 ArkPickupCount = 0;
s32 ArkSidePlayer1 = 0;
s32 ArkSidePlayer2 = 0;
s32 ArkSidePlayer3 = 0;
s32 ArkSidePlayer0 = 0;

void ArkHeroEngineUpdate(s32 arg0) {
    VECTOR sp10;
    VECTOR *v;
    EXTengine *e = (&Heroes[arg0])->hero_eng;
    FlagRecord *r;
    ArkenoidHeroBox *b;
    ArkenoidHeroBox *base;
    s32 t;

    if (e->xform.dirty != 0) {
        rotscale_update(&e->xform);
    }
    gfx_load_xform(e->sub, &e->xform.mtx, &e->XYZ);
    r = FindCollisionBox(e, 1);
    if (r == NULL) goto next;
    {
        base = ArkHeroBoxes;
        b = (ArkenoidHeroBox *)((u8 *)base + arg0 * 40);
        t = r->dy;
        b->a = t;
        b->b = r->height;
        b->c = r->radius;
        view_transform((SVECTOR *)r, &sp10);
        b->x0 = sp10.vx - (&Heroes[arg0])->hero_eng->XYZ.x;
        b->y0 = sp10.vy - (&Heroes[arg0])->hero_eng->XYZ.y;
        b->z0 = sp10.vz - (&Heroes[arg0])->hero_eng->XYZ.z;
    }
next:
    r = FindCollisionBox(e, 2);
    v = &sp10;
    if (r != NULL) {
        base = ArkHeroBoxes;
        t = r->radius;
        b = (ArkenoidHeroBox *)((u8 *)base + arg0 * 40);
        b->d = t;
        view_transform((SVECTOR *)r, v);
        b->x1 = sp10.vx - (&Heroes[arg0])->hero_eng->XYZ.x;
        b->y1 = sp10.vy - (&Heroes[arg0])->hero_eng->XYZ.y;
        b->z1 = sp10.vz - (&Heroes[arg0])->hero_eng->XYZ.z;
    }
}

void AR_PreInitLevel(void) {
    GameState *g;
    void **p;
    void **p2;
    void **p3;
    void **p4;
    void *t;

    HeroHooks.HeroModels = ArkHeroModels;
    HeroHooks.InitHero = AR_InitHero;
    HeroHooks.CreateShadow = AR_InitShadow;
    HeroHooks.UpdateShadow = AR_UpdateShadow;
    HeroHooks.HeroBot = Ark_HeroBot;
    HeroHooks.VictorySeqs = ArkVictorySeqs;
    if (GameTeams[0] != 0) {
        ArkSidePlayer1 = 1;
        ArkSidePlayer2 = 3;
        ArkSidePlayer3 = 2;
    } else {
        ArkSidePlayer1 = 2;
        ArkSidePlayer2 = 3;
        ArkSidePlayer3 = 1;
    }
    ArkSidePlayer0 = 0;
    g = GAME;
    switch (g->mode) {
    case 15:
        HeroHooks.KeepInBounds = AR_KeepInBounds;
        HeroHooks.PreMoveHero = AR_PreMoveHero;
        HeroHooks.MoveHero = AR_MoveHero;
        ArkBounceOnBounds = AR_BA_BounceOnBounds;
        ArkTestOutOfBounds = AR_BA_TestOutOfBounds;
        ArkTestLaunchBounds = AR_BA_TestLaunchBounds;
        LevelSpecs.GetContour = (void *)GetArkContour;
        AiBotTweakTable = ArkBeachAiBotTweak;
        AiHumanTweakTable = ArkBeachAiHumanTweak;
        AiHumanRoundTweakTable = ArkBeachAiHumanRoundTweak;
        p = &AiSkillTable;
        if (g->teams != 0) {
            t = ArkBeachAiSkillAlt;
        } else {
            t = ArkBeachAiSkill;
        }
        *p = t;
        AiTeamSkillTable = ArkBeachAiTeamSkill;
        return;
    case 16:
        HeroHooks.KeepInBounds = AR_KeepInBounds;
        HeroHooks.PreMoveHero = AR_PreMoveHero;
        HeroHooks.MoveHero = AR_MoveHero;
        ArkBounceOnBounds = AR_BA_BounceOnBounds;
        ArkTestOutOfBounds = AR_NG_TestOutOfBounds;
        ArkTestLaunchBounds = AR_BA_TestLaunchBounds;
        LevelSpecs.GetContour = (void *)GetArkContour;
        AiBotTweakTable = ArkNginAiBotTweak;
        AiHumanTweakTable = ArkNginAiHumanTweak;
        AiHumanRoundTweakTable = ArkNginAiHumanRoundTweak;
        p2 = &AiSkillTable;
        if (g->teams != 0) {
            t = ArkNginAiSkillAlt;
        } else {
            t = ArkNginAiSkill;
        }
        *p2 = t;
        AiTeamSkillTable = ArkNginAiTeamSkill;
        return;
    case 17:
        HeroHooks.KeepInBounds = AR_PI_KeepInBounds;
        HeroHooks.PreMoveHero = AR_PI_PreMoveHero;
        HeroHooks.MoveHero = AR_PI_MoveHero;
        ArkBounceOnBounds = AR_PI_BounceOnBounds;
        ArkTestOutOfBounds = AR_PI_TestOutOfBounds;
        ArkTestLaunchBounds = AR_PI_TestLaunchBounds;
        LevelSpecs.GetContour = (void *)GetArkPIContour;
        AiBotTweakTable = ArkSkyAiBotTweak;
        AiHumanTweakTable = ArkSkyAiHumanTweak;
        AiHumanRoundTweakTable = ArkSkyAiHumanRoundTweak;
        p3 = &AiSkillTable;
        if (g->teams != 0) {
            t = ArkSkyAiSkillAlt;
        } else {
            t = ArkSkyAiSkill;
        }
        *p3 = t;
        AiTeamSkillTable = ArkSkyAiTeamSkill;
        return;
    case 0:
    default:
        HeroHooks.KeepInBounds = AR_KeepInBounds;
        HeroHooks.PreMoveHero = AR_PreMoveHero;
        HeroHooks.MoveHero = AR_MoveHero;
        ArkBounceOnBounds = AR_BA_BounceOnBounds;
        ArkTestOutOfBounds = AR_BA_TestOutOfBounds;
        ArkTestLaunchBounds = AR_BA_TestLaunchBounds;
        LevelSpecs.GetContour = (void *)GetArkContour;
        AiBotTweakTable = ArkBallsAiBotTweak;
        AiHumanTweakTable = ArkBallsAiHumanTweak;
        AiHumanRoundTweakTable = ArkBallsAiHumanRoundTweak;
        p4 = &AiSkillTable;
        if (GameTeams[0] != 0) {
            t = ArkBallsAiSkillAlt;
        } else {
            t = ArkBallsAiSkill;
        }
        *p4 = t;
        AiTeamSkillTable = ArkBallsAiTeamSkill;
        return;
    }
}

void AR_InitLevel(void) {
    GameState *m;
    GameState *m2;
    HeroInfo *h;
    EXTengine *e;
    EXTheromove *mv;
    s32 i;
    s32 a;

    World_floor_level = 0;
    HeadOfBalls = 0;
    HeadOfBalls2 = 0;
    ArkInitWord0 = 0;
    ArkInitWord1 = 0;
    ArkInitWord2 = 0;
    ArkInitWord3 = 0;
    CrateMasterWordC = 0xB4;
    ArkRedKickTimer = 0xB4;
    ArkWallFlags = 0;
    ArkBallCount = -1;
    ArkBallSpawner = 0;
    ArkNGin = 0;
    ArkDeadWalls = 0;
    ArkPickupCount = Random(15);
    CrateMasterState = 150;
    CrateMasterTimer = Random(18);
    CrateMasterCount = 270;
    CrateMasterNext = Random(18);
    ArkBallTimer = -1;
    CrateMasterWordA = 0;
    CrateMasterWordB = 0;
    NGinState = 10;
    ArkBotSkill = 0;
    ArkCornerEngine = EngineTemplate;
    ArkDieEngine = EngineTemplate;
    ArkFloorState = 30;
    ArkPickupBounce = 0;

    for (i = 0, m = (GameState *)GameInfo; i < 4; i++) {
        h = &Heroes[i];
        a = get_angle(h->hero_eng->XYZ.x, h->hero_eng->XYZ.z) + 0x7F;
        mv = h->hero_move;
        e = h->hero_eng;
        a &= 0xC00;
        e->xform.rot.vy = a;
        mv->facing_angle = a;
        mv->forward_angle = a;
        RemoveCamera(h->hero);
        switch (m->mode) {
        case 15:
            ArkPosts = ArkBeachPosts;
            ArkCircles = ArkBeachCircles;
            h->hero_score = 12;
            h->hero_health = 12;
            ArkBumpers = ArkBeachBumpers;
            if (m->levelFlags & 0x40) {
                if (m->teams != 0) {
                    Heroes[0].hero_score = 18;
                    Heroes[1].hero_score = 0;
                    Heroes[2].hero_score = 30;
                    Heroes[3].hero_score = 0;
                } else {
                    Heroes[0].hero_score = 9;
                    Heroes[1].hero_score = 15;
                    Heroes[2].hero_score = 15;
                    Heroes[3].hero_score = 15;
                }
            }
            break;
        case 16:
            ArkPosts = ArkNginPosts;
            ArkCircles = ArkNginCircles;
            h->hero_score = 20;
            h->hero_health = 20;
            ArkBumpers = ArkNginBumpers;
            if (m->levelFlags & 0x40) {
                if (m->teams != 0) {
                    Heroes[0].hero_score = 30;
                    Heroes[1].hero_score = 0;
                    Heroes[2].hero_score = 40;
                    Heroes[3].hero_score = 0;
                } else {
                    Heroes[0].hero_score = 15;
                    Heroes[1].hero_score = 20;
                    Heroes[2].hero_score = 20;
                    Heroes[3].hero_score = 20;
                }
            }
            break;
        case 17:
            ArkPosts = ArkSkyPosts;
            ArkCircles = ArkSkyCircles;
            ArkBumpers = ArkSkyBumpers;
            if (m->levelFlags & 0x80) {
                h->hero_score = 10;
                h->hero_health = 10;
            } else {
                h->hero_score = 20;
                h->hero_health = 20;
            }
            if (m->levelFlags & 0x40) {
                if (m->teams != 0) {
                    Heroes[0].hero_score = 18;
                    Heroes[1].hero_score = 0;
                    Heroes[2].hero_score = 25;
                    Heroes[3].hero_score = 0;
                } else {
                    Heroes[0].hero_score = 9;
                    Heroes[1].hero_score = 15;
                    Heroes[2].hero_score = 15;
                    Heroes[3].hero_score = 15;
                }
            }
            break;
        case 0:
        default:
            ArkPosts = ArkBallsPosts;
            ArkCircles = ArkBallsCircles;
            h->hero_score = 15;
            h->hero_health = 15;
            ArkBumpers = ArkBallsBumpers;
            if (m->levelFlags & 0x40) {
                if (m->teams != 0) {
                    Heroes[0].hero_score = Heroes[0].hero_score_displayed = 18;
                    Heroes[1].hero_score = Heroes[1].hero_score_displayed = 0;
                    Heroes[2].hero_score = Heroes[2].hero_score_displayed = 30;
                    Heroes[3].hero_score = Heroes[3].hero_score_displayed = 0;
                } else {
                    Heroes[0].hero_score = Heroes[0].hero_score_displayed = 9;
                    Heroes[1].hero_score = Heroes[1].hero_score_displayed = 15;
                    Heroes[2].hero_score = Heroes[2].hero_score_displayed = 15;
                    Heroes[3].hero_score = Heroes[3].hero_score_displayed = 15;
                }
            }
            break;
        }
        Heroes[0].hero_score_displayed = Heroes[0].hero_score;
        Heroes[1].hero_score_displayed = Heroes[1].hero_score;
        Heroes[2].hero_score_displayed = Heroes[2].hero_score;
        Heroes[3].hero_score_displayed = Heroes[3].hero_score;
        ArkHeroEngineUpdate(i);
    }
    m2 = (GameState *)GameInfo;
    if ((m2->levelFlags & 0x40) && m2->teams != 0) {
        InitSharedScoreIcons();
    }
    switch (GameMode) {
    case 0x10:
        CreateNAS(0, World_floor_level, 0, 0x1507, 0x11);
        break;
    case 0x11:
        PlaySfx(0x5C8, &ArkCornerEngine.sfx, 0, 0x1000, 0x1E00, 0);
        break;
    }
    InitARKfloor();
}

void AR_UpdateLevel(void) {
    s32 i;
    s32 best;
    s32 k;
    u16 *c2;
    NAS *n;
    ArkenoidFuxType *f;
    u16 *cnt;

    ArenaGridClear();
    if ((GameExitFlags & 0x801) && ArkFloorState != 0) {
        ArkFloorState = ArkFloorState - 1;
    }
    i = 12;
    if (HeroesAllOut != 0) {
        if (ArkBallTimer == -1) {
            best = 99;
            for (i = 0; i < 4; i++) {
                AiPlayerSkill[i].quality = 4;
                AiPlayerSkill[i].level = 32;
                if (!(Heroes[i].hero_status & 0xFA00) && Heroes[i].hero_score < best) {
                    best = Heroes[i].hero_score;
                    ArkBallTimer = i;
                }
            }
            if (ArkBallTimer != -1 && ArkBallTimer < 4) {
                AiPlayerSkill[ArkBallTimer].quality = 32;
                AiPlayerSkill[ArkBallTimer].level = 0;
            }
            i = 12;
        }
    }
    {
        u16 *p = PickupCounts;
        p += 12;
        do {
            *p = 0;
            i--;
            p--;
        } while (i >= 0);
    }
    for (n = HeadOfObjects; n != NULL; n = n->Object.Child) {
        f = (ArkenoidFuxType *)n->FUX;
        if (f != NULL && (u16)(f->type - 0x11) < 0xC) {
            PickupCounts[0]++;
            k = f->type - 0x10;
            cnt = PickupCounts;
            cnt[k]++;
            if ((u16)(f->type - 0x12) < 4) {
                c2 = CrateCounts;
                c2[1]++;
            }
        }
    }
    ArkCrateMaster();
    UpdateArkFloor();
    if (GameMode != 0x10) {
        if (GameMode >= 0x11) {
            if (GameMode == 0x11) {
                HandleCornerFailure();
            }
        }
    }
    texture_update_anims(&HeroModelBank[DB_BallsEffects].textures);
}

bool AR_KeepInBounds(EXTengine *arg0) {
    s32 i;
    s32 dx;
    s32 dz;
    s32 r;
    s32 a;

    for (i = 0; i < 4; i++) {
        dx = arg0->XYZ.x - ArkPosts[i].x;
        dz = arg0->XYZ.z - ArkPosts[i].z;
        if (arg0->collision_box.flags & 0x40) {
            r = ArkPosts[i].r + arg0->collision_box.radius;
        } else {
            r = ArkPosts[i].r + 0x80;
        }
        if (dx * dx + dz * dz < r * r) {
            a = get_angle(-dx, -dz);
            if ((void *)arg0 != (void *)Heroes[ArkSidePlayer2].hero_eng &&
                (void *)arg0 != (void *)Heroes[ArkSidePlayer1].hero_eng) {
                arg0->XYZ.x = ArkPosts[i].x - (r * sin_cos_table[(a - 0x400) & 0xFFF].unk2 >> 12);
            }
            if ((void *)arg0 != (void *)Heroes[ArkSidePlayer3].hero_eng &&
                (void *)arg0 != (void *)Heroes[ArkSidePlayer0].hero_eng) {
                arg0->XYZ.z = ArkPosts[i].z - (r * sin_cos_table[a & 0xFFF].unk2 >> 12);
            }
            return 1;
        }
    }
    return 0;
}

bool AR_PI_KeepInBounds(EXTengine *arg0) {
    s32 i;
    s32 dx;
    s32 dz;
    s32 r;
    s32 a;

    if (GameExitFlags & 0x801) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if ((Heroes[i].hero_status & 0xFA00) && (void *)Heroes[i].hero_eng == (void *)arg0) {
            return 0;
        }
    }
    a = arg0->xform.rot.vy;
    arg0->XYZ.x = sin_cos_table[(a - 0x400) & 0xFFF].unk2 * 9 >> 4;
    arg0->XYZ.z = sin_cos_table[a & 0xFFF].unk2 * 9 >> 4;
    for (i = 0; i < 4; i++) {
        dx = arg0->XYZ.x - ArkPosts[i].x;
        dz = arg0->XYZ.z - ArkPosts[i].z;
        if (arg0->collision_box.flags & 0x40) {
            r = ArkPosts[i].r + arg0->collision_box.radius;
        } else {
            r = ArkPosts[i].r + 0x80;
        }
        if (dx * dx + dz * dz < r * r) {
            a = get_angle(-dx, -dz);
            if ((void *)arg0 != (void *)Heroes[ArkSidePlayer2].hero_eng &&
                (void *)arg0 != (void *)Heroes[ArkSidePlayer1].hero_eng) {
                arg0->XYZ.x = ArkPosts[i].x - (r * sin_cos_table[(a - 0x400) & 0xFFF].unk2 >> 12);
            }
            if ((void *)arg0 != (void *)Heroes[ArkSidePlayer3].hero_eng &&
                (void *)arg0 != (void *)Heroes[ArkSidePlayer0].hero_eng) {
                arg0->XYZ.z = ArkPosts[i].z - (r * sin_cos_table[a & 0xFFF].unk2 >> 12);
            }
            a = get_angle(arg0->XYZ.x, arg0->XYZ.z);
            arg0->xform.rot.vy = a;
            arg0->XYZ.x = sin_cos_table[(a - 0x400) & 0xFFF].unk2 * 9 >> 4;
            arg0->XYZ.z = sin_cos_table[a & 0xFFF].unk2 * 9 >> 4;
            return 1;
        }
    }
    return 0;
}

s32 AR_BA_BounceOnBounds(EXTengine *arg0, s32 arg1) {
    ArkenoidCircle *c;
    ArkenoidCircle *base;
    SLONG_XYZ v;
    s32 i;
    s32 dx;
    s32 dz;
    s32 r;
    s32 x;
    s32 z;
    s32 ret;
    s32 cx;
    s32 cz;

    for (i = 0; i < 4; i++) {
        if (arg0->collision_box.flags & 0x40) {
            r = ArkPosts[i].r + arg0->collision_box.radius;
        } else {
            r = ArkPosts[i].r + 0x80;
        }
        base = ArkPosts;
        c = &base[i];
        cx = c->x;
        x = arg0->XYZ.x;
        dx = x - cx;
        cz = c->z;
        z = arg0->XYZ.z;
        dz = z - cz;
        if (dx * dx + dz * dz < r * r) {
            goto found;
        }
    }
    ret = -1;
    if (ArkWallFlags == 0) {
        goto fail;
    }
    dx = x;
    dz = z;
    if (arg0->collision_box.flags & 0x40) {
        r = 0x800 - arg0->collision_box.radius;
    } else {
        r = 0x800;
    }
    if (dx > r && (ArkWallFlags & 0x88)) {
        arg0->XYZ.x = r;
        ret = 0x400;
    }
    if (dx < -r && (ArkWallFlags & 0x44)) {
        arg0->XYZ.x = -r;
        ret = 0xC00;
    }
    if (dz > r && (ArkWallFlags & 0x22)) {
        arg0->XYZ.z = r;
        ret = 0;
    }
    if (dz < -r && (ArkWallFlags & 0x11)) {
        arg0->XYZ.z = -r;
        ret = 0x800;
    }
    if (ret != -1) {
        PlaySfx(0x592, NULL, NULL, 0x1000, 0x1E00, 0);
    }
    return ret;
found:
    v.x = cx;
    v.y = 0;
    v.z = base[i].z;
    LineToCircleTest(&arg0->XYZ, arg1, &v, r);
    ret = get_angle(ArkPosts[i].x - arg0->XYZ.x, ArkPosts[i].z - arg0->XYZ.z);
    ArkGoals[i].state = 3;
    return ret;
fail:
    return -1;
}

s32 AR_PI_BounceOnBounds(EXTengine *arg0, s32 arg1) {
    SLONG_XYZ v;
    s32 i;
    s32 dx;
    s32 dz;
    s32 r;
    s32 cx;
    s32 ret;
    s32 a;
    s32 t;

    a = ret = -1;
    for (i = 0; i < 4; i++) {
        if (arg0->collision_box.flags & 0x40) {
            r = ArkPosts[i].r + arg0->collision_box.radius;
        } else {
            r = ArkPosts[i].r + 0x80;
        }
        cx = ArkPosts[i].x;
        dx = arg0->XYZ.x - cx;
        dz = arg0->XYZ.z - ArkPosts[i].z;
        if (dx * dx + dz * dz < r * r) {
            v.x = cx;
            v.y = 0;
            v.z = ArkPosts[i].z;
            LineToCircleTest(&arg0->XYZ, arg1, &v, r);
            a = get_angle(ArkPosts[i].x - arg0->XYZ.x, ArkPosts[i].z - arg0->XYZ.z);
            ArkGoals[i].state = 3;
            ret = a;
        }
        if (ArkWallFlags != 0) {
            dx = arg0->XYZ.x;
            dz = arg0->XYZ.z;
            if (arg0->collision_box.flags & 0x40) {
                r = 0x800 - arg0->collision_box.radius;
            } else {
                r = 0x800;
            }
            if (dx > r && (ArkWallFlags & 0x88)) {
                arg0->XYZ.x = r;
                a = 0x400;
            }
            if (dx < -r && (ArkWallFlags & 0x44)) {
                arg0->XYZ.x = -r;
                a = 0xC00;
            }
            if (dz > r && (ArkWallFlags & 0x22)) {
                arg0->XYZ.z = r;
                a = 0;
            }
            if (dz < -r && (ArkWallFlags & 0x11)) {
                arg0->XYZ.z = -r;
                a = 0x800;
            }
            if (a != -1) {
                if (ArkPickupBounce != 0) {
                    t = ArkPickupBounce - 1;
                } else {
                    PlaySfx(0x592, NULL, NULL, 0x1000, 0x1E00, 0);
                    t = 3;
                }
                ArkPickupBounce = t;
                ret = a;
            }
        }
    }
    return ret;
}

bool AR_PI_TestOutOfBounds(EXTengine *arg0, EXTobject *arg1, bool arg2) {
    s32 lim = 0x980;
    s32 x, z;
    s32 a;

    if (arg2 != 0) {
        lim = 0xC00;
    }
    x = arg0->XYZ.x;
    z = arg0->XYZ.z;
    if (x * x + z * z > lim * lim) {
        a = get_angle(-x, -z) + 0x200;
        a &= 0xC00;
        if (a == 0x400) {
            arg1->player = ArkSidePlayer2;
            return 1;
        } else if (a == 0x800) {
            arg1->player = ArkSidePlayer3;
            return 1;
        } else if (a == 0xC00) {
            arg1->player = ArkSidePlayer1;
            return 1;
        } else {
            arg1->player = ArkSidePlayer0;
            return 1;
        }
    }
    if (arg2 != 0) {
        s16 d = arg1->player;
        if (d == ArkSidePlayer3 || d == ArkSidePlayer0) {
            if (x >= 0x601) {
                arg0->XYZ.x = 0x600;
            }
            if (arg0->XYZ.x < -0x600) {
                arg0->XYZ.x = -0x600;
            }
        } else {
            if (z >= 0x601) {
                arg0->XYZ.z = 0x600;
            }
            if (arg0->XYZ.z < -0x600) {
                arg0->XYZ.z = -0x600;
            }
        }
    }
    return 0;
}

bool AR_BA_TestLaunchBounds(EXTengine *arg0, EXTobject *obj) {
    ArkenoidCircle *base = ArkPosts;
    ArkenoidCircle *c;
    s32 i;
    s32 dx;
    s32 dz;
    s32 r;
    s32 x;
    s32 lim;
    s32 z;

    for (i = 0; i < 4; i++) {
        c = &base[i];
        if (arg0->collision_box.flags & 0x40) {
            r = c->r + arg0->collision_box.radius;
        } else {
            r = c->r + 0x80;
        }
        dx = c->x;
        x = arg0->XYZ.x;
        dx = x - dx;
        z = arg0->XYZ.z;
        dz = z - c->z;
        if (dx * dx + dz * dz < r * r) {
            return 1;
        }
    }
    lim = 0x900;
    if (x > lim || x < -lim) {
        return 1;
    }
    if (z > lim) {
        return 1;
    }
    return z < -lim;
}

bool GetIntersect(SLONG_XYZ *p0, SLONG_XYZ *p1, SLONG_XYZ *q) {
    s32 denom, num, u, t;
    s32 dqz;
    s32 dpx;
    s32 dpz, dqx, ez, ex;
    s32 a, b, c;

    a = p0->x;
    if (a < 0 && (c = p1->x) < 0 && a < (b = q->x) && c < b) {
        return 0;
    }
    if ((a = p0->x) > 0 && (c = p1->x) > 0 && (b = q->x) < a && b < c) {
        return 0;
    }
    a = p0->z;
    if (a < 0 && (c = p1->z) < 0 && a < (b = q->z) && c < b) {
        return 0;
    }
    if ((a = p0->z) > 0 && (c = p1->z) > 0 && (b = q->z) < a && b < c) {
        return 0;
    }
    dqz = -q->z >> 4;
    dpx = p0->x >> 4;
    dqx = -q->x >> 4;
    dpz = p0->z >> 4;
    ez = (p1->z - p0->z) >> 4;
    ex = (p1->x - p0->x) >> 4;
    num = dqz * dpx - dqx * dpz;
    denom = ez * dqx - ex * dqz;
    if (denom > 0) {
        if (denom < num) {
            return 0;
        }
        if (num < 0) {
            return 0;
        }
    } else {
        if (num < denom) {
            return 0;
        }
        if (num > 0) {
            return 0;
        }
    }
    u = ex * dpz - ez * dpx;
    if (denom > 0) {
        if (denom < u) {
            return 0;
        }
        if (u < 0) {
            return 0;
        }
    } else {
        if (u < denom) {
            return 0;
        }
        if (u > 0) {
            return 0;
        }
    }
    if (denom == 0) {
        return 0;
    }
    t = (num << 8) / denom;
    q->x = p0->x + (((p1->x - p0->x) * t) >> 8);
    q->z = p0->z + (((p1->z - p0->z) * t) >> 8);
    return 1;
}

void AR_InitHero(u32 arg0) {
    HeroInfo *h;
    HeroInfo *c;
    HeroInfo *g;
    HeroInfo *b;
    EXTengine *e;
    subengine *s;
    subengine *n;
    s32 sp;
    s32 y;
    s32 d;
    s32 a;

    c = Heroes;
    h = c + arg0;
    e = h->hero_eng;
    if (arg0 == ArkSidePlayer0) {
        h->hero_eng->XYZ.x = ArkHeroStarts[0][0];
        h->hero_eng->XYZ.z = ArkHeroStarts[0][2];
    }
    if (arg0 == ArkSidePlayer3) {
        h->hero_eng->XYZ.x = ArkHeroStarts[1][0];
        h->hero_eng->XYZ.z = ArkHeroStarts[1][2];
    }
    if (arg0 == ArkSidePlayer1) {
        h->hero_eng->XYZ.x = ArkHeroStarts[2][0];
        h->hero_eng->XYZ.z = ArkHeroStarts[2][2];
    }
    if (arg0 == ArkSidePlayer2) {
        h->hero_eng->XYZ.x = ArkHeroStarts[3][0];
        h->hero_eng->XYZ.z = ArkHeroStarts[3][2];
    }
    e->xform.order = 0;
    s = h->hero_sub;
    eng_add_subs_n(e, 2);
    n = s->next;
    if (n != NULL) {
        n->u6C.dbase = s->u6C.dbase;
        n->flags |= 0x8000;
        h->hero_anim->sub = n;
        n = n->next;
        if (n != NULL) {
            n->u6C.dbase = &HeroModelBank[DB_BallsVehicle];
            n->entity = 0x2001;
            n->xform.hasScale = 1;
            n->xform.order = 0;
            n->flags &= ~0x8000;
        }
    }
    s->u6C.dbase = &HeroModelBank[DB_BallsVehicle];
    /* PC: the near car of a big hero drawn by the game's order, 16 nearer than its hero, which the port draws by real depth:
     * where an extra hero's handles meet its car the two swap as the car bobs. An extra hero (extraheroes.c) sits inside its car,
     * so its car is drawn by real depth like the hero. */
    if (arg0 == ArkSidePlayer0 && extra_hero_of(arg0) == EXTRA_NONE) {
        switch (Heroes[arg0].hero_name) {
        case 5:
        case 6:
        case 8:
            s->otz = -0x10;
            s->flags |= 0x02000000;
            break;
        }
    }
    ArkHeroSpeed[arg0] = 0xF;
    s->entity = 0x2004;
    FetchDefaultColBox(e, 0x50);
    if (e->XYZ.x > 0x880) {
        e->XYZ.x = 0x880;
    }
    if (e->XYZ.x < -0x880) {
        e->XYZ.x = -0x880;
    }
    if (e->XYZ.z > 0x880) {
        e->XYZ.z = 0x880;
    }
    if (e->XYZ.z < -0x880) {
        e->XYZ.z = -0x880;
    }
    SetHeroAction(arg0, 0x1C);
    b = Heroes;
    g = b + arg0;
    a = GameFrameCount;
    g->hero_weapon_count = 1;
    sp = ((((((a + arg0) << 6) & 0xFFF) - 0x400) & 0xFFF) + sin_cos_table)->unk2;
    y = World_floor_level;
    d = (sp * 15 >> 11) - 0x80;
    g->hero_eng->XYZ.y = y + d;
}

void AR_PreMoveHero(u32 arg0) {
    EXTheromove *m;
    HeroInfo *h;
    HeroInfo *c;
    PadState *p;
    PadState *pads;
    s32 mask;
    s32 d;
    s32 max;
    s32 acc;
    s32 fast;
    s32 b;
    s32 v;

    max = 0x68;
    acc = 0x22;
    c = Heroes;
    h = c + arg0;
    m = h->hero_move;
    fast = 0;
    if (h->hero_frozen != 0) {
        ((PadState *)Pads)[arg0].dir = 0;
        ((PadState *)Pads)[arg0].dirPressed = 0;
    }
    if ((Pads[arg0].flags & 1) || h->hero_ai->AImode != 0) {
        if (arg0 == ArkSidePlayer3) {
            acc = 0x2A;
        }
        if (((PadState *)Pads)[arg0].dir & 0xF00) {
            max = 0xA0;
            acc = 0x38;
        }
        if (arg0 == ArkSidePlayer3 || arg0 == ArkSidePlayer0) {
            mask = 0xA0;
        } else {
            mask = 0x50;
        }
        pads = (PadState *)Pads;
        p = pads + arg0;
        if (p->dir & mask) {
            if (m->velocity_enable != 0) {
                d = 0;
                if (((s32 (*)(EXTengine *))HeroHooks.KeepInBounds)(Heroes[arg0].hero_eng) != 0) {
                    fast = 1;
                }
                if (arg0 == ArkSidePlayer3 || arg0 == ArkSidePlayer0) {
                    b = p->dir;
                    if (b & 0x80) {
                        d = -acc;
                    }
                    v = b & 0x20;
                } else {
                    b = p->dir;
                    if (b & 0x40) {
                        d = -acc;
                    }
                    v = b & 0x10;
                }
                if (v != 0) {
                    d += acc;
                }
                if (fast != 0) {
                    if (d < 0) {
                        d -= max >> 1;
                    }
                    if (d > 0) {
                        d += max >> 1;
                    }
                }
                m->forward_speed += d;
                do {
                    if (m->forward_speed > max) {
                        m->forward_speed = max;
                    }
                    if (m->forward_speed < -max) {
                        m->forward_speed = -max;
                    }
                } while (0);
                if (m->forward_speed == 0) {
                    if (d != 0) {
                        v = 1;
                        if (d < 0) {
                            v = -1;
                        }
                        m->forward_speed = v;
                    }
                }
            }
            ArkHeroSpeedDelta[arg0] = m->forward_speed;
        } else {
            ArkHeroSpeedDelta[arg0] = 0;
            if (((s32 (*)(EXTengine *))HeroHooks.KeepInBounds)(Heroes[arg0].hero_eng) != 0) {
                m->forward_speed = 0;
            }
            if (m->forward_speed > 0) {
                v = m->forward_speed - 0x12;
                m->forward_speed = v;
                if (v >= 0) {
                    goto end;
                }
                m->forward_speed = 0;
            }
            if (m->forward_speed < 0) {
                v = m->forward_speed + 0x12;
                m->forward_speed = v;
                if (v > 0) {
                    m->forward_speed = 0;
                }
            }
        }
    end:
        m->forward_angle = m->facing_angle;
    }
}

void AR_PI_PreMoveHero(u32 arg0) {
    EXTheromove *mv;
    HeroInfo *h;
    PadState *p;
    s32 mask;
    s32 d;
    s32 hit;
    s32 step;
    s32 max;

    hit = 0;
    max = 0x28;
    {
        HeroInfo *hb = Heroes;
        h = &hb[arg0];
    }
    mv = h->hero_move;
    step = 0xD;
    if (h->hero_frozen != 0) {
        HPADS[arg0].dir = 0;
        HPADS[arg0].dirPressed = 0;
    }
    if ((HPADS[arg0].flags & 1) || h->hero_ai->AImode != 0) {
        if (arg0 == ArkSidePlayer3) {
            step = 0x15;
        }
        if (HPADS[arg0].dir & 0xF00) {
            max = 0x48;
            step = 0x12;
        }
        mask = (arg0 == ArkSidePlayer3 || arg0 == ArkSidePlayer0) ? 0xA0 : 0x50;
        {
            PadState *b = HPADS;
            p = &b[arg0];
        }
        if (p->dir & mask) {
            if (mv->velocity_enable != 0) {
                d = 0;
                if (HeroHooks.KeepInBounds(Heroes[arg0].hero_eng) != 0) {
                    hit = 1;
                }
                if (arg0 == ArkSidePlayer3 || arg0 == ArkSidePlayer0) {
                    if (p->dir & 0x80) {
                        d = -step;
                    }
                    if (p->dir & 0x20) {
                        d += step;
                    }
                } else {
                    if (p->dir & 0x40) {
                        d = -step;
                    }
                    if (p->dir & 0x10) {
                        d += step;
                    }
                }
                if (hit != 0) {
                    do {
                        if (d < 0) {
                            d -= max >> 1;
                        }
                        if (d > 0) {
                            d += max >> 1;
                        }
                    } while (0);
                }
                mv->forward_speed += d;
                if (mv->forward_speed > max) {
                    mv->forward_speed = max;
                }
                if (mv->forward_speed < -max) {
                    mv->forward_speed = -max;
                }
                if (mv->forward_speed == 0) {
                    mv->forward_speed = (d < 0) ? -1 : 1;
                }
            }
            ArkHeroSpeedDelta[arg0] = mv->forward_speed;
        } else {
            ArkHeroSpeedDelta[arg0] = 0;
            if (HeroHooks.KeepInBounds(Heroes[arg0].hero_eng) != 0) {
                mv->forward_speed = 0;
            }
            if (mv->forward_speed > 0) {
                mv->forward_speed -= 6;
                if (mv->forward_speed < 0) {
                    mv->forward_speed = 0;
                }
            }
            if (mv->forward_speed < 0) {
                mv->forward_speed += 6;
                if (mv->forward_speed > 0) {
                    mv->forward_speed = 0;
                }
            }
        }
    }
}

void AR_MoveHero(u32 arg0) {
    HeroInfo *h;
    HeroInfo *g;
    HeroInfo *c;
    HeroInfo *f;
    HeroInfo *b;
    EngineHooks *hooks;
    s32 a1;
    s32 sp;

    c = Heroes;
    g = c + arg0;
    a1 = 0;
    if (!(g->hero_status & 0xFA00)) {
        s32 d;
        s32 y;
        sp = ((((((GameFrameCount + arg0) << 6) & 0xFFF) - 0x400) & 0xFFF) + sin_cos_table)->unk2;
        a1 = sp * 17 >> 10;
        y = World_floor_level;
        d = (sp * 15 >> 11) - 0x80;
        g->hero_eng->XYZ.y = y + d;
    } else {
        g->hero_eng->XYZ.y = -0x80;
    }
    hooks = &HeroHooks;
    ((void (*)(s32))hooks->HeroFacing)(arg0);
    f = Heroes;
    g = f + arg0;
    sp = g->hero_move->forward_speed;
    if (sp != 0) {
        if (arg0 == ArkSidePlayer3) {
            a1 = sp;
            g->hero_eng->XYZ.x += sp;
        }
        if (arg0 == ArkSidePlayer0) {
            a1 = -sp;
            g->hero_eng->XYZ.x += sp;
        }
        if (arg0 == ArkSidePlayer2) {
            a1 = sp;
            g->hero_eng->XYZ.z += sp;
        }
        if (arg0 == ArkSidePlayer1) {
            a1 = -sp;
            g->hero_eng->XYZ.z += sp;
        }
        hooks->KeepInBounds(g->hero_eng);
    }
    b = Heroes;
    h = b + arg0;
    sp = angle_diff(h->hero_eng->xform.rot.vz, a1);
    {
        EXTengine *e2 = h->hero_eng;
        e2->xform.rot.vz = (u16)e2->xform.rot.vz + (sp >> 2);
        ArkHero2ObjectCollision(arg0);
    }
    h->hero_eng->xform.dirty = 1;
    if (!(h->hero_status & 0xF800)) {
        if (h->hero_mode == 0x21) {
            h->hero_sub->entity = 0x2006;
            return;
        }
        if (h->hero_attack_timer != 0) {
            h->hero_sub->entity = 0x2006;
            return;
        }
        h->hero_sub->entity = 0x2004;
    }
}

void AR_PI_MoveHero(u32 arg0) {
    HeroInfo *h;
    HeroInfo *g;
    HeroInfo *b;
    HeroInfo *c;
    EXTengine *e;
    s32 a0;
    s32 a1;
    s32 sp;
    s32 y;
    s32 r;

    r =ApplyContour(Heroes[arg0].hero_eng);
    e = Heroes[arg0].hero_eng;
    y = e->XYZ.y - r;
    if (!(Heroes[arg0].hero_status & 0xFA00)) {
        s32 t;
        s32 d;
        a0 = ((GameFrameCount + arg0) << 6) & 0xFFF;
        t = sin_cos_table[(a0 - 0x400) & 0xFFF].unk2;
        a1 = t * 17 >> 10;
        d = (t * 15 >> 11) - 0x80;
        e->XYZ.y = y + d;
    } else {
        e->XYZ.y = y - 0x80;
        a1 = 0;
    }
    c = Heroes;
    g = c + arg0;
    sp = g->hero_move->forward_speed;
    a0 = g->hero_eng->xform.rot.vy;
    if (sp != 0) {
        if (arg0 == ArkSidePlayer3) {
            a0 += sp;
            a1 = sp;
        }
        if (arg0 == ArkSidePlayer0) {
            a0 -= sp;
            a1 = -sp;
        }
        if (arg0 == ArkSidePlayer2) {
            a0 += sp;
            a1 = sp;
        }
        if (arg0 == ArkSidePlayer1) {
            a0 -= sp;
            a1 = -sp;
        }
    }
    b = Heroes;
    h = b + arg0;
    a0 &= 0xFFF;
    h->hero_eng->xform.rot.vy = a0;
    h->hero_move->forward_angle = a0;
    sp = angle_diff(h->hero_eng->xform.rot.vz, a1);
    {
        EXTengine *e2 = h->hero_eng;
        e2->xform.rot.vz = (u16)e2->xform.rot.vz + (sp >> 2);
        ArkHero2ObjectCollision(arg0);
    }
    h->hero_eng->xform.dirty = 1;
    if (!(h->hero_status & 0xF800)) {
        if (h->hero_mode == 0x21) {
            h->hero_sub->entity = 0x2006;
            return;
        }
        if (h->hero_attack_timer != 0) {
            h->hero_sub->entity = 0x2006;
            return;
        }
        h->hero_sub->entity = 0x2004;
    }
}

s32 ArkHeroModeCheck(s32 arg0) {
    PadState *p;
    s32 act;
    s32 t;
    s32 f;

    switch (GAME->mode) {
    break;
    case 14:
        if (GAME->levelFlags & 0x80) {
            if (crystal_rules_for(arg0)) {
                Heroes[arg0].hero_attack_timer = 10;
            }
            goto l17;
        }
    case 17:
l17:
        if (GAME->levelFlags & 0x80) {
            /* PC: in a Battle, Sky Balls' special kick is everyone's, one at a time as the computer has it, and Crashball's nobody's */
            if (crystal_battle() ? GAME->mode == 17 && (u16)ArkRedKickTimer == 0 : arg0 != 0 && (GAME->teams == 0 || arg0 != 1)) {
                if (HPADS[arg0].dirPressed & 0x2000) {
                    act = 0x20;
                    goto call;
                }
            }
        }
    case 16:
        {
            PadState *b = HPADS;
            p = &b[arg0];
        }
        f = p->dirPressed & 0x8000;
        goto chk;
    case 15:
        {
            PadState *b = HPADS;
            p = &b[arg0];
        }
        t = p->dirPressed;
        if (t & 0x4000) {
            act = 0x21;
            goto call;
        }
        f = t & 0x8000;
chk:
        if (f) {
            if (Heroes[arg0].hero_attack_timer == 0) {
                act = 0x1F;
call:
                SetHeroAction(arg0, act);
                return 1;
            }
            p->lastDir &= ~0x8000;
        }
        return 0;
    default:
        return 0;
    }
}

void ArkHeroSetSpeed(s32 arg0) {
    u16 *p;
    u16 *b;
    s32 v;
    u16 t;

    v = ArkHeroSpeedDelta[arg0];
    if (arg0 == ArkSidePlayer3 || arg0 == ArkSidePlayer2) {
        v = ~v + 1;
    }
    if (v < 0) {
        t = ArkHeroSpeeds[Heroes[arg0].hero_name][2];
    } else {
        t = ArkHeroSpeeds[Heroes[arg0].hero_name][3];
    }
    b = ArkHeroSpeed;
    p = b + arg0;
    if ((u32)(abs(*p - ArkHeroSpeeds[Heroes[arg0].hero_name][2]) - 2) >= 0x19U) {
        *p = t;
    }
    if ((u32)(abs(*p - ArkHeroSpeeds[Heroes[arg0].hero_name][3]) - 2) >= 0x19U) {
        *p = t;
    }
}

s32 ArkHeroUpdateSpeed(s32 arg0) {
  s32 v;
  s32 t;
  u32 u;
  u16 *p;
  u16 *d;
  subengine *s;
  v = ArkHeroSpeedDelta[arg0];
  if (v == 0)
  {
    d = &ArkHeroSpeed[arg0];
    do
    {
    }
    while (0);
    p = (u16 *) ArkHeroSpeeds;
    p += Heroes[arg0].hero_name * 5;
    if ((*d) <= p[2])
    {
      t = p[2];
    }
    else
    {
      t = p[3];
    }
    if (ArkHeroSpeed[arg0] == t)
    {
      if (p || Heroes[arg0].hero_name)
      {
        return 1;
      }
      else
      {
        return 1;
      }
    }
  }
  else
  {
    if ((arg0 == ArkSidePlayer3) || (arg0 == ArkSidePlayer2))
    {
      v = (~v) + 1;
    }
    if (v < 0)
    {
      u = ArkHeroSpeeds[Heroes[arg0].hero_name][0];
    }
    else
    {
      u = ArkHeroSpeeds[Heroes[arg0].hero_name][1];
    }
    if (ArkHeroSpeed[arg0] == u)
    {
      goto skip;
    }
  }
  ArkHeroSpeed[arg0] += 1;
  skip:
  if (ArkHeroSpeed[arg0] >= 0x1D)
  {
    ArkHeroSpeed[arg0] = 1;
  }

  s = Heroes[arg0].hero_sub;
  s = s->next;
  if (s != 0)
  {
    s->entity = ArkHeroSpeeds[Heroes[arg0].hero_name][4] + ArkHeroSpeed[arg0];
    return 0;
  }
  return 1;
}

static inline s32 HeroCheckPad54(s32 arg0) {
    s32 ret;

    if (Heroes[arg0].hero_status & 0xFA00) {
        return 0;
    }
    if (((PadState *)Pads)[arg0].dirPressed & 0x1000) {
        SetHeroAction(arg0, 0x1E);
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

static inline s32 HeroCheckStatus2600(s32 arg0) {
    u16 st;
    s32 ret;

    st = Heroes[arg0].hero_status;
    if (st & 0x200) {
        SetHeroAction(arg0, 0x22);
        ret = 1;
    } else if (st & 0x2000) {
        SetHeroAction(arg0, 0x24);
        ret = 1;
    } else if (st & 0x400) {
        SetHeroAction(arg0, 0x23);
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

void ArkHeroIdle(u32 arg0) {
    HeroInfo *base;
    HeroInfo *h;
    HeroInfo *base2;
    HeroInfo *h2;
    u16 mode;

    if (HeroCheckPad54(arg0) == 0) {
        base = Heroes;
        h = base + arg0;
        if (h->hero_aseq == 0x19) {
            if (h->hero_idle_count != 0) {
                h->hero_idle_count = h->hero_idle_count - 1;
            } else {
                h->hero_idle_count = Random(0x258) + 0x12C;
                SetHeroSeq(arg0, 0x1B);
            }
        }
        if (ArkHeroUpdateSpeed(arg0) != 0) {
            ProcessHeroAnim(arg0);
        }
        if (HeroCheckStatus2600(arg0) == 0) {
            ArkHeroModeCheck(arg0);
            base2 = Heroes;
            h2 = base2 + arg0;
            if (h2->hero_move->forward_speed != 0) {
                mode = h2->hero_mode;
                if (mode != 0x1F && mode != 0x21) {
                    SetHeroAction(arg0, 0x1D);
                }
            }
        }
    }
}


void SetArkHeroTaunt(u32 arg0) {
    SetHeroSeq(arg0, 0x1C);
    if (Random(3) == 0 || GAME->heroCpu[arg0] == 0) {
        switch (Heroes[arg0].hero_name) {
        case 1:
            PlaySfx(7, NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
            break;
        case 2:
            PlaySfx(0x39, NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
            break;
        case 3:
            PlaySfx(0x6B, NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
            break;
        case 4:
            PlaySfx(0x9D, NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
            break;
        case 5:
            PlaySfx(0x133, NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
            break;
        case 6:
            PlaySfx(0x165, NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
            break;
        case 7:
            PlaySfx(0x101, NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
            break;
        case 8:
            PlaySfx(0xCF, NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
            break;
        }
    }
}

void ArkHeroTaunt(u32 arg0) {
    HeroInfo *base;
    HeroInfo *h;
    u16 st;
    u16 mode;
    s32 ret;

    st = Heroes[arg0].hero_status;
    if (st & 0x200) {
        SetHeroAction(arg0, 0x22);
        ret = 1;
    } else if (st & 0x2000) {
        SetHeroAction(arg0, 0x24);
        ret = 1;
    } else if (st & 0x400) {
        SetHeroAction(arg0, 0x23);
        ret = 1;
    } else {
        ret = 0;
    }
    if (ret == 0) {
        ArkHeroModeCheck(arg0);
        base = Heroes;
        h = &base[arg0];
        if (h->hero_move->forward_speed != 0) {
            mode = h->hero_mode;
            if (mode != 0x1F && mode != 0x21) {
                SetHeroAction(arg0, 0x1D);
            }
        }
        ProcessHeroAnim(arg0);
    }
}

void ArkHeroMove(u32 arg0) {
    HeroInfo *base;
    HeroInfo *h;
    u16 st;
    u16 mode;
    s32 ret;

    st = Heroes[arg0].hero_status;
    if (st & 0x200) {
        SetHeroAction(arg0, 0x22);
        ret = 1;
    } else if (st & 0x2000) {
        SetHeroAction(arg0, 0x24);
        ret = 1;
    } else if (st & 0x400) {
        SetHeroAction(arg0, 0x23);
        ret = 1;
    } else {
        ret = 0;
    }
    if (ret == 0) {
        ArkHeroModeCheck(arg0);
        base = Heroes;
        h = &base[arg0];
        if (h->hero_move->forward_speed == 0) {
            mode = h->hero_mode;
            if (mode != 0x1F && mode != 0x21) {
                SetHeroAction(arg0, 0x1C);
            }
        }
        if (ArkHeroUpdateSpeed(arg0) != 0) {
            ProcessHeroAnim(arg0);
        }
    }
}

void SetArkHeroWinner(u32 arg0) {
    HeroInfo *base = Heroes;
    HeroInfo *h = &base[arg0];

    h->hero_move->velocity_enable = 0;
    h->hero_move->jump_max = 0;
    h->hero_frozen = 1;
    h->hero_powerup->flags = 0;
    h->hero_ctrl |= 1;
    h->hero_eng->flags &= ~0x21;
    h->hero_status &= 0xDFFF;
    if (h->hero_powerup->sfx != NULL) {
        StopSfx(h->hero_powerup->sfx);
    }
    if (h->hero_eng->sfx != NULL) {
        StopSfx(h->hero_eng->sfx);
    }
    AddCamera(h->hero);
    h->hero_sub->XYZ.y = 0;
    h->hero_pu = 0;
    h->hero_pu_timer = 0;
    RequestHeroAnim(arg0, 0);
    StartHeroVictory(arg0);
}

void ArkHeroWinner(u32 arg0) {
    EXTengine *e;
    EXTengine *f;
    s32 v;
    s32 done;

    done = 0;
    if (arg0 == ArkSidePlayer3) {
        e = Heroes[arg0].hero_eng;
        v = e->XYZ.z;
        if (v > 0x500) {
            e->XYZ.z = v - 0x20;
        } else {
            done = 1;
        }
        if (GameTeams[0] != 0) {
            f = Heroes[arg0].hero_eng;
            if (f->XYZ.x < 0) {
                f->XYZ.x += 0x20;
            }
        }
    }
    if (arg0 == ArkSidePlayer0) {
        e = Heroes[arg0].hero_eng;
        v = e->XYZ.z;
        if (v < -0x500) {
            e->XYZ.z = v + 0x20;
        } else {
            done = 1;
        }
        if (GameTeams[0] != 0) {
            f = Heroes[arg0].hero_eng;
            if (f->XYZ.x > 0) {
                f->XYZ.x -= 0x20;
            }
        }
    }
    if (arg0 == ArkSidePlayer1) {
        e = Heroes[arg0].hero_eng;
        v = e->XYZ.x;
        if (v > 0x500) {
            e->XYZ.x = v - 0x20;
        } else {
            done = 1;
        }
        if (GameTeams[0] != 0) {
            f = Heroes[arg0].hero_eng;
            if (f->XYZ.z < 0) {
                f->XYZ.z += 0x20;
            }
        }
    }
    if (arg0 == ArkSidePlayer2) {
        e = Heroes[arg0].hero_eng;
        v = e->XYZ.x;
        if (v < -0x500) {
            e->XYZ.x = v + 0x20;
        } else {
            done = 1;
        }
        if (GameTeams[0] != 0) {
            f = Heroes[arg0].hero_eng;
            if (f->XYZ.z > 0) {
                f->XYZ.z -= 0x20;
            }
        }
    }
    if (done != 0) {
        CameraMode = 1;
    }
    CheckHeroAnim(arg0);
    if (UpdateHeroVictory(arg0) != 0) {
        FinishLevel();
    }
    ProcessHeroAnim(arg0);
}

void SetArkHeroLose(u32 arg0) {
    HeroInfo *base = Heroes;
    HeroInfo *h = &base[arg0];

    h->hero_move->velocity_enable = 0;
    h->hero_move->jump_max = 0;
    h->hero_frozen = 5;
    h->hero_powerup->flags = 0;
    h->hero_ctrl |= 1;
    h->hero_eng->flags &= ~0x21;
    if (h->hero_powerup->sfx != NULL) {
        StopSfx(h->hero_powerup->sfx);
    }
    if (h->hero_eng->sfx != NULL) {
        StopSfx(h->hero_eng->sfx);
    }
    h->hero_sub->XYZ.y = 0;
    h->hero_pu = 0;
    h->hero_pu_timer = 0;
    SetHeroSeq(arg0, 0x19);
}

void SetArkHeroDie(u32 arg0) {
    HeroInfo *base = Heroes;
    HeroInfo *h = &base[arg0];
    subengine *s;
    GameState *m;
    s32 i;

    h->hero_move->velocity_enable = 0;
    h->hero_move->jump_max = 0;
    h->hero_frozen = 5;
    h->hero_powerup->flags = 0;
    h->hero_ctrl |= 1;
    h->hero_eng->flags &= ~0x21;
    if (h->hero_powerup->sfx != NULL) {
        StopSfx(h->hero_powerup->sfx);
    }
    if (h->hero_eng->sfx != NULL) {
        StopSfx(h->hero_eng->sfx);
    }
    RemoveCamera(h->hero);
    h->hero_sub->XYZ.y = 0;
    h->hero_pu = 0;
    h->hero_pu_timer = 0;
    SetHeroSeq(arg0, 0x20);
    pad_rumble_small(arg0, 0x3C);
    s = h->hero_sub->next;
    if (s != NULL) {
        s = s->next;
        if (s != NULL) {
            s->flags = 0;
        }
    }
    if (arg0 == ArkSidePlayer0) {
        i = 0;
    } else if (arg0 == ArkSidePlayer3) {
        i = 1;
    } else if (arg0 == ArkSidePlayer2) {
        i = 3;
    } else {
        i = (arg0 == ArkSidePlayer1) * 2;
    }
    if (ArkDoorsA[i].sub != NULL) {
        ArkDoorsA[i].sub->unk74 = ArkDoorsA[i].entity;
    }
    m = (GameState *)GameInfo;
    switch (m->mode) {
    case 16:
        CreateNAS(arg0, World_floor_level - 0x50, -0x20, 0x1506, 0x11);
        break;
    case 17:
        if (m->exitFlags & 0x801) {
            ArkWallFlags = 0;
            if (ArkDieEngine.sfx != NULL) {
                StopSfx(ArkDieEngine.sfx);
            }
        } else {
            if (ArkDoorsB[i].flags != NULL) {
                *ArkDoorsB[i].flags |= 0x8000;
            }
            if (ArkDeadWalls == 0) {
                PlaySfx(0x591, &ArkDieEngine.sfx, NULL, 0x1000, 0x1E00, 0);
                ArkDeadWalls = 1;
            }
            if (arg0 == ArkSidePlayer0) {
                ArkWallFlags |= 1;
            }
            if (arg0 == ArkSidePlayer3) {
                ArkWallFlags |= 2;
            }
            if (arg0 == ArkSidePlayer2) {
                ArkWallFlags |= 4;
            }
            if (arg0 == ArkSidePlayer1) {
                ArkWallFlags |= 8;
            }
        }
        break;
    default:
        CreateNAS(arg0, World_floor_level - 0x50, 0, 0x1505, 0x11);
        break;
    }
    Heroes[arg0].hero_hit = 0x3C;
}

void SetArkHeroKick(u32 arg0) {
    HeroInfo *base;
    HeroInfo *h;

    crystal_note("kick", arg0);
    ArkHeroSetSpeed(arg0);
    base = Heroes;
    h = &base[arg0];
    h->hero_move->velocity_enable = 1;
    SetHeroSeq(arg0, 0x1D);
    h->hero_attack_delay += 0x1E;
    if (h->hero_attack_delay > 0x5A) {
        h->hero_attack_delay = 0x5A;
    }
    h->hero_attack_counter = 0;
    h->hero_attack_timer = h->hero_attack_delay;
    PlaySfx(ArkKickFrames[arg0], NULL, &h->hero_eng->XYZ, 0x1000, 0x1E00, 0);
}

void ArkHeroKick(u32 arg0) {
    HeroInfo *base;
    HeroInfo *base2;
    HeroInfo *h;
    subengine *s;
    subengine *sub;
    u16 cnt;
    s32 scale;
    s32 ang;

    s = 0;
    base = Heroes;
    h = &base[arg0];
    cnt = h->hero_attack_counter;
    sub = h->hero_sub;
    scale = (cnt * 0x600) + 0x1000;
    ang = (cnt << 9) + 0x800;
    sub = sub->next;
    if (sub != 0) {
        s = sub->next;
        if (s != 0) {
            s->entity = 0x2001;
            s->xform.scale.vx = scale & 0xFFFF;
            s->xform.scale.vy = scale & 0xFFFF;
            s->xform.scale.vz = scale & 0xFFFF;
            s->scale = ang;
            s->xform.dirty = 1;
            s->flags |= 0x40008021;
        }
    }
    if (ArkHeroRad2ObjectCollision(arg0, (scale & 0xFFFF) >> 3, 0)) {
        Heroes[arg0].hero_attack_timer = 0;
    }
    base2 = Heroes;
    base2[arg0].hero_attack_counter++;
    if (base2[arg0].hero_attack_counter >= 4) {
        SetHeroAction(arg0, 0x1C);
        if (s != 0) {
            s->flags &= 0xFFFF7FFF;
        }
    }
    if (ArkHeroUpdateSpeed(arg0) != 0) {
        ProcessHeroAnim(arg0);
    }
}

void ArkHeroRedKick(u32 arg0) {
    HeroInfo *base;
    HeroInfo *base2;
    HeroInfo *h;
    subengine *a;
    subengine *s;
    u16 cnt;
    s32 v;
    s32 r;

    s = NULL;
    base = Heroes;
    cnt = base[arg0].hero_attack_counter;
    a = base[arg0].hero_sub;
    v = cnt * 0x600 + 0x1000;
    r = (cnt << 9) + 0x800;
    a = a->next;
    if (a != NULL) {
        s = a->next;
        if (s != NULL) {
            s->entity = 0x2007;
            s->xform.scale.vx = v & 0xFFFF;
            s->xform.scale.vy = v & 0xFFFF;
            s->xform.scale.vz = v & 0xFFFF;
            s->scale = r;
            s->xform.dirty = 1;
            s->flags |= 0x40008021;
        }
    }
    if (ArkHeroRad2ObjectCollision(arg0, (v & 0xFFFF) >> 3, 1) != 0) {
        Heroes[arg0].hero_attack_timer = 0;
    }
    base2 = Heroes;
    h = &base2[arg0];
    cnt = h->hero_attack_counter + 1;
    h->hero_attack_counter = cnt;
    if (cnt >= 4) {
        SetHeroAction(arg0, 0x1C);
        if (s != NULL) {
            s->flags &= 0xFFFF7FFF;
        }
    }
    if (ArkHeroUpdateSpeed(arg0) != 0) {
        ProcessHeroAnim(arg0);
    }
}

void ArkHeroGrab(u32 arg0) {
    subengine *a;
    subengine *s;
    HeroInfo *h;
    HeroInfo *b;
    s32 t;
    s32 f;
    s16 w;

    s = NULL;
    a = Heroes[arg0].hero_sub;
    a = a->next;
    if (a != NULL) {
        s = a->next;
        if (s != NULL) {
            s->entity = 0x2003;
            s->flags |= 0x40008021;
            t = sin_cos_table[(((GameFrameCount << 7) & 0xFFF) - 0x400) & 0xFFF].unk2 * 1024 >> 13;
            s->xform.dirty = 1;
            s->xform.scale.vx = t + 0x1000;
            s->xform.scale.vy = t + 0x1000;
            s->xform.scale.vz = t + 0x1000;
            s->scale = 0xA00 - t;
        }
    }
    b = Heroes;
    h = b + arg0;
    h->hero_attack_counter += 1;
    if (h->hero_weapon_timer != 0) {
        w = h->hero_weapon_timer - 1;
        h->hero_weapon_timer = w;
        if (w < 0x91) {
            if (!(HPADS[arg0].dir & 0x4000)) {
                f = 1;
                if (GAME->heroCpu[arg0] != 0) {
                    f = h->hero_ai->AItimer3 < 1U;
                }
                if (f != 0) {
                    FreeGrabbedObject(arg0, 1);
                    goto act;
                }
            } else {
                h->hero_ai->AItimer3 = 2;
            }
        }
    } else {
        FreeGrabbedObject(arg0, 0);
act:
        SetHeroAction(arg0, 0x1C);
        if (s != NULL) {
            s->flags &= 0xFFFF7FFF;
        }
    }
    if (ArkHeroUpdateSpeed(arg0) != 0) {
        ProcessHeroAnim(arg0);
    }
}

void SetArkHeroDead(u32 arg0) {
    SLONG_XYZ sp18;
    EXTengine *temp_v0;
    HeroInfo *base;
    HeroInfo *base2;
    HeroInfo *temp_s0;
    HeroInfo *temp_s0_2;
    _sfx_handler *temp_a0;
    subengine *temp_v1;

    base = Heroes;
    temp_s0 = &base[arg0];
    temp_s0->hero_hit = 0;
    temp_s0->hero_immunity = 0;
    temp_s0->hero_move->velocity_enable = 0;
    temp_s0->hero_move->jump_max = 0;
    temp_s0->hero_health = 0;
    temp_s0->hero_frozen = 2;
    temp_s0->hero_powerup->flags = 0;
    temp_s0->hero_fx->flags = 0;
    temp_s0->hero_pu = 0;
    temp_s0->hero_pu_timer = 0;
    temp_s0->hero_anim->sub = NULL;
    temp_a0 = temp_s0->hero_powerup->sfx;
    if (temp_a0 != NULL) {
        StopSfx(temp_a0);
    }
    temp_s0->hero_status |= 0x2000;
    temp_v1 = temp_s0->hero_sub;
    temp_v1 = temp_v1->next;
    if (temp_v1 != NULL) {
        temp_v1->flags = 0;
        temp_v1 = temp_v1->next;
        if (temp_v1 != NULL) {
            temp_v1->flags = 0;
        }
    }
    base2 = Heroes;
    temp_s0_2 = &base2[arg0];
    temp_v0 = temp_s0_2->hero_eng;
    sp18 = temp_v0->XYZ;
    SpawnModelFx(0, (s32 *)&sp18, &HeroModelBank[DB_BallsEffects]);
    PlaySfx(0x586, NULL, &temp_s0_2->hero_eng->XYZ, 0x1000, 0x1E00, 0);
    HeroBecomeAngel(arg0);
}

void ArkHeroDead(u32 arg0) {
    HeroInfo *base;
    HeroInfo *h;
    u16 st;
    s32 ret;

    st = Heroes[arg0].hero_status;
    if (st & 0x200) {
        SetHeroAction(arg0, 0x22);
        ret = 1;
    } else if (st & 0x400) {
        SetHeroAction(arg0, 0x23);
        ret = 1;
    } else {
        ret = 0;
    }
    if (ret != 0) {
        base = Heroes;
        h = &base[arg0];
        if ((u32)(h->hero_name - 1) < 8) {
            h->hero_sub->u6C.dbase = &HeroModelBank[HeroHooks.HeroModels[*(volatile u16 *)&h->hero_name]];
        } else {
            h->hero_sub->u6C.dbase = NULL;
        }
    } else {
        HeroGhost(arg0);
    }
}

s32 ArkBotAimA(s32 arg0, ArkenoidPos *from, ArkenoidPos *to, s32 angle) {
    s32 i;
    s32 n;
    u16 ang;
    s16 x0;
    s16 z0;
    s16 x1;
    s16 z1;
    s32 dz;
    s32 ox;
    s32 oz;
    s32 dx;
    s32 ez;
    s32 ex;
    s32 num;
    s32 den;
    s32 num2;
    s32 t;

    if (arg0 == ArkSidePlayer0) {
        i = 0;
    } else if (arg0 == ArkSidePlayer3) {
        i = 1;
    } else if (arg0 == ArkSidePlayer2) {
        i = 3;
    } else {
        i = (arg0 == ArkSidePlayer1) * 2;
    }
    n = 0x20 - AiPlayerSkill[arg0].level;
    n -= ArkBotSkill;
    x0 = ArkBotEdgesA[i].x0;
    z0 = ArkBotEdgesA[i].z0;
    x1 = ArkBotEdgesA[i].x1;
    z1 = ArkBotEdgesA[i].z1;
    if (n < 0) {
        n = 0;
    }
    n = ArkBotAimAngles[n];
    /* The empty loops raise angle's ref count (flow.c weights refs by loop depth) so it gets s1. */
    do {
        do {
            do {
                do {
                    ang = angle + (Random(n) - n);
                } while (0);
            } while (0);
        } while (0);
    } while (0);
    to->x = from->x - sin_cos_table[(ang - 0x400) & 0xFFF].unk2;
    to->z = from->z - sin_cos_table[ang & 0xFFF].unk2;
    if (x0 < from->x && x1 < from->x && x0 < to->x && x1 < to->x) {
        return 0;
    }
    if (from->x < x0 && from->x < x1 && to->x < x0 && to->x < x1) {
        return 0;
    }
    if (z0 < from->z && z1 < from->z && z0 < to->z && z1 < to->z) {
        return 0;
    }
    if (from->z < z0 && from->z < z1 && to->z < z0 && to->z < z1) {
        return 0;
    }
    dz = (from->z - to->z) >> 4;
    ox = (x0 - from->x) >> 4;
    oz = (z0 - from->z) >> 4;
    dx = (from->x - to->x) >> 4;
    ez = (z1 - z0) >> 4;
    ex = (x1 - x0) >> 4;
    num = dz * ox - dx * oz;
    den = ez * dx - ex * dz;
    if (den > 0) {
        if (den < num || num < 0) {
            return 0;
        }
    } else {
        if (num < den || num > 0) {
            return 0;
        }
    }
    num2 = ex * oz - ez * ox;
    if (den > 0) {
        if (den < num2 || num2 < 0) {
            return 0;
        }
    } else {
        if (num2 < den || num2 > 0) {
            return 0;
        }
    }
    if (den == 0) {
        return 0;
    }
    t = (num << 8) / den;
    to->x = x0 + ((x1 - x0) * t >> 8);
    to->z = z0 + ((z1 - z0) * t >> 8);
    return 1;
}

s32 ArkBotAimB(s32 arg0, ArkenoidPos *from, ArkenoidPos *to, s32 angle) {
    s32 i;
    s32 n;
    u16 ang;
    s16 x0;
    s16 z0;
    s16 x1;
    s16 z1;
    s32 dz;
    s32 ox;
    s32 oz;
    s32 dx;
    s32 ez;
    s32 ex;
    s32 num;
    s32 den;
    s32 num2;
    s32 t;

    if (arg0 == ArkSidePlayer0) {
        i = 0;
    } else if (arg0 == ArkSidePlayer3) {
        i = 1;
    } else if (arg0 == ArkSidePlayer2) {
        i = 3;
    } else {
        i = (arg0 == ArkSidePlayer1) * 2;
    }
    n = 0x20 - AiPlayerSkill[arg0].level;
    n -= ArkBotSkill;
    x0 = ArkBotEdgesB[i].x0;
    z0 = ArkBotEdgesB[i].z0;
    x1 = ArkBotEdgesB[i].x1;
    z1 = ArkBotEdgesB[i].z1;
    if (n < 0) {
        n = 0;
    }
    n = ArkBotAimAngles[n];
    /* The empty loops raise angle's ref count (flow.c weights refs by loop depth) so it gets s1. */
    do {
        do {
            do {
                do {
                    ang = angle + (Random(n) - n);
                } while (0);
            } while (0);
        } while (0);
    } while (0);
    to->x = from->x - sin_cos_table[(ang - 0x400) & 0xFFF].unk2;
    to->z = from->z - sin_cos_table[ang & 0xFFF].unk2;
    if (x0 < from->x && x1 < from->x && x0 < to->x && x1 < to->x) {
        return 0;
    }
    if (from->x < x0 && from->x < x1 && to->x < x0 && to->x < x1) {
        return 0;
    }
    if (z0 < from->z && z1 < from->z && z0 < to->z && z1 < to->z) {
        return 0;
    }
    if (from->z < z0 && from->z < z1 && to->z < z0 && to->z < z1) {
        return 0;
    }
    dz = (from->z - to->z) >> 4;
    ox = (x0 - from->x) >> 4;
    oz = (z0 - from->z) >> 4;
    dx = (from->x - to->x) >> 4;
    ez = (z1 - z0) >> 4;
    ex = (x1 - x0) >> 4;
    num = dz * ox - dx * oz;
    den = ez * dx - ex * dz;
    if (den > 0) {
        if (den < num || num < 0) {
            return 0;
        }
    } else {
        if (num < den || num > 0) {
            return 0;
        }
    }
    num2 = ex * oz - ez * ox;
    if (den > 0) {
        if (den < num2 || num2 < 0) {
            return 0;
        }
    } else {
        if (num2 < den || num2 > 0) {
            return 0;
        }
    }
    if (den == 0) {
        return 0;
    }
    t = (num << 8) / den;
    to->x = x0 + ((x1 - x0) * t >> 8);
    to->z = z0 + ((z1 - z0) * t >> 8);
    return 1;
}

s32 PickArkPlayer(u32 arg0) {
    s32 sum;
    s32 i;
    s32 r;
    s32 mate;

    mate = Heroes[arg0].hero_teammate;
    sum = 0;
    for (i = 0; i < 4; i++) {
        if (i != arg0 && i != mate && !(Heroes[i].hero_status & 0xFA00)) {
            sum += AiPlayerSkill[i].quality;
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

s32 ArkBotCanHit(s32 arg0, s32 arg1, s32 arg2, u16 arg3, u16 arg4, s32 arg5) {
    ArkenoidPos buf;
    ArkenoidNode *n;
    EXTengine *t;
    ArkenoidNode *best;
    HeroInfo *h;
    HeroInfo *h1;
    HeroInfo *h2;
    s32 dx;
    s32 dz;
    s32 a;
    s32 d;
    s32 r;

    arg2 *= arg2;
    if (GAME->mode < 0xE) {
        goto ret0;
    }
    if (GAME->mode >= 0x11) {
        if (GAME->mode != 0x11) {
            return 0;
        }
        if (GAME->levelFlags & 0x80) {
            n = HeadOfBalls;
            if (n != NULL) {
                HeroInfo *base = Heroes;

                h1 = &base[arg0];
                do {
                    t = n->target;
                    if (t != NULL) {
                        dx = h1->hero_eng->XYZ.x - t->XYZ.x;
                        dz = h1->hero_eng->XYZ.z - t->XYZ.z;
                        if (dx * dx + dz * dz < arg2 && n->unk58 != NULL && n->unk58->status == 2) {
                            goto set_ai;
                        }
                    }
                    n = n->next;
                } while (n != NULL);
            }
        }
    }
    if (Heroes[arg0].hero_attack_timer != 0) {
        return 0;
    }
    best = NULL;
    n = HeadOfBalls;
    if (n != NULL) {
        h = &Heroes[arg0];
    loop:
        /* the loop notes weight these refs for global-alloc as a loop's would, without loop.c
           hoisting the (s16) casts out as it does from a real loop */
        do {
            t = n->target;
            if (t != NULL) {
                dx = h->hero_eng->XYZ.x - t->XYZ.x;
                dz = h->hero_eng->XYZ.z - t->XYZ.z;
                if (dx * dx + dz * dz < arg2 && n->unk58 != NULL && n->unk58->status != 2) {
                    a = get_angle(dx, dz);
                    d = angle_diff(a, h->hero_move->forward_angle);
                    if (arg1 == -1) {
                        if ((s16)arg3 < d) {
                            if (d < (s16)arg4) {
                                best = n;
                            }
                        }
                    } else if (FindExtension((NAS *)n, 0x800) != NULL) {
                        r = ArkBotAimB(arg1, (ArkenoidPos *)&t->XYZ.x, &buf, (u16)a);
                        best = n;
                        if (r != 0) {
                            goto found;
                        }
                    }
                }
            }
        } while (0);
        n = n->next;
        if (n != NULL) {
            goto loop;
        }
    }
    if (best == NULL) {
        return 0;
    }
    if (arg5 == 0) {
        goto ret0;
    }
    if (GameTeams[0] != 0) {
        HeroInfo *base = Heroes;

        h2 = &base[arg0];
        arg1 = h2->hero_teammate;
        t = best->target;
        a = get_angle(h2->hero_eng->XYZ.x - t->XYZ.x, h2->hero_eng->XYZ.z - t->XYZ.z);
        if (FindExtension((NAS *)best, 0x800) == NULL) {
            goto ret0;
        }
        if ((ArkBotAimB(arg1, (ArkenoidPos *)&t->XYZ.x, &buf, (u16)a) ^ 1) == 0) {
            goto ret0;
        }
    }
found:
    return 1;
set_ai:
    h1->hero_ai->AIpad |= 0x2000;
    return 0;
ret0:
    return 0;
}

s32 ArkBallComingAtHero(s32 arg0) {
    ArkenoidNode *n;
    EXTengine *t;
    EXTengine *e;
    HeroInfo *h;
    s32 dx;
    s32 dz;
    s32 lim;
    HeroInfo *base;

    if (GameMode == 0xF) {
        lim = 0x64000;
        n = HeadOfBalls;
        if (n != NULL) {
            base = Heroes;
            h = &base[arg0];
            do {
                t = n->target;
                if (t != NULL) {
                    e = h->hero_eng;
                    dx = e->XYZ.x - t->XYZ.x;
                    dz = e->XYZ.z - t->XYZ.z;
                    if (dx * dx + dz * dz < lim) {
                        if (angle_diff_abs(get_angle(dx, dz), h->hero_move->forward_angle) < 0x2AA) {
                            return 1;
                        }
                    }
                }
                n = n->next;
            } while (n != NULL);
        }
    }
    return 0;
}

/* a debug printf format nothing prints with in retail; its place in .rodata is between two
 * functions' jump tables, so it is defined here */
const char ArkAiDebugFormat[] = "%d ai mode %d target %x %x  angle %x dist %x\n";

void Ark_HeroBot(u32 arg0) {
    ArkenoidPos best = { 0 };
    ArkenoidPos pos;
    s32 dist;
    s32 ang;
    s32 mate;
    EXTbotai *ai;
    NAS *n;
    NAS *node;
    EXTengine *e;
    EXTengine *obj;
    EXTengine *eng;
    EXTmotion *x;
    ArkenoidAiExt *ext;
    s32 min;
    s32 target;
    s32 row;
    s32 col;
    s32 k;
    ArkenoidPos *at;
    s32 range;
    s32 spread;
    s32 dx;
    s32 d;
    s32 r;
    s32 flag;
    s32 v;
    PadState *pad;
    AiSkill *sk;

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
    if (ai->AItimer3 != 0) {
        ai->AItimer3--;
    }
    ai->AIpad = 0;
    mate = Heroes[arg0].hero_teammate;
    if (Heroes[arg0].hero_mode == (u16)HeroActHit || Heroes[arg0].hero_mode == (u16)HeroActDead) {
        ai->AIsleep = 5;
        ai->AImode = 0x14;
    }
    min = 0x7FFFFF;
    n = HeadOfBalls;
    if (ai->TargetPlayer == -1) {
        ai->TargetPlayer = PickArkPlayer(arg0);
    }
    target = ai->TargetPlayer;
    k = (0x20 - AiPlayerSkill[arg0].level) << 4;
    for (; n != NULL; n = n->Group.Child) {
        e = n->Engine;
        if (e != NULL && (ext = (ArkenoidAiExt *)n->FUX) != NULL && ext->status == 1) {
            x = FindExtension((NAS *)n, 0x800);
            /* the ball's heading (the PS1 read it as the 0x16 of its motion, Xa; a view of EXTobject's player read Ymax here) */
            if (x != NULL && ArkBotAimA(arg0, (ArkenoidPos *)&e->XYZ, &pos, (u16)x->Xa) != 0) {
                dx = (e->XYZ.x + k) - (pos.x + k);
                row = e->XYZ.z - pos.z;
                dx = dx * dx;
                d = dx + row * row;
                if (d < min) {
                    min = d;
                    best = pos;
                }
            }
        }
    }
    if (target != -1) {
        row = arg0 == ArkSidePlayer0;
        if (arg0 == ArkSidePlayer2) {
            row = 2;
        }
        if (arg0 == ArkSidePlayer1) {
            row = 3;
        }
        if (target == *ArkWallTargets[row][0]) {
            col = 0;
        } else if (target == *ArkWallTargets[row][1]) {
            col = 1;
        } else if (target == *ArkWallTargets[row][2]) {
            col = 2;
        } else {
            col = 3;
        }
        v = ArkBotWaits[col];
        if (arg0 == ArkSidePlayer3) {
            best.x -= v;
        }
        if (arg0 == ArkSidePlayer0) {
            best.x += v;
        }
        if (arg0 == ArkSidePlayer2) {
            best.z -= v;
        }
        if (arg0 == ArkSidePlayer1) {
            best.x -= v;
        }
    }
    if (GameMode == 0x10) {
        k = (0x20 - AiPlayerSkill[arg0].level) << 5;
        if (k <= 0) {
            k = 1;
        }
        for (node = HeadOfObjects; node != NULL; node = node->Object.Child) {
            obj = node->Engine;
            /* an orb, which Create_ArkPickup gives contains 0x12 (the PS1's 0x24 of its object; a view read past it here, and the
               computer never went for one) */
            if (obj != NULL && node->FUX != NULL && ((EXTobject *)node->FUX)->contains == 0x12) {
                eng = Heroes[arg0].hero_eng;
                dx = eng->XYZ.x - obj->XYZ.x;
                dx += k;
                row = eng->XYZ.z - obj->XYZ.z;
                row += k;
                d = dx * dx + row * row;
                if (d < min) {
                    min = d;
                    best = *(ArkenoidPos *)&obj->XYZ;
                }
            }
        }
    }
    if (min != 0x7FFFFF) {
        ang = get_angle(best.x - Heroes[arg0].hero_eng->XYZ.x,
                        best.z - Heroes[arg0].hero_eng->XYZ.z);
        dist = int_sqrt(min) >> 6;
    } else {
        dist = 0;
        ang = get_angle(ai->TargetXYZ.x - Heroes[arg0].hero_eng->XYZ.x,
                        ai->TargetXYZ.z - Heroes[arg0].hero_eng->XYZ.z);
    }
    if (ai->AItimer2 != 0) {
        if (ArkBallComingAtHero(arg0) != 0) {
            ai->AIpad |= 0x4000;
        } else {
            ai->AItimer2 = 0;
        }
        if (ai->AItimer2 < 0x1E) {
            for (node = HeadOfBalls; node != NULL; node = node->Group.Child) {
                ext = FindExtension((NAS *)node, 0x1000);
                if (ext != NULL && ext->status == 2 && arg0 == (s16)ext->player) {
                    target = ai->TargetPlayer;
                    if (target != -1) {
                        obj = node->Engine;
                        if (obj != NULL) {
                            x = FindExtension((NAS *)node, 0x800);
                            if (x != NULL) {
                                at = (ArkenoidPos *)&obj->XYZ;
                                range = (u16)x->Xa;
                                if (ArkBotAimA(target, at, &pos, range) != 0) {
                                    ai->AItimer2 = 0;
                                    ai->TargetPlayer = -1;
                                    ai->AIpad &= ~0x4000;
                                } else if ((target = GameFrameCount & 3) != arg0 && target != mate &&
                                           ArkBotAimA(target, at, &pos, range) != 0) {
                                    ai->AItimer2 = 0;
                                    ai->TargetPlayer = -1;
                                    ai->AIpad &= ~0x4000;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    switch (ai->AImode) {
    case 3:
        k = AiPlayerSkill[arg0].level * 0x10;
        sk = &AiPlayerSkill[arg0];
        k -= ArkBotSkill;
        if (k <= 0) {
            k = 1;
        }
        spread = Random(k) + 0x100;
        k += spread;
        if (GameMode == 0xF) {
            if (ai->AItimer2 == 0) {
                target = ai->TargetPlayer;
                flag = 0;
                if (target != -1) {
                    if (ai->AItimer1 == 0) {
                        if ((s16)Random(0x18) > sk->level) {
                            ai->AItimer1 = ((0x20 - sk->level) >> 1) + 0x40;
                            if (ai->AItimer1 == 0) {
                                ai->AItimer1 = 1;
                            }
                        } else {
                            flag = 1;
                        }
                    }
                    if (HeroesAllOut == 0) {
                        flag = 1;
                    }
                    if (ArkBotCanHit(arg0, target, k, -0x200, 0x200, 0) != 0) {
                        ai->TargetPlayer = -1;
                        ai->AIpad |= 0x8000;
                    } else {
                        if (ai->AItimer1 != 0) {
                            ai->AItimer1--;
                        }
                        if (ArkBallComingAtHero(arg0) != 0) {
                            ai->AItimer2 = 0x5A;
                            ai->AIpad |= 0x4000;
                        } else if (ArkBotCanHit(arg0, target, k, -0x200, 0x200, flag) != 0) {
                            ai->TargetPlayer = -1;
                            ai->AIpad |= 0x8000;
                        }
                    }
                } else {
                    if (ai->AItimer1 != 0) {
                        ai->AItimer1--;
                    }
                    if (ArkBallComingAtHero(arg0) != 0) {
                        ai->AItimer2 = 0x5A;
                        ai->AIpad |= 0x4000;
                    }
                }
            }
        } else {
            target = ai->TargetPlayer;
            flag = 0;
            if (target != -1) {
                if (ai->AItimer1 == 0) {
                    if ((s16)Random(0x20) > sk->level) {
                        ai->AItimer1 = ((0x20 - sk->level) >> 1) + 0x20;
                        if (ai->AItimer1 == 0) {
                            ai->AItimer1 = 1;
                        }
                    } else {
                        flag = 1;
                    }
                }
                if (HeroesAllOut == 0) {
                    flag = 1;
                }
                if (ArkBotCanHit(arg0, target, k, -0x200, 0x200, flag) != 0) {
                    if ((GameLevelFlags & 0x80) && (u16)ArkRedKickTimer == 0) {
                        ai->AIpad |= 0x2000;
                    } else {
                        ai->TargetPlayer = -1;
                        ai->AIpad |= 0x8000;
                    }
                } else if (ai->AItimer1 != 0) {
                    ai->AItimer1--;
                }
            }
        }
        if (dist != 0) {
            eng = Heroes[arg0].hero_eng;
            dx = eng->XYZ.x - best.x;
            r = eng->XYZ.z - best.z;
            if (arg0 == ArkSidePlayer3 || arg0 == ArkSidePlayer0) {
                v = abs(dx);
            } else {
                v = abs(r);
            }
            v += (AiPlayerSkill[arg0].level + ArkBotSkill) << 5;
            if (abs(v) > 0x280) {
                if (dist < v) {
                    ai->AIpad |= 0xF00;
                }
                ai->AIang = ang;
                ai->AIpad |= DirPadBits[(ang >> 9) & 7];
            }
        } else {
            ai->AImode = 1;
        }
        break;
    case 4:
        if (dist != 0) {
            goto abort;
        }
        eng = Heroes[arg0].hero_eng;
        dx = eng->XYZ.x - ai->TargetXYZ.x;
        row = eng->XYZ.z - ai->TargetXYZ.z;
        d = int_sqrt(dx * dx + row * row) >> 6;
        if (d < 0x80) {
            ai->AIsleep = Random(0x3C) + 0x1E;
            ai->AImode = 5;
        } else {
            ai->AIang = ang;
            ai->AIpad |= DirPadBits[(ang >> 9) & 7];
        }
        break;
    case 21:
        if (dist != 0) {
            goto abort;
        }
        if (Heroes[arg0].hero_mode != 0x1E) {
            ai->AImode = 1;
        }
        break;
    case 5:
        if (dist == 0) {
            if (ai->AIsleep == 0) {
                ai->AImode = 0x15;
                ai->AIpad |= 0x1000;
            }
            break;
        }
    abort:
        ai->AImode = 3;
        ai->AIaborted_mode = 0;
        break;
    case 20:
        break;
    default:
        ai->TargetXYZ = Heroes[arg0].hero_eng->XYZ;
        if (arg0 == ArkSidePlayer3 || arg0 == ArkSidePlayer0) {
            ai->TargetXYZ.x = Random(0x400) - 0x200;
        } else {
            ai->TargetXYZ.z = Random(0x400) - 0x200;
        }
        ai->AImode = 4;
        break;
    }
    pad = &Pads[arg0];
    set_joypad((u8 *)pad, ai->AIpad);
    pad->angle.w = ai->AIang;
}

void FinishArkLevel(void) {
    s32 best = 0;
    s32 idx = -1;
    s32 i;
    HeroInfo *h;

    for (i = 0; i < 4; i++) {
        h = &Heroes[i];
        if ((h->hero_status & 0xFA00) == 0 && best < h->hero_health) {
            best = h->hero_score;
            idx = i;
        }
    }
    if (idx != -1) {
        for (i = 0; i < 4; i++) {
            h = &Heroes[i];
            if ((h->hero_status & 0xFA00) == 0 && i != idx) {
                h->hero_score = 0;
                h->hero_health = 0;
                h->hero_status |= 0x2000;
            }
        }
    }
}

NAS *CreateBall(NAS *arg0) {
    NAS *nas;
    ArkenoidEng *src;
    ArkenoidEng *eng;
    ArkenoidFux *fux;
    EXTmotion *dst;
    EXTmotion *srcm;
    s32 dir;

    nas = NULL;
    if (arg0 != NULL) {
        src = (ArkenoidEng *)arg0->Engine;
        if (src != NULL) {
            nas = CreateNAS(src->x, src->pad14, src->z, 0x1501, 0x11);
            if (nas != NULL) {
                eng = (ArkenoidEng *)nas->Engine;
                if (eng != NULL) {
                    eng->flags |= 0x8000;
                    if (eng->sub != NULL) {
                        eng->sub->flags |= 0x8000;
                    }
                    fux = (ArkenoidFux *)nas->FUX;
                    if (fux != NULL) {
                        fux->flag = 1;
                        dst = FindExtension(nas, 0x800);
                        if (dst != NULL) {
                            srcm = FindExtension(arg0, 0x800);
                            if (srcm != NULL) {
                                dst->Xacc = 4;
                                dst->Xdec = 1;
                                dst->Xvel = srcm->Xvel;
                                dst->Xmax = srcm->Xmax;
                                dir = srcm->Xa;
                                srcm->Xa = (dir + 0x2AA) & 0xFFF;
                                src->x -= sin_cos_table[(srcm->Xa - 0x400) & 0xFFF].unk2 * 128 >> 12;
                                src->z -= sin_cos_table[srcm->Xa & 0xFFF].unk2 * 128 >> 12;
                                if (dst->Xmax < 0x50) {
                                    dst->Xmax = 0x50;
                                }
                                if (dst->Xvel < dst->Xmax) {
                                    dst->Xvel = dst->Xmax;
                                }
                                dst->Xa = (dir - 0x2AA) & 0xFFF;
                                eng->x -= sin_cos_table[(dst->Xa - 0x400) & 0xFFF].unk2 * 128 >> 12;
                                eng->z -= sin_cos_table[dst->Xa & 0xFFF].unk2 * 128 >> 12;
                            }
                        }
                    }
                }
            }
        }
    }
    return nas;
}

void ArkSpawnBall(void) {
    NAS *nas;
    EXTengine *eng;
    EXTobject *fux;
    EXTmotion *mot;
    s32 dir;
    s32 n;

    nas = HeadOfBalls;
    n = 0;
    if (nas != NULL) {
        do {
            nas = nas->Group.Child;
            n++;
        } while (nas != NULL);
    }
    if (n < 8) {
        nas = CreateNAS(((ArkenoidSpawn *)ArkBallSpawner)->x, ((ArkenoidSpawn *)ArkBallSpawner)->y, ((ArkenoidSpawn *)ArkBallSpawner)->z, 0x1501, 0x11);
        if (nas != NULL) {
            eng = nas->Engine;
            if (eng != NULL) {
                eng->flags |= 0x8000;
                if (eng->Engine != NULL) {
                    eng->Engine->flags |= 0x8000;
                }
                fux = (EXTobject *)nas->FUX;
                if (fux != NULL) {
                    fux->status = 1;
                    fux->can_do = 0x40;
                    mot = FindExtension(nas, 0x800);
                    if (mot != NULL) {
                        mot->Xacc = 4;
                        mot->Xdec = 1;
                        mot->Xvel = 0x80;
                        mot->Xmax = 0x80;
                        dir = ((ArkenoidSpawn *)ArkBallSpawner)->dir;
                        mot->Xa = dir;
                        eng->XYZ.x = sin_cos_table[(dir - 0x400) & 0xFFF].unk2 * 13 >> 7;
                        eng->XYZ.z = sin_cos_table[dir & 0xFFF].unk2 * 13 >> 7;
                    }
                }
                PlaySfx(0x5C1, NULL, NULL, 0x1000, 0x1E00, 0);
            }
        }
    }
}

void InitBall(NAS *nas) {
    EXTengine *eng;
    EXTengine *e;
    EXTengine *e1;
    EXTobject *obj;
    EXTmotion *mot;
    subengine *sub;
    u8 *ext;
    s32 i;

    eng = nas->Engine;
    if (eng != NULL) {
    eng->sub->flags |= 0x02000000;
    eng->flags &= 0xFFFF7FFF;
    nas->Class |= 0x2000;
    obj = (EXTobject *)AddObject(nas);
    if (obj != NULL) {
        mot = AddMotion(nas);
        if (mot != NULL) {
            LinkObject(nas);
            AddSolid(nas, 0x300);
            nas->FUX = (EXT *)obj;
            obj->whatami = 1;
            obj->owner = 0x63;
            obj->status = 0;
            mot->Mass = 0x100;
            mot->Za = 0;
            mot->Zvel = 0;
            mot->Zmax = 0;
            mot->Zacc = 3;
            mot->Zdec = 3;
            mot->Ftime = 0;
        }
    }
    eng->XYZ.y = World_floor_level - 0x80;
    eng->xform.order = 2;
    eng->sub->u6C.dbase = &HeroModelBank[DB_BallsEffects];
    if (GameMode == 0xF) {
        eng->sub->entity = 0x2017;
    } else {
        eng->sub->entity = 0x2009;
    }
    AddToGroup((NAS **)&HeadOfBalls, nas);
    e1 = AddExtEngine(nas, 1);
    if (e1 != NULL) {
        sub = e1->sub;
        sub->u6C.dbase = &HeroModelBank[DB_BallsEffects];
        if (GameMode == 0xF) {
            sub->entity = 0x2016;
        } else {
            sub->entity = 0x200B;
        }
        e1->flags |= 0x22000021;
        sub->flags |= 0x22000021;
        e1->flags &= 0xFFFF7FFF;
    }
    e = AddExtEngine(nas, 1);
    if (e != NULL) {
        sub = e->sub;
        e->xform.order = 0;
        e->xform.hasScale = 0;
        e->flags &= 0xFFFF7FFF;
        sub->u6C.dbase = &HeroModelBank[DB_BallsEffects];
        if (GameMode == 0xE) {
            sub->entity = 0x200C;
            sub->scale = 0xB00;
            sub->flags |= 0x42000021;
            ext = AddExt(nas, sizeof(EXT) + 0x68, 0x10000000);
            if (ext != NULL) {
                i = 7;
                ext += i;
                do {
                    ext[sizeof(EXT) + 0x60] = 0;
                    i--;
                    ext--;
                } while (i >= 0);
                eng_add_subs_n(e, 6);
                for (sub = sub->next; sub != NULL; sub = sub->next) {
                    sub->xform.order = 0;
                    sub->xform.hasScale = 1;
                    sub->u6C.dbase = &HeroModelBank[DB_BallsEffects];
                    sub->entity = 0x200D;
                    sub->flags = (sub->flags & 0xFFFF7FFF) | 0x42000021;
                    sub->scale = 0xC00;
                }
            }
        } else {
            sub->entity = 0;
        }
    }
    }
}

/* The side (0-3) a player defends. */
static inline s32 ArkPlayerSide(s32 player) {
    if (player == ArkSidePlayer0) {
        return 0;
    }
    if (player == ArkSidePlayer3) {
        return 1;
    }
    if (player == ArkSidePlayer2) {
        return 3;
    }
    return (player == ArkSidePlayer1) * 2;
}

void PlotBall(NAS *nas) {
    EXTengine *eng;
    EXTobject *obj;
    EXTmotion *mot;
    EXTengine *e2;
    subengine *sub;
    ArkenoidTrail *trail;
    s32 hide;
    s32 done;
    s16 k;
    s32 ang;
    s16 d;
    s32 dx;
    s32 dz;
    s32 y;
    s32 dist;
    s32 sc;
    s32 i;
    s32 idx;
    s32 yv;
    s16 shade;
    s16 pl;

    hide = 0;
    eng = nas->Engine;
    done = 0;
    if (eng == NULL) {
        return;
    }
    eng->OldXYZ = eng->XYZ;
    obj = (EXTobject *)nas->FUX;
    if (obj == NULL) {
        return;
    }
    mot = FindExtension(nas, 0x800);
    if (mot != NULL) {
        if (mot->Ftime != 0) {
            mot->Ftime--;
        }
        if (mot->Xvel < mot->Xmax) {
            mot->Xvel += mot->Xacc;
            if (mot->Xvel > mot->Xmax) {
                mot->Xvel = mot->Xmax;
            }
        }
        if (mot->Xvel > mot->Xmax) {
            mot->Xvel -= mot->Xdec;
            if (mot->Xvel < mot->Xmax) {
                mot->Xvel = mot->Xmax;
            }
        }
        eng->XYZ.x -= (mot->Xvel * sin_cos_table[(mot->Xa - 0x400) & 0xFFF].unk2) >> 12;
        eng->XYZ.z -= (mot->Xvel * sin_cos_table[mot->Xa & 0xFFF].unk2) >> 12;
        if (obj->timer != 0) {
            obj->timer--;
        }
        switch (obj->status) {
        case 0:
            hide = 1;
            if ((((GameState *)GameInfo)->pause & 0x04000000) ||
                (((GameState *)GameInfo)->exitFlags & 0x1000)) {
                mot->Xvel = 0;
                mot->Xacc = 0;
                mot->Xdec = 0;
                eng->XYZ.x = 0x2000;
                eng->XYZ.y = 0x2000;
                eng->XYZ.z = 0x2000;
                eng->flags &= ~0x8000;
                break;
            }
            if ((u16)ArkBallCount < 4) {
                idx = BallSpeedFrames[ArkBallCount][Random(2)];
            } else {
                idx = Random(4);
            }
            if (FloorLinks[idx].timer2 == 0) {
                ArkBallCount = -1;
                eng->XYZ = ((SLONG_XYZ *)ArkBumpers)[idx];
                FloorLinks[idx].timer2 = 0x1F;
                obj->countdown = 0xF;
                obj->status = 12;
            }
            break;
        case 12:
            hide = 1;
            if (obj->countdown != 0) {
                obj->countdown--;
                break;
            }
            e2 = eng->Engine;
            eng->flags |= 0x8000;
            if (e2 != NULL) {
                e2->flags |= 0x8000;
            }
            ang = get_angle(eng->XYZ.x, eng->XYZ.z);
            mot->Xa = ang;
            mot->Za = ang;
            ang = Random(0x1C7);
            mot->Xacc = 4;
            mot->Zvel = 0;
            mot->Xdec = hide;
            mot->Za = (mot->Za + ((u16)ang - 0xE3)) & 0xFFF;
            obj->timer = 0x14;
            PlaySfx(0x5A0, &eng->sfx, &eng->XYZ, 0x1000, 0x1E00, 0);
            switch (((GameState *)GameInfo)->mode) {
            case 17:
                mot->Yvel = 0x40;
                mot->Ymax = 0x50;
                mot->Yacc = 6;
                mot->Ydec = 0;
                mot->Ydir = 0;
                mot->Xvel = 0x50;
                obj->status = 6;
                mot->Xmax = 0x50;
                break;
            case 16:
                mot->Ymax = 0x60;
                mot->Yacc = 3;
                mot->Xvel = 0x20;
                mot->Yvel = 0x10;
                mot->Ydec = 0;
                mot->Ydir = 0;
                obj->status = 6;
                mot->Xmax = 0x50;
                break;
            case 15:
                eng->XYZ.y = World_floor_level - 0x100;
                mot->Ymax = 0x60;
                mot->Ydir = 0xFF;
                mot->Yvel = 0x30;
                mot->Yacc = 0;
                mot->Ydec = 6;
                mot->Xvel = 0x20;
                obj->status = 6;
                mot->Xmax = 0x30;
                break;
            default:
                eng->XYZ.y = World_floor_level - 0x100;
                mot->Yvel = 0x30;
                mot->Ymax = 0x60;
                mot->Ydir = 0xFF;
                mot->Yacc = 0;
                mot->Ydec = 6;
                mot->Xvel = 0x20;
                obj->status = 6;
                mot->Xmax = 0x50;
                break;
            }
            obj->player = -1;
            obj->owner = -1;
            break;
        case 6:
            if (((s32 (*)(EXTengine *, EXTobject *))ArkTestLaunchBounds)(eng, obj) != 0) {
                hide = 1;
            } else {
                mot->Xa = mot->Za;
                mot->Za = 0;
                obj->status = 8;
            }
        case 8:
            mot->Yvel += mot->Yacc - mot->Ydec;
            if (mot->Yvel < 0) {
                mot->Yvel = 0;
            }
            if (mot->Yvel > mot->Ymax) {
                mot->Yvel = mot->Ymax;
            }
            if (mot->Ydir != 0) {
                eng->XYZ.y -= mot->Yvel;
            } else {
                eng->XYZ.y += mot->Yvel;
            }
            if (mot->Yvel == 0) {
                mot->Yacc = mot->Ydec;
                mot->Ydec = 0;
                mot->Ydir = 0;
            }
            if (mot->Ydir != 0) {
                break;
            }
            eng->XYZ.y += 0x60;
            if (ApplyContourMoved(eng) != 0) {
                obj->can_do |= 0x400;
                if (nas->UserInfo.flags == 0) {
                    PlaySfx(BallFramesA[Random(4)], &eng->sfx, &eng->XYZ, 0x1000, 0x1E00, 0);
                    nas->UserInfo.flags |= 1;
                }
                if (((GameState *)GameInfo)->mode == 0x10) {
                    mot->Yvel = mot->Yvel >> 2;
                } else {
                    mot->Yvel = mot->Yvel >> 1;
                }
                mot->Ydec = mot->Yacc;
                mot->Yacc = 0;
                mot->Ydir = 0xFF;
                if (mot->Yvel < 8) {
                    obj->status = 1;
                    obj->can_do |= 0x400;
                }
            }
            if (obj->can_do & 0x400) {
                d = ((s16 (*)(EXTengine *, s32))ArkBounceOnBounds)(eng, mot->Xa);
                if (d != -1) {
                    k = angle_diff(((u16)mot->Xa + 0x800) & 0xFFF, d);
                    if (abs(k) < 8) {
                        k = Random(0x10) + 8;
                    }
                    mot->Xa = (d + k) & 0xFFF;
                    mot->Zmax = 0;
                    PlaySfx(BallFramesB[Random(6)], NULL, &eng->XYZ, 0x1000, 0x1E00, 0);
                }
                if (((s32 (*)(EXTengine *, EXTobject *, s32))ArkTestOutOfBounds)(eng, obj, 0) != 0) {
                    obj->countdown = 4;
                    switch (((GameState *)GameInfo)->mode) {
                    case 17:
                        obj->status = 0x63;
                        break;
                    case 15:
                    case 16:
                        obj->status = 4;
                        mot->Yvel = 0x80;
                        mot->Ymax = 0x60;
                        mot->Yacc = 8;
                        mot->Ydec = 0;
                        break;
                    default:
                        obj->status = 0x11;
                        break;
                    }
                    i = ArkPlayerSide(obj->player);
                    BLINK_D38[i].timer2 = 4;
                    BLINK_D38[i].timer = 0x20;
                    break;
                }
            }
            eng->XYZ.y -= 0x60;
            break;
        case 3:
            if (((s32 (*)(EXTengine *, EXTobject *))ArkTestLaunchBounds)(eng, obj) != 0) {
                hide = 1;
            } else {
                mot->Xa = mot->Za;
                mot->Za = 0;
                PlaySfx(BallFramesA[Random(4)], &eng->sfx, &eng->XYZ, 0x1000, 0x1E00, 0);
                obj->status = 1;
            }
            eng->XYZ.y = eng->XYZ.y - ApplyContour(eng) - 0x60;
            break;
        case 1:
            d = ((s16 (*)(EXTengine *, s32))ArkBounceOnBounds)(eng, mot->Xa);
            if (d != -1) {
                k = angle_diff(((u16)mot->Xa + 0x800) & 0xFFF, d);
                if (abs(k) < 8) {
                    k = Random(0x10) + 8;
                }
                mot->Xa = (d + k) & 0xFFF;
                mot->Zmax = 0;
                PlaySfx(BallFramesB[Random(6)], NULL, &eng->XYZ, 0x1000, 0x1E00, 0);
            }
            if (((s32 (*)(EXTengine *, EXTobject *, s32))ArkTestOutOfBounds)(eng, obj, 0) != 0) {
                obj->countdown = 8;
                switch (((GameState *)GameInfo)->mode) {
                case 17:
                    obj->countdown = 0x10;
                    obj->status = 0x63;
                    break;
                case 15:
                case 16:
                    obj->status = 4;
                    mot->Yvel = 0x80;
                    mot->Ymax = 0x60;
                    mot->Yacc = 8;
                    mot->Ydec = 0;
                    break;
                default:
                    obj->status = 0x11;
                    break;
                }
                i = ArkPlayerSide(obj->player);
                BLINK_D38[i].timer2 = 4;
                BLINK_D38[i].timer = 0x20;
                break;
            }
            CalcArkInfluence(mot);
            eng->XYZ.y = eng->XYZ.y - ApplyContour(eng) - 0x60;
            break;
        case 0x63:
            if (obj->countdown != 0) {
                obj->countdown--;
            } else {
                done = 1;
            }
            if ((((s32 (*)(EXTengine *, EXTobject *, s32))ArkTestOutOfBounds)(eng, obj, 0) ^ 1) != 0) {
                obj->status = 1;
                break;
            }
            mot->Xa = get_angle(-eng->XYZ.x, -eng->XYZ.z);
            if (((s32 (*)(EXTengine *, EXTobject *, s32))ArkTestOutOfBounds)(eng, obj, 1) != 0 || done != 0) {
                obj->status = 4;
                mot->Yvel = 0x20;
                mot->Ymax = 0x60;
                mot->Yacc = 6;
                mot->Ydec = 0;
            }
            eng->XYZ.y = eng->XYZ.y - ApplyContour(eng) - 0x60;
            break;
        case 0x11:
            if (obj->countdown != 0) {
                if (--obj->countdown == 0) {
                    eng->flags |= 0x40000021;
                    eng->sub->flags |= 0x40000021;
                    eng->sub->scale = 0x400;
                    e2 = eng->Engine;
                    if (e2 != NULL) {
                        e2->flags |= 0x40000000;
                        e2->sub->flags |= 0x40000000;
                        e2->sub->scale = 0x400;
                    }
                }
            } else {
                eng->sub->scale += 0x200;
                e2 = eng->Engine;
                hide = 1;
                if (e2 != NULL) {
                    e2->sub->scale += 0x200;
                    if ((s16)e2->sub->scale >= 0x1000) {
                        e2->sub->scale = 0xFFF;
                        done = hide;
                    }
                }
            }
            if (((s32 (*)(EXTengine *, EXTobject *, s32))ArkTestOutOfBounds)(eng, obj, 1) != 0 || done != 0) {
                obj->status = 0x12;
            }
            eng->XYZ.y = eng->XYZ.y - ApplyContour(eng) - 0x60;
            break;
        case 4:
            if (obj->countdown != 0) {
                if (--obj->countdown == 0) {
                    eng->flags |= 0x40000021;
                    eng->sub->flags |= 0x40000021;
                    eng->sub->scale = 0x400;
                    eng->sub->otz = 0x100;
                    e2 = eng->Engine;
                    if (e2 != NULL) {
                        e2->flags |= 0x40000000;
                        e2->sub->flags |= 0x40000000;
                        e2->sub->scale = 0x400;
                    }
                }
            } else {
                eng->sub->scale += 0x200;
                e2 = eng->Engine;
                hide = 1;
                if (e2 != NULL) {
                    e2->sub->scale += 0x200;
                    if ((s16)e2->sub->scale >= 0x1000) {
                        e2->sub->scale = 0xFFF;
                        done = hide;
                    }
                }
            }
            if (((GameState *)GameInfo)->mode != 17) {
                mot->Xvel >>= 1;
                mot->Xmax >>= 1;
            }
            mot->Yvel += mot->Yacc - mot->Ydec;
            if (mot->Yvel < 0) {
                mot->Yvel = 0;
            }
            if (mot->Yvel > mot->Ymax) {
                mot->Yvel = mot->Ymax;
            }
            yv = mot->Yvel;
            eng->XYZ.y += yv;
            if (((s32 (*)(EXTengine *, EXTobject *, s32, s32))ArkTestOutOfBounds)(eng, obj, 1, yv) != 0 ||
                done != 0) {
                obj->status = 0x12;
            }
            break;
        case 2:
            obj->can_do |= 0x80;
            if ((u16)obj->player >= 4) {
                mot->Xvel = 0x30;
                mot->Xmax = 0x30;
                obj->status = 1;
                break;
            }
            AlignGrabBall(eng, mot, obj);
            break;
        case 0x12:
            if (obj->whatami != 2) {
                obj->can_do &= 0xFF7F;
                pl = obj->player;
                if (!(Heroes[pl].hero_status & 0xFA00)) {
                    PlaySfx(BallFramesC[pl], NULL, NULL, 0x1000, 0x1E00, 0);
                    pl = obj->player;
                    if (pl != -1) {
                        ArkBallCount = ArkPlayerSide(pl);
                    }
                    if ((((GameState *)GameInfo)->cheats & 0x80000001) != 0x80000001) {
                        if ((((GameState *)GameInfo)->levelFlags & 0x40) &&
                            ((GameState *)GameInfo)->teams != 0) {
                            if (((GameState *)GameInfo)->heroCpu[obj->player] != 0) {
                                obj->player = ((GameState *)GameInfo)->teamLeader[1];
                            } else {
                                obj->player = ((GameState *)GameInfo)->teamLeader[0];
                            }
                            if (Heroes[obj->player].hero_score != 0) {
                                Heroes[obj->player].hero_score--;
                                Heroes[obj->player].hero_score_displayed = Heroes[obj->player].hero_score;
                            }
                        } else if (Heroes[obj->player].hero_score != 0) {
                            Heroes[obj->player].hero_score--;
                            Heroes[obj->player].hero_health--;
                            Heroes[obj->player].hero_score_displayed = Heroes[obj->player].hero_score;
                        }
                        if ((((GameState *)GameInfo)->cheats & 0x80000002) != 0x80000002 &&
                            Heroes[obj->player].hero_score == 0) {
                            if (obj->player == ArkBallTimer) {
                                ArkBallTimer = -1;
                            }
                            Heroes[obj->player].hero_status |= 0x2000;
                            if (((GameState *)GameInfo)->levelFlags & 0x40) {
                                pl = Heroes[obj->player].hero_teammate;
                                if (pl != -1) {
                                    Heroes[pl].hero_status |= 0x2000;
                                }
                            }
                        }
                    }
                }
            }
            KillNAS(nas);
            return;
        }
        mot->Zvel = 0;
    }
    dx = eng->XYZ.x - eng->OldXYZ.x;
    dz = eng->XYZ.z - eng->OldXYZ.z;
    eng->xform.rot.vy += (((get_angle(dx, dz) & 0xFFF) - eng->xform.rot.vy) << 20) >> 21;
    dist = int_sqrt(dx * dx + dz * dz) >> 5;
    eng->xform.dirty = 1;
    dx = ((eng->XYZ.x + 0x800) >> 9) + 1;
    dz = ((eng->XYZ.z + 0x800) >> 9) + 1;
    eng->xform.rot.vx -= dist;
    if (dx >= 10) {
        dx = 9;
    }
    if (dx < 0) {
        dx = 0;
    }
    if (dz >= 10) {
        dz = 9;
    }
    if (dz < 0) {
        dz = 0;
    }
    shade = BallSpeedTable[9 - dz][dx];
    switch (obj->status) {
    case 4:
    case 0x12:
        shade = 0x200;
        break;
    case 0x63:
    case 2:
        break;
    default:
        TestArkObjectObstacles(eng, obj);
        break;
    }
    eng->sub->otz = shade;
    e2 = eng->Engine;
    if (e2 == NULL) {
        return;
    }
    e2->XYZ = eng->XYZ;
    e2->sub->otz = shade;
    /* the level's GetContour hook */
    y = eng->XYZ.y - LevelSpecs.GetContour(eng);
    e2 = e2->Engine;
    if (e2 == NULL) {
        return;
    }
    e2->XYZ = eng->XYZ;
    e2->XYZ.y = y;
    e2->sub->otz = shade;
    sub = e2->sub;
    if (hide != 0) {
        e2->flags &= ~0x8000;
    } else {
        e2->flags |= 0x8000;
    }
    sub->XYZ.y = y - eng->XYZ.y;
    trail = FindExtension(nas, 0x10000000);
    if (trail == NULL) {
        return;
    }
    k = 0;
    sub = sub->next;
    sc = 0x1000;
    while (sub != NULL) {
        if (trail->on[k] != 0) {
            sub->flags |= 0x8000;
        } else {
            sub->flags &= ~0x8000;
        }
        sub->XYZ.x = trail->pos[k].x - e2->XYZ.x;
        sub->XYZ.y = trail->pos[k].y - (e2->XYZ.y + e2->sub->XYZ.y);
        sub->XYZ.z = trail->pos[k].z - e2->XYZ.z;
        sub->xform.scale.vz = sc;
        sub->xform.scale.vx = sc;
        sc -= 0x180;
        sub->xform.dirty = 1;
        if (sc < 0x100) {
            sc = 0x100;
        }
        sub->scale = 0x1000 - (sc >> 1);
        sub = sub->next;
        k++;
    }
    for (k = 7; k > 0; k--) {
        trail->pos[k].x = trail->pos[k - 1].x;
        trail->pos[k].y = trail->pos[k - 1].y;
        trail->pos[k].z = trail->pos[k - 1].z;
        trail->on[k] = trail->on[k - 1];
    }
    if (hide == 0 && (nas->UserInfo.flags & 1)) {
        trail->on[0] = 1;
        trail->pos[0] = e2->XYZ;
    }
}

void CalcArkInfluence(EXTmotion *m) {
    s32 sx;
    s32 sz;
    s32 ax;
    s32 az;
    s32 speed;
    s32 angle;
    s32 t;
    s32 x1;
    s32 z1;
    s16 vel;
    s32 scale;

    if (GameMode == 0x11) {
        sx = abs((sin_cos_table[(ArkFloorTiltX - 0x400) & 0xFFF].unk2 * 5) >> 3);
        sz = abs((sin_cos_table[(ArkFloorTiltZ - 0x400) & 0xFFF].unk2 * 5) >> 3);
        az = 0;
        ax = (ArkFloorTiltX < 0) ? 0x800 : 0;
        if (ArkFloorTiltX > 0) {
            ax = 0;
        }
        if (ArkFloorTiltZ < 0) {
            az = 0x400;
        }
        if (ArkFloorTiltZ > 0) {
            az = 0xC00;
        }
        scale = (s16)sx;
        x1 = (scale * sin_cos_table[(ax - 0x400) & 0xFFF].unk2) >> 12;
        z1 = (scale * sin_cos_table[ax].unk2) >> 12;
        scale = (s16)sz;
        t = (scale * sin_cos_table[(az - 0x400) & 0xFFF].unk2) >> 12;
        x1 += t;
        t = (scale * sin_cos_table[az].unk2) >> 12;
        angle = get_angle(x1, z1 + t);
        m->Zvel = (sx + sz) >> 6;
        m->Za = angle;
    }
    speed = m->Zvel;
    if (speed != 0) {
        vel = m->Xvel;
        x1 = (vel * sin_cos_table[((u16)m->Xa - 0x400) & 0xFFF].unk2) >> 12;
        z1 = (vel * sin_cos_table[(u16)m->Xa & 0xFFF].unk2) >> 12;
        t = (speed * sin_cos_table[((u16)m->Za - 0x400) & 0xFFF].unk2) >> 12;
        x1 += t;
        t = (speed * sin_cos_table[(u16)m->Za & 0xFFF].unk2) >> 12;
        m->Xa = get_angle(x1, z1 + t) & 0xFFF;
    }
}

void FreeGrabbedObject(u32 arg0, bool arg1) {
    VECTOR sp18;
    HeroInfo *hs;
    HeroInfo *h;
    EXTengine *hero;
    EXTmotion *mot;
    EXTengine *eng;
    NAS *nas;
    EXTobject *obj;
    s32 dir;
    s32 a;
    s32 spd;

    hs = Heroes;
    h = &hs[arg0];
    if (h->hero_eng->sfx != NULL) {
        StopSfx(h->hero_eng->sfx);
    }
    hero = h->hero_eng;
    if (hero != NULL) {
        nas = HeadOfSolids;
        if (nas != NULL) {
            do {
                eng = nas->Engine;
                if (eng != NULL) {
                    if (eng != hero) {
                        obj = FindExtension(nas, 0x1000);
                        if (obj != NULL && obj->status == 2 && arg0 == obj->player) {
                            mot = FindExtension(nas, 0x800);
                            if (mot != NULL) {
                                spd = 0x30;
                                if (arg1) {
                                    PlaySfx(ArkGrabTimes[arg0 + 8], NULL, &Heroes[arg0].hero_eng->XYZ, 0x1000, 0x1E00, 0);
                                    spd = 0xE0;
                                }
                                mot->Xvel = spd;
                                mot->Xmax = spd;
                                if (sub_find_point(hero, hero->sub, 4, &sp18) != NULL) {
                                    dir = get_angle(-eng->XYZ.x + sp18.vx, -eng->XYZ.z + sp18.vz);
                                } else {
                                    dir = get_angle(-eng->XYZ.x + hero->XYZ.x, -eng->XYZ.z + hero->XYZ.z);
                                }
                                a = angle_diff(hero->xform.rot.vy, dir);
                                if (a > 0x220) {
                                    a = 0x220;
                                }
                                if (a < -0x220) {
                                    a = -0x220;
                                }
                                a += hero->xform.rot.vy;
                                a &= 0xFFF;
                                *(volatile s16 *)&mot->Xa = a;
                                eng->XYZ.x -= mot->Xvel * sin_cos_table[(mot->Xa - 0x400) & 0xFFF].unk2 >> 12;
                                eng->XYZ.z -= mot->Xvel * sin_cos_table[(u16)mot->Xa & 0xFFF].unk2 >> 12;
                                obj->status = 1;
                            }
                        }
                    }
                    nas = nas->Solid.Child;
                }
            } while (nas != NULL);
        }
    }
}

void AlignGrabBall(EXTengine *arg0, EXTmotion *arg1, EXTobject *arg2) {
    SLONG_XYZ v;
    VECTOR target;
    HeroInfo *hero;
    EXTengine *o;
    NAS *n;
    void *t;
    s32 i;
    s32 dx;
    s32 dz;
    s32 r;
    s32 rr;
    HeroInfo *base;
    s32 a1;
    s32 a2;
    s32 d;

    base = Heroes;
    hero = &base[arg2->player];
    if (sub_find_point(hero->hero_eng, hero->hero_sub, 4, &target) == NULL) {
        *(SLONG_XYZ *)&target = hero->hero_eng->XYZ;
    }
    for (i = 0; i < 4; i++) {
        if (arg0->collision_box.flags & 0x40) {
            r = ArkPosts[i].r + arg0->collision_box.radius;
        } else {
            r = ArkPosts[i].r + 0x80;
        }
        dx = arg0->XYZ.x - ArkPosts[i].x;
        dz = arg0->XYZ.z - ArkPosts[i].z;
        if (dx * dx + dz * dz < r * r) {
            a1 = get_angle(-dx, -dz);
            v.x = ArkPosts[i].x;
            v.y = 0;
            v.z = ArkPosts[i].z;
            LineToCircleTest(&arg0->XYZ, a1, &v, r);
            dx = -arg0->XYZ.x;
            arg1->Xa = get_angle(dx + target.vx, (dz = -arg0->XYZ.z) + target.vz);
        }
    }
    r = 0x80;
    if (arg0->collision_box.flags & 0x40) {
        r = arg0->collision_box.radius;
    }
    r *= 2;
    rr = r * r;
    for (n = HeadOfSolids; n != NULL; n = n->Solid.Child) {
        o = n->Engine;
        if (o != NULL && o != arg0) {
            t = FindExtension(n, 0x1000);
            if (t != NULL && ((EXTobject *)t)->status == 2) {
                dx = o->XYZ.x - arg0->XYZ.x;
                dz = o->XYZ.z - arg0->XYZ.z;
                if (dx * dx + dz * dz < rr) {
                    a1 = get_angle(target.vx - arg0->XYZ.x, target.vz - arg0->XYZ.z);
                    dx = -o->XYZ.x;
                    a2 = get_angle(dx + target.vx, (dz = -o->XYZ.z) + target.vz);
                    d = (0xE3 - angle_diff_abs(a1, a2)) >> 1;
                    if (angle_diff(a1, a2) < 0) {
                        a1 += d;
                        a2 -= d;
                    } else {
                        a2 += d;
                        a1 -= d;
                    }
                    arg1->Xa = a1;
                    t = FindExtension(n, 0x800);
                    if (t != NULL) {
                        ((EXTmotion *)t)->Xa = a2;
                    }
                }
            }
        }
    }
}

/* PC: the goal N.Gin attacks in N.Ballism's crystal Battle: one player's, by chance, for as long as he's there and they're in */
static s32 GinGoal = -1;

static s32 gin_goal(void) {
    s32 in[4], n = 0, i;

    if (GinGoal == -1 || (Heroes[GinGoal].hero_status & 0xFA00)) {
        for (i = 0; i < 4; i++) {
            if (!(Heroes[i].hero_status & 0xFA00)) {
                in[n++] = i;
            }
        }
        GinGoal = n != 0 ? in[Random(n)] : -1;
        crystal_note("N.Gin", GinGoal);
    }
    return GinGoal;
}

void Plot_N_Gin(NAS *arg0) {
    EXTengine *eng;
    EXTobject *gin;
    s32 i;
    u32 s;

    eng = arg0->Engine;
    if (eng == NULL) {
        return;
    }
    if (FindExtension(arg0, 0x400) != NULL && (gin = ArkNGin) != NULL) {
        if (GameExitFlags & 0x801) {
            if ((u16)gin->status != 0) {
                gin->status = 5;
                if (eng->sfx != NULL) {
                    StopSfx(eng->sfx);
                }
            }
            RunNasAnim(arg0);
        }
        s = (u16)gin->status;
        switch (s) {
        case 1:
            eng->XYZ.y = World_floor_level;
            gin->status = 2;
            gin->countdown = 0xA;
            gin->can_do |= 0x90;
            PlaySfx(0x5BE, NULL, NULL, 0x1000, 0x1E00, 0);
            SpawnModelFx(0, &eng->XYZ.x, &HeroModelBank[DB_Ngin]);
            eng->sub->entity = 0x2001;
            break;
        case 2:
            eng->xform.rot.vy += 0x20;
            if (gin->countdown != 0) {
                gin->countdown--;
            } else {
                arg0->Class |= 0x200;
                eng->flags |= 0x8000;
                gin->status = 3;
                PlaySfx(0x5BF, &eng->sfx, NULL, 0x1000, 0x1E00, 0);
                gin->countdown = 0x5A;
                gin->timer = 0x10;
            }
            RunNasAnim(arg0);
            eng->xform.dirty = 1;
            return;
        case 3:
            eng->xform.rot.vy += gin->timer;
            gin->timer += 4;
            RunNasAnim(arg0);
            if (gin->countdown != 0) {
                gin->countdown--;
                break;
            }
            eng->sub->entity = 0x2006;
            gin->status = 4;
            GinGoal = -1;
            gin->countdown = 0x96;
            gin->timer = Random(0xA) + 0xA;
            if (((GameState *)GameInfo)->levelFlags == 0) {
                eng->xform.dirty = 1;
                return;
            }
            if (((GameState *)GameInfo)->teams != 0) {
                gin->countdown = 0xD2;
            }
            break;
        case 4:
            eng->xform.rot.vy += 0x1C7;
            if (((GameState *)GameInfo)->levelFlags & 0x80) {
                if (gin->timer != 0) {
                    gin->timer--;
                } else {
                    for (i = 0; i < 4; i++) {
                        if ((crystal_battle() ? i == gin_goal() : i == 0 || (((GameState *)GameInfo)->teams != 0 && i == 1)) && !(Heroes[i].hero_status & 0xFA00)) {
                            if (angle_diff_abs(eng->xform.rot.vy, Heroes[i].hero_move->facing_angle & 0xFFF) < 0xE3) {
                                ArkSpawnBall();
                                gin->timer = Random(0xB) + 6;
                            } else {
                                gin->timer = Random(5);
                            }
                        }
                    }
                }
            } else {
                if (gin->timer != 0) {
                    gin->timer--;
                } else {
                    ArkSpawnBall();
                    gin->timer = 0xF;
                }
            }
            if (gin->countdown != 0) {
                gin->countdown--;
            } else {
                gin->status = 5;
            }
            break;
        case 5:
            if (eng->sfx != NULL) {
                StopSfx(eng->sfx);
            }
            PlaySfx(0x5C0, NULL, NULL, 0x1000, 0x1E00, 0);
            SpawnModelFx(0, &eng->XYZ.x, &HeroModelBank[DB_Ngin]);
            gin->can_do = 0;
            eng->XYZ.y = -0x1000;
            eng->flags &= 0xFFFF7FFF;
            NGinState = 0x19;
            arg0->Class &= 0xFDFF;
            gin->status = 0;
            gin->countdown = (Random(0xF) + 8) * 0x1E;
            break;
        case 0:
        default:
            gin->can_do = 0;
            eng->XYZ.y = -0x1000;
            arg0->Class &= 0xFDFF;
            eng->flags &= 0xFFFF7FFF;
            if (((GameState *)GameInfo)->exitFlags & 0x801) {
                eng->xform.dirty = 1;
                return;
            }
            if (gin->countdown != 0) {
                gin->countdown--;
            } else {
                gin->status = 1;
            }
        }
    }
    eng->xform.dirty = 1;
}

void ArkCrateMaster(void) {
    GameState *g;
    ArkenoidNode *n;
    NAS *nas;
    s32 gin;
    s32 cnt;
    s32 i;
    s32 lim;
    s32 x;
    s32 y;
    s32 hero;
    s32 total;

    g = (GameState *)GameInfo;
    if (g->exitFlags & 0x801) {
        return;
    }
    gin = 0;
    if (ArkNGin != NULL) {
        gin = (u16)ArkNGin->status != 0;
    }
    if (g->mode == 0x10 && PickupCounts[0] == 0) {
        if (CrateMasterWordC != 0) {
            CrateMasterWordC--;
        } else {
            for (i = cnt = 0; i < 4; i++) {
                if (Heroes[i].hero_pu != 0) {
                    cnt++;
                }
            }
            if (cnt == 0) {
                Create_ArkPickup();
                CrateMasterWordC = Random(0x5A) + 0x1E;
            }
        }
    }
    if (GameMode == 0xE && Random(0xF) == 0) {
        x = Random(0x1800) - 0xC00;
        y = -(Random(0x200) + 0x80);
        CreateNAS(x, y, Random(0x800) + 0x1000, 0x1504, 0x11);
    }
    if (NGinState != 0) {
        NGinState--;
    } else {
        CrateMasterWordA++;
        lim = (u16)(CrateMasterWordA / 300);
        lim++;
        if (GameMode == 0xF) {
            if (lim >= 5) {
                lim = 4;
            }
        } else if (lim >= 6) {
            lim = 5;
        }
        if (gin) {
            lim = 0;
        }
        n = HeadOfBalls;
        CrateMasterWordB = 0;
        while (n != NULL) {
            n = n->next;
            CrateMasterWordB++;
        }
        if (CrateMasterWordB < lim) {
            total = 0;
            for (n = HeadOfBalls; n != NULL; n = n->next) {
                total++;
            }
            if (total < 9) {
                nas = CreateNAS(0x1000, 0x1000, 0x1000, 0x1501, 0x11);
                if (nas != NULL && nas->Engine != NULL && nas->FUX != NULL) {
                    ((ArkenoidFux *)nas->FUX)->flag = 0;
                }
            }
            NGinState = 0x1E;
        }
    }
    ArkBotSkill = CrateMasterTimes[CrateMasterWordB];
    if (O61GV->mode == 0xF && (O61GV->levelFlags & 0x80)) {
        if (CrateMasterState != 0) {
            CrateMasterState--;
        } else {
            if (++CrateMasterTimer >= 0x12) {
                CrateMasterTimer = 0;
            }
            if (crystal_battle()) {
                hero = Random(4);
            } else if (O61GV->teams != 0) {
                hero = CrateMasterSpotsZ[CrateMasterTimer];
            } else {
                hero = CrateMasterSpotsX[CrateMasterTimer];
            }
            if (!(Heroes[hero].hero_status & 0xFA00)) {
                crystal_note("shield", hero);
                CreateNAS(hero, 0, 0, 0x1509, 0x11);
            }
            CrateMasterState = Random(6) * 0x1E + 0x5A;
        }
    }
    if (O61GV->mode == 0x11) {
        if (ArkRedKickTimer != 0) {
            ArkRedKickTimer--;
        }
        if (CrateMasterCount != 0) {
            CrateMasterCount--;
        } else {
            if (++CrateMasterNext >= 0x12) {
                CrateMasterNext = 0;
            }
            if (O61GV->teams != 0) {
                i = CrateMasterSpotsZ[CrateMasterNext];
            } else {
                i = CrateMasterSpotsX[CrateMasterNext];
            }
            SetCornerFailure((u16)i);
            CrateMasterCount = Random(9) * 0x1E + 0x10E;
        }
    }
}

#define LINK(x) ((ArkenoidLink *)(x))

void InitARKfloor(void) {
    s32 i;
    ArkenoidScnObj *obj;
    s16 *p;
    s32 t;
    s32 t60;
    u32 k;

    for (i = 9; i >= 0; i--) {
        FloorObjectsA[i] = 0;
    }
    for (i = 9; i >= 0; i--) {
        FloorObjectsB[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        FloorLinks[i].a = 0;
        FloorLinks[i].entityB = 0;
        FloorLinks[i].timer2 = 0;
        FloorLinks[i].timer = 0;
        LINK(ArkGoals)[i].a = 0;
        LINK(ArkGoals)[i].b = 0;
        LINK(ArkGoals)[i].entityD = 0;
        LINK(ArkGoals)[i].entityA = 0;
        LINK(ArkGoals)[i].entityD = 0;
        LINK(ArkGoals)[i].entityA = 0;
        LINK(ArkGoals)[i].timer2 = 0;
        LINK(ArkDoorsA)[i].a = 0;
        LINK(ArkDoorsA)[i].b = 0;
        LINK(ArkDoorsA)[i].entityD = 0;
        LINK(ArkDoorsA)[i].entityA = 0;
        LINK(ArkDoorsA)[i].entityD = 0;
        LINK(ArkDoorsA)[i].entityA = 0;
        LINK(ArkDoorsA)[i].timer2 = 0;
        LINK(ArkDoorsB)[i].a = 0;
        LINK(ArkDoorsB)[i].b = 0;
        LINK(ArkDoorsB)[i].entityD = 0;
        LINK(ArkDoorsB)[i].entityA = 0;
        LINK(ArkDoorsB)[i].entityD = 0;
        LINK(ArkDoorsB)[i].entityA = 0;
        LINK(ArkDoorsB)[i].timer2 = 0;
        LINK(ArkWallObjects)[i].a = 0;
        LINK(ArkWallObjects)[i].b = 0;
        LINK(ArkWallObjects)[i].entityD = 0;
        LINK(ArkWallObjects)[i].entityA = 0;
        LINK(ArkWallObjects)[i].entityD = 0;
        LINK(ArkWallObjects)[i].entityA = 0;
        LINK(ArkWallObjects)[i].timer2 = 0;
        ArkWalls[i].pad0 = 0;
        ArkWalls[i].f4 = 0;
        ArkWalls[i].f8 = 0x60;
        ArkWalls[i].fC = 0;
        ArkWalls[i].f10 = 0;
        ArkWalls[i].f14 = 0;
        ArkWalls[i].f18 = 0;
        ArkWalls[i].f1A = 0;
    }
    for (obj = (ArkenoidScnObj *)((u8 *)MapScene->subs); obj != 0; obj = obj->next) {
        p = (s16 *)model_entry_data(obj->dbase, obj->entity);
        k = *p;
        if (k - 1 < 9) {
            FloorObjectsA[k] = obj;
        }
        k = *p - 10;
        if (k < 4) {
            FloorLinks[k].a = obj;
            FloorLinks[k].entityB = obj->entity;
            obj->unk68 = 0x44;
            obj->flags |= 0x2000000;
        }
        k = *p - 20;
        if (k < 4) {
            LINK(ArkGoals)[k].a = obj;
            LINK(ArkGoals)[k].entityA = obj->entity;
            switch (((GameState *)GameInfo)->mode) {
            case 14:
                LINK(ArkGoals)[k].entityB = FloorFramesA[k];
                break;
            case 16:
                LINK(ArkGoals)[k].entityB = FloorFramesC[k];
                break;
            }
        }
        t = *p;
        k = t - 30;
        if (k < 4) {
            LINK(ArkGoals)[k].b = obj;
            LINK(ArkGoals)[k].entityC = obj->entity;
            switch (((GameState *)GameInfo)->mode) {
            case 14:
                LINK(ArkGoals)[k].entityD = FloorFramesA[t - 26];
                break;
            case 16:
                LINK(ArkGoals)[k].entityD = FloorFramesC[t - 26];
                break;
            }
        }
        k = *p - 50;
        if (k < 4) {
            LINK(ArkDoorsA)[k].a = obj;
            LINK(ArkDoorsA)[k].entityA = obj->entity;
            LINK(ArkDoorsA)[k].entityB = FloorFramesB[k];
        }
        t60 = *p;
        k = t60 - 60;
        if (k < 4) {
            LINK(ArkDoorsA)[k].b = obj;
            LINK(ArkDoorsA)[k].entityC = obj->entity;
            LINK(ArkDoorsA)[k].entityD = FloorFramesB[t60 - 56];
        }
        k = *p - 80;
        if (k < 4) {
            LINK(ArkWallObjects)[k].a = obj;
            LINK(ArkWallObjects)[k].entityB = obj->entity;
            LINK(ArkWallObjects)[k].entityD = FloorLayout[k][0];
        }
        k = *p - 90;
        if (k < 4) {
            LINK(ArkDoorsB)[k].a = obj;
            LINK(ArkDoorsB)[k].entityB = obj->entity;
            obj->flags &= ~0x8000;
        }
        k = *p - 100;
        if (k < 10) {
            FloorObjectsB[k] = obj;
        }
    }
}

void UpdateArkFloor(void)
{
    s32 a;
    s32 i;
    s32 j;
    ArkenoidScnObj *o;
    ArkenoidScnObj *p;
    subengine **sp;
    subengine *s;

    a = (GameFrameCount << 5) & 0xFFF;
    if (GameMode == 0x11) {
        ArkFloorTiltZ = ((sin_cos_table[(a * 2 - 0x400) & 0xFFF].unk2 + sin_cos_table[a].unk2) * 11) >> 12;
        ArkFloorTiltX = (sin_cos_table[(a - 0x400) & 0xFFF].unk2 * 5) >> 10;
        World_floor_level = (sin_cos_table[a].unk2 * 3) >> 7;
    }
    i = 0;
    do {
        if (ArkWalls[i].pad0 != 0) {
            a = get_angle(0xA00, ArkWalls[i].pad0 >> 4) - 0x400;
            switch (i) {
            case 1:
                ArkFloorTiltZ += a;
                ArkFloorTiltX += a;
                break;
            case 2:
                ArkFloorTiltZ -= a;
                ArkFloorTiltX += a;
                break;
            case 3:
                ArkFloorTiltZ -= a;
                ArkFloorTiltX -= a;
                break;
            default:
                ArkFloorTiltZ += a;
                ArkFloorTiltX -= a;
                break;
            }
        }
        i++;
    } while (i < 4);

    for (j = 0; j < 4; j++) {
        if (FloorLinks[j].timer2 != 0) {
            FloorLinks[j].timer2--;
        }
        if (BLINK_E28[j].timer2 != 0) {
            BLINK_E28[j].timer2--;
        }
        if (BLINK_D38[j].timer2 != 0) {
            BLINK_D38[j].timer2--;
        }
        if ((p = FloorLinks[j].a) != NULL && ((GameState *)GameInfo)->mode == 14) {
            if (FloorLinks[j].timer2 != 0) {
                FloorLinks[j].timer++;
                p->entity = FloorLinks[j].entityB + (u16)(((FloorLinks[j].timer >> 2) & 3) + 1);
            } else {
                p->entity = FloorLinks[j].entityB;
                FloorLinks[j].timer = 0;
            }
        }
        if ((p = BLINK_E28[j].a) != NULL) {
            switch (((GameState *)GameInfo)->mode) {
            case 14:
                if (BLINK_E28[j].timer2 != 0) {
                    p->entity = BLINK_E28[j].entityB;
                    if (BLINK_E28[j].b != NULL) {
                        BLINK_E28[j].b->entity = BLINK_E28[j].entityD;
                    }
                } else {
                    p->entity = BLINK_E28[j].entityA;
                    if (BLINK_E28[j].b != NULL) {
                        BLINK_E28[j].b->entity = BLINK_E28[j].entityC;
                    }
                }
                break;
            case 16:
                if (BLINK_E28[j].timer == 1) {
                    p->entity = BLINK_E28[j].entityB;
                    BLINK_E28[j].b->entity = BLINK_E28[j].entityD;
                } else {
                    p->entity = BLINK_E28[j].entityA;
                    BLINK_E28[j].b->entity = BLINK_E28[j].entityC;
                }
                break;
            }
        }
        if ((o = BLINK_D38[j].a) != NULL && BLINK_D38[j].timer2 == 0) {
            if (BLINK_D38[j].timer != 0 && (--BLINK_D38[j].timer & 4)) {
                o->entity = BLINK_D38[j].entityB;
            } else {
                BLINK_D38[j].a->entity = BLINK_D38[j].entityA;
            }
        }
    }

    if (GameMode == 0x11) {
        if (ArkFloorState == 0) {
            ArkWallFlags = 0;
        }
        for (i = 1; i < 10; i++) {
            sp = (subengine **)&FloorObjectsA[i];
            if (*sp != NULL) {
                (*sp)->xform.order = 2;
                (*sp)->xform.rot.vx = ArkFloorTiltX;
                (*sp)->xform.rot.vz = ArkFloorTiltZ;
                (*sp)->XYZ.y = World_floor_level;
                (*sp)->xform.dirty = 1;
            }
        }
        for (i = 0; i < 10; i++) {
            if (FloorObjectsB[i] != NULL) {
                ((ArkenoidRise *)FloorObjectsB[i])->height += FloorRiseCfg[i].step;
                if (FloorRiseCfg[i].max < ((ArkenoidRise *)FloorObjectsB[i])->height) {
                    ((ArkenoidRise *)FloorObjectsB[i])->height = FloorRiseCfg[i].reset;
                }
            }
        }
        for (i = 0; i < 4; i++) {
            s = (subengine *)ArkDoorsB[i].flags;
            if (s != NULL) {
                if (ArkFloorState == 0) {
                    s->flags &= ~0x8000;
                }
                ((subengine *)ArkDoorsB[i].flags)->xform.order = 2;
                ((subengine *)ArkDoorsB[i].flags)->xform.rot.vx = ArkFloorTiltX;
                ((subengine *)ArkDoorsB[i].flags)->xform.rot.vz = ArkFloorTiltZ;
                ((subengine *)ArkDoorsB[i].flags)->XYZ.y = World_floor_level;
                ((subengine *)ArkDoorsB[i].flags)->xform.dirty = 1;
            }
            if (ArkWallObjects[i].sub != NULL) {
                ((subengine *)ArkWallObjects[i].sub)->xform.order = 2;
                ((subengine *)ArkWallObjects[i].sub)->xform.rot.vx = ArkFloorTiltX;
                ((subengine *)ArkWallObjects[i].sub)->xform.rot.vz = ArkFloorTiltZ;
                ((subengine *)ArkWallObjects[i].sub)->XYZ.y = World_floor_level;
                ((subengine *)ArkWallObjects[i].sub)->xform.dirty = 1;
            }
        }
    }
}

void Init_ArkDeadWall(NAS *nas)
{
    EXTengine *eng;
    subengine *sub;
    s32 dir;
    s32 off;

    eng = nas->Engine;
    if (eng != 0) {
        dir = eng->XYZ.x;
        eng->flags &= 0xFFFF7FFF;
        if (dir == ArkSidePlayer3) {
            eng->XYZ.x = -0x600;
            eng->XYZ.z = 0x880;
            eng->xform.rot.vx = 0x38E;
            eng->xform.rot.vy = 0;
            nas->UserInfo.flags = 2;
            ArkWallFlags |= 2;
        }
        if (dir == ArkSidePlayer0) {
            eng->XYZ.x = -0x600;
            eng->XYZ.z = -0x880;
            eng->xform.rot.vx = 0x200;
            eng->xform.rot.vy = 0;
            nas->UserInfo.flags = 1;
            ArkWallFlags |= 1;
        }
        if (dir == ArkSidePlayer2) {
            eng->XYZ.x = -0x880;
            eng->XYZ.z = -0x600;
            eng->xform.rot.vy = 0xC00;
            eng->xform.rot.vz = 0;
            nas->UserInfo.flags = 4;
            ArkWallFlags |= 4;
        }
        if (dir == ArkSidePlayer1) {
            eng->XYZ.x = 0x880;
            eng->XYZ.z = -0x600;
            eng->xform.rot.vy = 0xC00;
            eng->xform.rot.vz = 0;
            nas->UserInfo.flags = 8;
            ArkWallFlags |= 8;
        }
        eng->xform.order = 2;
        eng->xform.dirty = 1;
        if (ArkDeadWalls == 0) {
            PlaySfx(0x591, &eng->sfx, 0, 0x1000, 0x1E00, 0);
        }
        ArkDeadWalls = 1;
        eng_add_subs(eng, 5);
        sub = eng->sub;
        off = 0;
        if (sub != 0) {
            do {
                sub->u6C.dbase = &HeroModelBank[DB_BallsEffects];
                sub->entity = 0;
                sub->XYZ.x = off;
                sub->flags |= 0x21;
                sub = sub->next;
                off += 0x200;
            } while (sub != 0);
        }
    }
    nas->UserInfo.user1 = 4;
    nas->UserInfo.user2 = 0x1E;
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void Init_NGArkDeadWall(NAS *arg0) {
    EXTengine *eng;
    subengine *sub;
    s32 x;
    s32 off;

    eng = arg0->Engine;
    if (eng != NULL) {
        eng->flags &= 0xFFFF7FFF;
        x = eng->XYZ.x;
        if (x == ArkSidePlayer3) {
            eng->XYZ.x = -0x700;
            eng->XYZ.z = 0x880;
            eng->xform.rot.vx = 0x38E;
            eng->xform.rot.vy = 0;
            arg0->UserInfo.flags = 2;
            ArkWallFlags |= 2;
        }
        if (x == ArkSidePlayer0) {
            eng->XYZ.x = -0x700;
            eng->XYZ.z = -0x880;
            eng->xform.rot.vx = 0x200;
            eng->xform.rot.vy = 0;
            arg0->UserInfo.flags = 1;
            ArkWallFlags |= 1;
        }
        if (x == ArkSidePlayer2) {
            eng->XYZ.x = -0x880;
            eng->XYZ.z = -0x700;
            eng->xform.rot.vy = 0xC00;
            eng->xform.rot.vz = 0;
            arg0->UserInfo.flags = 4;
            ArkWallFlags |= 4;
        }
        if (x == ArkSidePlayer1) {
            eng->XYZ.x = 0x880;
            eng->XYZ.z = -0x700;
            eng->xform.rot.vy = 0xC00;
            eng->xform.rot.vz = 0;
            arg0->UserInfo.flags = 8;
            ArkWallFlags |= 8;
        }
        eng->xform.order = 2;
        eng->xform.dirty = 1;
        if (ArkDeadWalls == 0) {
            PlaySfx(0x591, &eng->sfx, NULL, 0x1000, 0x1E00, 0);
        }
        ArkDeadWalls = 1;
        eng_add_subs(eng, 6);
        sub = eng->sub;
        off = 0;
        if (sub != NULL) {
            do {
                sub->u6C.dbase = &HeroModelBank[DB_BallsEffects];
                sub->entity = 0;
                sub->XYZ.x = off;
                sub->flags |= 0x21;
                sub = sub->next;
                off += 0x200;
            } while (sub != NULL);
        }
    }
    arg0->UserInfo.user1 = 4;
    if (arg0->Failure != 0) {
        KillNAS(arg0);
    }
}

void SetCornerFailure(u16 arg0) {
    ArkenoidWall *base;
    ArkenoidWall *w;
    s32 r = Random(0x1E);

    base = ArkWalls;
    w = &base[arg0];
    w->f1A = r + 0x3C;
    w->f18 = 1;
    w->f10 = 0xA0;
    w->f8 = 0x300;
    w->f4 = 0;
    w->fC = 0;
    w->f14 = -1;
    PlaySfx(0x5C9, &ArkCornerEngine.sfx, NULL, 0x1000, 0x1E00, 0);
    PlaySfx(CornerFailFrames[Random(4)], NULL, NULL, 0x1000, 0x1E00, 0);
}

void HandleCornerFailure(void) {
    ArkenoidWall *base;
    ArkenoidWall *w;
    ArkenoidWallObj *o;
    s32 t;
    s32 lim;
    ArkenoidWallObj *ob;
    s32 two;
    s32 three;
    s32 neg;
    s32 s;
    s32 phase;

    two = 2;
    three = 3;
    neg = -1;
    base = ArkWalls;
    ob = ArkWallObjects;
    w = base;
    phase = (GameFrameCount >> 1) & 7;
    o = ob;
loop:
    {
        if (w->f1A != 0) {
            w->f1A = w->f1A - 1;
        }
        s = w->f18;
        if (s == two) {
            goto c2;
        }
        if (s < 3) {
            if (s == 1) {
                goto c1;
            }
            goto end;
        }
        if (s == three) {
            goto c3;
        }
        goto end;
        {
        c1:
            if (o->sub != NULL) {
                o->sub->unk74 = o->entityBase + phase;
            }
            if (w->f1A == 0) {
                do { do { w->f18 = two; } while (0); } while (0);
            }
            if (w->f14 == neg) {
                if (w->pad0 < -0x1500) {
                    w->f14 = 0;
                    w->fC = 0x60;
                    w->f10 = 0;
                }
            } else {
                if (w->f4 > 0) {
                    w->fC = 0x10;
                }
                if (w->pad0 >= -0x12FF) {
                    do { w->f14 = neg; } while (0);
                    w->fC = 0;
                    w->f10 = 0x40;
                }
            }
            goto end;
        c2:
            w->f8 = 0x300;
            w->f14 = 0;
            w->fC = 4;
            w->f10 = 0;
            do { do { w->f18 = three; } while (0); } while (0);
            if (o->sub != NULL) {
                o->sub->unk74 = o->entity;
            }
            goto end;
        c3:
            if (w->f14 == 0) {
                w->fC += 2;
                if (w->pad0 > 0) {
                    w->f10 = w->fC;
                    w->fC = 0;
                    w->f14 = neg;
                    w->f8 = w->f8 >> 1;
                }
            } else {
                w->f10 += 2;
                if (w->pad0 < 0) {
                    if (w->f8 > 0x40) {
                        w->fC = w->f10;
                        w->f10 = 0;
                        w->f14 = 0;
                        w->f8 = w->f8 >> 1;
                    } else {
                        w->pad0 = 0;
                        w->f4 = 0;
                        w->fC = 0;
                        w->f10 = 0;
                        w->f18 = 0;
                    }
                }
            }
        }
    end:
        w->f4 += w->fC;
        w->f4 -= w->f10;
        lim = w->f8;
        if (lim < w->f4) {
            w->f4 = lim;
        }
        t = -w->f8;
        if (w->f4 < t) {
            w->f4 = t;
        }
        w->pad0 += w->f4;
        w++;
        o++;
    }
    do {
        if ((u8 *)w < (u8 *)(base + 4)) {
            goto loop;
        }
    } while (0);
}

void Create_ArkPickup(void)
{
  SLONG_XYZ pos;
  HeroInfo *base;
  HeroInfo *h1;
  HeroInfo *h2;
  EXTengine *eng;
  s32 s;
  EXTobject *obj;
  NAS *nas;
  NAS *tgt;
  s32 i;
  s32 k;
  i = 0;
  if (((u16) ArkNGin->status) != 0)
  {
    return;
  }
  base = Heroes;
  h1 = &base[ArkSidePlayer0];
  h2 = &base[ArkSidePlayer2];
  for (;;)
  {
    if (i >= 5)
    {
      return;
    }
    ArkPickupCount++;
    s = ArkPickupSpots[ArkPickupCount];
    i++;
    switch (s)
    {
      case 0:
        if ((h1->hero_status & 0xFA00) && (h2->hero_status & 0xFA00))
      {
        do
        {
          s = -1;
        }
        while (0);
      }
        break;

      case 1:
        if ((h1->hero_status & 0xFA00) && (base[ArkSidePlayer1].hero_status & 0xFA00))
      {
        do
        {
          s = -1;
        }
        while (0);
      }
        break;

      case 2:
        if ((base[ArkSidePlayer3].hero_status & 0xFA00) && (h2->hero_status & 0xFA00))
      {
        do
        {
          s = -1;
        }
        while (0);
      }
        break;

      case 3:
        if ((base[ArkSidePlayer3].hero_status & 0xFA00) && (base[ArkSidePlayer1].hero_status & 0xFA00))
      {
        do
        {
          s = -1;
        }
        while (0);
      }
        break;

      default:
        ArkPickupCount = 0;
        break;

    }

    if (s >= 0)
    {
      nas = CreateNAS(ArkPosts[s].x, 0, ArkPosts[s].z, 0x1502, 0x11);
      if (nas == 0)
      {
        return;
      }
      eng = nas->Engine;
      if (eng != 0)
      {

        k = 0x12;
        Random(8);
        obj = (EXTobject *) AddObject(nas);
        if (obj != 0)
        {
          nas->FUX = (EXT *) obj;
          obj->whatami = k;
          obj->status = 7;
        }

        eng->flags = 0;
        PickupCounts[0]++;
        if (obj != 0) {
          obj->contains = k;
        }
        nas->UserInfo.user1 = s;
        nas->UserInfo.user2 = 0xB4;
      }
      break;
    }
  }

  pos = MapPoints[s + 4].pos;
  ArkGoals[nas->UserInfo.user1].unk10 = 1;
  tgt = SpawnModelFxOnce(1, (s32 *) (&pos), MapScene->dbase);
  if (tgt != 0)
  {
    AppendExtension((NAS *)nas, (NAS *)tgt);
  }
  if (nas->Failure != 0)
  {
    tgt = nas->Family.Child;
    if (tgt != 0)
    {
      KillNAS(tgt);
    }
    KillNAS(nas);
  }
}

void Plot_Ark_Pickup(NAS *arg0) {
    EXTobject *fux;
    EXTengine *e;
    HeroInfo *h;
    s32 i;
    s32 dx;
    s32 dz;
    s32 r;

    if (arg0->Engine != NULL && (fux = (EXTobject *)arg0->FUX) != NULL) {
        switch (fux->status) {
        case 0:
            fux->status = 1;
            fux->can_do = (fux->can_do & 0xFFD0) | 0x12;
            LinkObject(arg0);
            fux->player = -1;
            break;
        case 7:
            fux->status = 0;
            break;
        default:
            for (i = 0; i < 4; i++) {
                h = &Heroes[i];
                e = h->hero_eng;
                dx = e->XYZ.x - ArkPosts[arg0->UserInfo.user1].x;
                dz = e->XYZ.z - ArkPosts[arg0->UserInfo.user1].z;
                if (e->collision_box.flags & 0x40) {
                    r = ArkPosts[arg0->UserInfo.user1].r + e->collision_box.radius;
                } else {
                    r = ArkPosts[arg0->UserInfo.user1].r + 0x80;
                }
                r += 0x40;
                if (dx * dx + dz * dz < r * r) {
                    RoundWinner = i;
                    h->hero_pu = fux->contains;
                    if (fux->contains == 0x12 || fux->contains == 0x17) {
                        CreateNAS(h->hero_eng->XYZ.x, h->hero_eng->XYZ.y, h->hero_eng->XYZ.z, 0x1503, 0x11);
                    }
                    ArkGoals[arg0->UserInfo.user1].unk10 = 0;
                    PlaySfx(0x5DA, NULL, NULL, 0x1000, 0x1E00, 0);
                    goto kill;
                }
            }
            break;
        }
    }
    if ((u16)ArkNGin->status != 0) {
        arg0->UserInfo.user2 = 0;
    }
    if (arg0->UserInfo.user2 != 0) {
        arg0->UserInfo.user2--;
        return;
    }
    PlaySfx(0x5D8, NULL, NULL, 0x1000, 0x1E00, 0);
    ArkGoals[arg0->UserInfo.user1].unk10 = 0;
kill:
    if (arg0->Family.Child != NULL) {
        KillNAS(arg0->Family.Child);
    }
    KillNAS(arg0);
}

void ArkHeroPowerupTimers(s32 arg0) {
    HeroInfo *base = Heroes;
    HeroInfo *h = &base[arg0];

    if (h->hero_pu_timer != 0) {
        h->hero_pu_timer--;
    }
    if (h->hero_pu_action_timer != 0) {
        h->hero_pu_action_timer--;
    }
    if (h->hero_pu_lock != 0) {
        h->hero_pu_lock--;
    }
}

void Plot_RepulseRing(NAS *arg0) {
    EXTengine *e;
    HeroInfo *h;
    subengine *s;
    s32 t;
    HeroInfo *base;

    base = Heroes;
    h = &base[arg0->UserInfo.user1];
    if (h->hero_status & 0xFA00) {
        KillNAS(arg0);
        return;
    }
    e = arg0->Engine;
    if (e == NULL) {
        return;
    }
    e->XYZ = h->hero_eng->XYZ;
    e->xform.rot.vy = base[arg0->UserInfo.user1].hero_eng->xform.rot.vy;
    e->xform.rot.vx = base[arg0->UserInfo.user1].hero_eng->xform.rot.vx;
    e->xform.rot.vz = base[arg0->UserInfo.user1].hero_eng->xform.rot.vz;
    s = e->sub;
    s->flags |= 0x40008000;
    t = sin_cos_table[(((GameFrameCount << 7) & 0xFFF) - 0x400) & 0xFFF].unk2 * 1024 >> 12;
    s->xform.dirty = 1;
    s->xform.scale.vx = t + 0x1200;
    s->xform.scale.vy = t + 0x1200;
    s->xform.scale.vz = t + 0x1200;
    s->scale = t + 0x600;
    e->xform.dirty = 1;
    ArkHeroRad2ObjectRepel(arg0->UserInfo.user1, 0x800);
    PickupCounts[0] += 1;
    if (arg0->UserInfo.user2 != 0) {
        arg0->UserInfo.user2 = arg0->UserInfo.user2 - 1;
        return;
    }
    base[arg0->UserInfo.user1].hero_pu = 0;
    PlaySfx(0x5D8, NULL, NULL, 0x1000, 0x1E00, 0);
    KillNAS(arg0);
}

void Init_ArkLaserWall(NAS *nas)
{
    EXTengine *eng;
    subengine *sub;
    s32 dir;
    s32 off;

    if (GameExitFlags & 0x801) {
        ArkWallFlags &= ~nas->UserInfo.flags;
        KillNAS(nas);
        return;
    }
    eng = nas->Engine;
    if (eng != 0) {
        dir = eng->XYZ.x;
        if (dir == ArkSidePlayer3) {
            eng->XYZ.x = -0x600;
            eng->XYZ.z = 0x880;
            eng->xform.rot.vx = 0x71;
            eng->xform.rot.vy = 0;
            nas->UserInfo.flags = 0x20;
            ArkWallFlags |= 0x20;
        }
        if (dir == ArkSidePlayer0) {
            eng->XYZ.x = -0x600;
            eng->XYZ.z = -0x880;
            eng->xform.rot.vx = 0x200;
            eng->xform.rot.vy = 0;
            nas->UserInfo.flags = 0x10;
            ArkWallFlags |= 0x10;
        }
        if (dir == ArkSidePlayer2) {
            eng->XYZ.x = -0x880;
            eng->XYZ.z = -0x600;
            eng->xform.rot.vy = 0xC00;
            eng->xform.rot.vz = 0;
            nas->UserInfo.flags = 0x40;
            ArkWallFlags |= 0x40;
        }
        if (dir == ArkSidePlayer1) {
            eng->XYZ.x = 0x880;
            eng->XYZ.z = -0x600;
            eng->xform.rot.vy = 0xC00;
            eng->xform.rot.vz = 0;
            nas->UserInfo.flags = 0x80;
            ArkWallFlags |= 0x80;
        }
        eng->xform.order = 2;
        eng->xform.dirty = 1;
        PlaySfx(0x5B7, &eng->sfx, 0, 0x1000, 0x1E00, 0);
        eng_add_subs(eng, 5);
        sub = eng->sub;
        off = 0;
        if (sub != 0) {
            do {
                sub->u6C.dbase = MapScene->dbase;
                sub->flags |= 0x21;
                sub->entity = 0x2019;
                sub->XYZ.x = off;
                sub = sub->next;
                off += 0x200;
            } while (sub != 0);
        }
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

void LineToCircleTest(SLONG_XYZ *pos, s32 arg1, SLONG_XYZ *target, s32 r) {
    SLONG_XYZ start;
    SLONG_XYZ d;
    SLONG_XYZ dir;
    s32 a;
    s32 b;
    s32 c;
    s32 s;
    s32 t1;
    s32 t2;

    arg1 = (arg1 + 0x800) & 0xFFF;
    start = *pos;
    start.x -= (0x200 * sin_cos_table[(arg1 - 0x400) & 0xFFF].unk2) >> 12;
    start.z -= (0x200 * sin_cos_table[arg1].unk2) >> 12;
    dir.x = start.x - pos->x;
    dir.y = 0;
    dir.z = start.z - pos->z;
    if (dir.x == 0) {
        return;
    }
    d.x = target->x - start.x;
    d.y = 0;
    d.z = target->z - start.z;
    a = (dir.x * dir.x + dir.z * dir.z) >> 4;
    b = ((dir.x * d.x + dir.z * d.z) * 2) >> 4;
    c = (d.x * d.x + d.z * d.z - r * r) >> 4;
    s = b * b - a * c * 4;
    if (s < 0) {
        return;
    }
    s = int_sqrt(s) >> 6;
    t1 = ((-b + s) << 8) / (a * 2);
    t2 = ((-b - s) << 8) / (a * 2);
    if (t1 < 0 && t2 < 0) {
        return;
    }
    if (t1 < t2) {
        if (t1 < 0) {
            pos->x = start.x - ((dir.x * t2) >> 8);
            pos->y = start.y - ((dir.y * t2) >> 8);
            pos->z = start.z - ((dir.z * t2) >> 8);
        } else {
            pos->x = start.x - ((dir.x * t1) >> 8);
            pos->y = start.y - ((dir.y * t1) >> 8);
            pos->z = start.z - ((dir.z * t1) >> 8);
        }
    } else if (t2 >= 0) {
        pos->x = start.x - ((dir.x * t2) >> 8);
        pos->y = start.y - ((dir.y * t2) >> 8);
        pos->z = start.z - ((dir.z * t2) >> 8);
    } else {
        pos->x = start.x - ((dir.x * t1) >> 8);
        pos->y = start.y - ((dir.y * t1) >> 8);
        pos->z = start.z - ((dir.z * t1) >> 8);
    }
}

NAS *ArkHero2ObjectCollision(u32 arg0) {
    SLONG_XYZ tgt;
    SLONG_XYZ nearp;
    SLONG_XYZ farp;
    VECTOR pos;
    SVECTOR spot;
    EXTengine *me;
    s32 speed;
    FlagRecord *grab;
    s32 top;
    s32 bot;
    s32 rnear;
    s32 rfar;
    HeroInfo *hero;
    ArkenoidHeroBox *box;
    NAS *nas;
    EXTengine *eng;
    FlagRecord *rec;
    FlagRecord *fr;
    EXTobject *obj;
    EXTmotion *puck;
    s32 r;
    s32 rad;
    s32 back;
    s32 d;
    s32 dist;
    s32 y;
    s32 x1;
    s32 z1;
    s32 x2;
    s32 z2;
    s32 dz;
    s32 fa;
    s16 sp;
    s32 idx;
    TrigEntry *tbl;
    s32 cz;
    s32 fb;
    u16 ang;
    u16 ang2;
    u16 fc;
    u16 fc2;
    ArkenoidHeroBox *base;

    if (Heroes[arg0].hero_status & 0xF800) {
        return 0;
    }
    me = Heroes[arg0].hero_eng;
    if (me == NULL) {
        return 0;
    }
    speed = Heroes[arg0].hero_move->forward_speed;
    if (arg0 == ArkSidePlayer2) {
        speed = -speed;
    }
    if (arg0 == ArkSidePlayer1) {
        speed = Heroes[arg0].hero_move->forward_speed;
    }
    if (arg0 == ArkSidePlayer3) {
        speed = -Heroes[arg0].hero_move->forward_speed;
    }
    if (sub_find_point(me, me->sub, 1, &pos) == NULL) {
        *(SLONG_XYZ *)&pos = me->XYZ;
    }
    fr = FindCollisionBox(me, 2);
    if (fr != NULL) {
        if (me->xform.dirty != 0) {
            rotscale_update(&me->xform);
        }
        gfx_load_xform(me->sub, &me->xform.mtx, &me->XYZ);
        grab = fr;
    } else {
        grab = NULL;
    }
    base = ArkHeroBoxes;
    box = &base[arg0];
    top = box->b;
    bot = box->a;
    rnear = box->c;
    rfar = box->d;
    nearp.x = Heroes[arg0].hero_eng->XYZ.x + box->x0;
    nearp.y = Heroes[arg0].hero_eng->XYZ.y + box->y0;
    nearp.z = Heroes[arg0].hero_eng->XYZ.z + box->z0;
    farp.x = Heroes[arg0].hero_eng->XYZ.x + box->x1;
    hero = &Heroes[arg0];
    farp.y = hero->hero_eng->XYZ.y + box->y1;
    farp.z = hero->hero_eng->XYZ.z + box->z1;
    tbl = sin_cos_table;
    for (nas = HeadOfSolids;; nas = nas->Solid.Child) {
        if (nas == NULL) {
            return 0;
        }
        eng = nas->Engine;
        if (eng == NULL || eng == me) {
            continue;
        }
        rec = FindCollisionBox(eng, 0x40);
        if (rec == NULL) {
            continue;
        }
        dz = rec->dy;
        y = eng->XYZ.y;
        x1 = rec->height;
        if (!(top < y + dz)) {
            continue;
        }
        y += x1;
        if (!(y < bot)) {
            continue;
        }
        rad = rec->radius;
        if (angle_diff_abs(hero->hero_move->forward_angle,
                          get_angle(-eng->OldXYZ.x + pos.vx, -eng->OldXYZ.z + pos.vz)) >= 0x38F) {
            r = rnear;
            tgt = nearp;
            back = 0;
        } else {
            r = rfar;
            tgt = farp;
            back = 1;
            if (hero->hero_mode == 0x21) {
                r += 0x80;
            }
        }
        get_angle(eng->XYZ.x - pos.vx, eng->XYZ.z - pos.vz);
        obj = FindExtension(nas, 0x1000);
        if (obj == NULL) {
            continue;
        }
        if (obj->status == 2) {
            if (arg0 == obj->player) {
                puck = FindExtension(nas, 0x800);
                if (puck != NULL && grab != NULL) {
                    rad += rfar;
                    r = angle_diff(me->xform.rot.vy, puck->Xa);
                    if (r > 0x220) {
                        r = 0x220;
                    }
                    if (r < -0x220) {
                        r = -0x220;
                    }
                    r &= 0xFFF;
                    spot.vx = ((ArkenoidSpot *)grab)->x - (rad * tbl[(r - 0x400) & 0xFFF].unk2 >> 12);
                    z1 = rad * tbl[r].unk2 >> 12;
                    spot.vz = ((ArkenoidSpot *)grab)->z - z1;
                    spot.vy = 0;
                    view_transform(&spot, (VECTOR *)&eng->XYZ);
                }
            }
            continue;
        }
        y = eng->XYZ.x - tgt.x;
        dist = y * y;
        y = eng->XYZ.z - tgt.z;
        rad += r;
        dist += y * y;
        if (!(dist < rad * rad)) {
            continue;
        }
        dist = int_sqrt(dist) >> 6;
        if (!(dist < rad)) {
            continue;
        }
        puck = FindExtension(nas, 0x800);
        if (puck != NULL) {
            r = puck->Xa;
        } else {
            r = get_angle(eng->OldXYZ.x - eng->XYZ.x, eng->OldXYZ.z - eng->XYZ.z);
        }
        LineToCircleTest(&eng->XYZ, r, &tgt, rad + 8);
        r = get_angle(-eng->XYZ.x + tgt.x, -eng->XYZ.z + tgt.z) & 0xFFF;
        puck = FindExtension(nas, 0x800);
        if (puck == NULL) {
            continue;
        }
        obj->player = arg0;
        if (hero->hero_mode != 0x21) {
            back = 0;
        }
        if (back) {
            r = get_angle(-eng->XYZ.x + farp.x, -eng->XYZ.z + farp.z) & 0xFFF;
            puck->Xa = r;
            puck->Xvel = 0;
            puck->Xmax = 0;
            obj->status = 2;
            PlaySfx(ArkGrabTimes[arg0 + 4], NULL, &me->XYZ, 0x1000, 0x1E00, 0);
            continue;
        }
        rad = puck->Xa;
        rad += 0x800;
        rad &= 0xFFF;
        if (obj->whatami == 2) {
            if (!(hero->hero_status & 0xFA00) &&
                crystal_rules_for(arg0)) {
                hero->hero_score = 0;
                if (arg0 == ArkSidePlayer0) {
                    idx = 0;
                } else if (arg0 == ArkSidePlayer3) {
                    idx = 1;
                } else if (arg0 == ArkSidePlayer2) {
                    idx = 3;
                } else {
                    idx = (arg0 == ArkSidePlayer1) * 2;
                }
                if (ArkDoorsB[idx].flags != NULL) {
                    *ArkDoorsB[idx].flags |= 0x8000;
                }
                if (ArkDeadWalls == 0) {
                    PlaySfx(0x591, &ArkDieEngine.sfx, NULL, 0x1000, 0x1E00, 0);
                    ArkDeadWalls = 1;
                }
                if (arg0 == ArkSidePlayer0) {
                    ArkWallFlags |= 1;
                }
                if (arg0 == ArkSidePlayer3) {
                    ArkWallFlags |= 2;
                }
                if (arg0 == ArkSidePlayer2) {
                    ArkWallFlags |= 4;
                }
                if (arg0 == ArkSidePlayer1) {
                    ArkWallFlags |= 8;
                }
                pad_rumble_big(arg0, 0xC, 0xFF);
                crystal_note("red ball, out", arg0);
                SetHeroAction(arg0, 0x25);
                return 0;
            }
        } else {
            PlaySfx(ArkGrabFrames[Random(4)], NULL, NULL, 0x1000, 0x1E00, 0);
            fa = hero->hero_move->forward_angle & 0xFFF;
            ang = r;
            fc = fa;
            sp = abs(speed);
            x1 = puck->Xvel * tbl[(ang - 0x400) & 0xFFF].unk2 >> 12;
            z2 = puck->Xvel * tbl[(u16)r].unk2 >> 12;
            dz = sp * tbl[(fc - 0x400) & 0xFFF].unk2 >> 12;
            cz = sp * tbl[fa].unk2 >> 12;
            r = (u16)get_angle(x1 + dz, z2 + cz);
        }
        r &= 0xFFF;
        d = angle_diff(rad, r);
        if (abs(d) > 0x400) {
            angle_diff(rad ^ 0x800, r);
            fb = hero->hero_move->forward_angle & 0xFFF;
            ang2 = r;
            fc2 = fb;
            sp = abs(speed);
            x1 = puck->Xvel * tbl[(ang2 - 0x400) & 0xFFF].unk2 >> 12;
            z2 = puck->Xvel * tbl[r].unk2 >> 12;
            dz = sp * tbl[(fc2 - 0x400) & 0xFFF].unk2 >> 12;
            x2 = sp * tbl[fb].unk2 >> 12;
            r = get_angle(x1 + dz, z2 + x2) & 0xFFF;
        } else {
            if (abs(d) > 0x3F0) {
                if (d >= 0) {
                    d = 0x3F0;
                } else {
                    d = -0x3F0;
                }
            }
            r += d;
            r &= 0xFFF;
        }
        puck->Xa = r;
        if (speed != 0) {
            puck->Xvel += abs(speed);
            if (puck->Xvel > puck->Xmax + 0x40) {
                puck->Xvel = puck->Xmax + 0x40;
            }
        }
        if (puck->Ftime == 0 && puck->Xmax < 0x90) {
            puck->Xmax += 4;
        }
    }
    return 0;
}

bool ArkHeroRad2ObjectCollision(u32 arg0, s32 arg1, bool arg2) {
    EXTengine *hero;
    EXTengine *o;
    FlagRecord *rec;
    NAS *n;
    EXTobject *t;
    EXTmotion *e;
    s32 dx;
    s32 dz;
    s32 d;
    s32 r;
    s32 ang;
    bool hit;

    hero = Heroes[arg0].hero_eng;
    hit = 0;
    if (hero != NULL) {
        n = (NAS *)HeadOfBalls;
        if (n != NULL) {
            do {
                o = n->Engine;
                if (o != NULL && o != hero) {
                    rec = FindCollisionBox(o, 0x40);
                    if (rec != NULL) {
                        dx = o->XYZ.x - hero->XYZ.x;
                        dz = o->XYZ.z - hero->XYZ.z;
                        r = rec->radius;
                        r += arg1;
                        d = dx * dx + dz * dz;
                        if (d < r * r) {
                            d = int_sqrt(d) >> 6;
                            if (d < r) {
                                t = FindExtension(n, 0x1000);
                                if (t != NULL
                                    && (t->status == 1 || t->status == 8)
                                    && t->whatami == 1 && t->timer == 0) {
                                    ang = get_angle(-dx, -dz) & 0xFFF;
                                    d = r - d + 1;
                                    o->XYZ.x -= (d * sin_cos_table[(ang - 0x400) & 0xFFF].unk2) >> 12;
                                    o->XYZ.z -= (d * sin_cos_table[ang].unk2) >> 12;
                                    t->player = arg0;
                                    e = FindExtension(n, 0x800);
                                    if (e != NULL) {
                                        hit = 1;
                                        PlaySfx(0x585, NULL, NULL, 0x1000, 0x1E00, 0);
                                        t->timer = 4;
                                        e->Xa = ang;
                                        switch (GameMode) {
                                        case 0xF:
                                            e->Xvel = e->Xmax + 0x40;
                                            e->Xmax = 0x40;
                                            break;
                                        case 0x11:
                                            if (arg2) {
                                                o->sub->entity = 0x2018;
                                                t->whatami = 2;
                                                e->Xvel = e->Xmax + 0x40;
                                                e->Xmax = 0x80;
                                            } else {
                                                e->Xvel = e->Xmax + 0x40;
                                                e->Xmax = 0x80;
                                            }
                                            break;
                                        default:
                                            e->Xvel = e->Xmax + 0x40;
                                            e->Xmax = 0x90;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                n = n->Solid.Child;
            } while (n != NULL);
        }
    }
    return hit;
}

void ArkHeroRad2ObjectRepel(u32 arg0, s32 arg1) {
    SLONG_XYZ sp10;
    EXTengine *eng;
    FlagRecord *rec;
    NAS *n;
    EXTobject *t;
    EXTengine *o;
    EXTmotion *e;
    s32 dx;
    s32 dz;
    s32 d;
    s32 r;
    s32 lim;
    s32 ang;

    eng = Heroes[arg0].hero_eng;
    if (eng != NULL) {
        rec = FindCollisionBox(eng, 1);
        if (rec != NULL) {
            if (eng->xform.dirty != 0) {
                rotscale_update(&eng->xform);
            }
            gfx_load_xform(eng->sub, &eng->xform.mtx, &eng->XYZ);
            view_transform((SVECTOR *)rec, (VECTOR *)&sp10);
        } else {
            sp10 = eng->XYZ;
        }
        r = arg1 + 0x59;
        lim = r * r;
        n = HeadOfBalls;
        if (n != NULL) {
            do {
                t = n->FUX;
                if (t != NULL && t->status == 1) {
                    o = n->Engine;
                    if (o != NULL) {
                        dx = o->XYZ.x - sp10.x;
                        dz = o->XYZ.z - sp10.z;
                        d = dx * dx + dz * dz;
                        if (d < lim) {
                            d = int_sqrt(d) >> 6;
                            ang = get_angle(-dx, -dz) & 0xFFF;
                            d = r - d;                            e = FindExtension((NAS *)n, 0x800);
                            if (e != NULL) {
                                e->Za = ang;
                                e->Zvel = d >> 4;
                            }
                        }
                    }
                }
                n = n->Group.Child;
            } while (n != NULL);
        }
    }
}

void ArkHeroRad2ObjectAttract(u32 arg0, s32 arg1) {
    SLONG_XYZ sp10;
    EXTengine *eng;
    FlagRecord *rec;
    NAS *n;
    EXTengine *o;
    EXTmotion *e;
    s32 dx;
    s32 dz;
    s32 d;
    s32 r;
    s32 lim;
    s32 ang;
    s32 a;

    eng = Heroes[arg0].hero_eng;
    if (eng != NULL) {
        rec = FindCollisionBox(eng, 2);
        if (rec != NULL) {
            if (eng->xform.dirty != 0) {
                rotscale_update(&eng->xform);
            }
            gfx_load_xform(eng->sub, &eng->xform.mtx, &eng->XYZ);
            view_transform((SVECTOR *)rec, (VECTOR *)&sp10);
        } else {
            sp10 = eng->XYZ;
        }
        r = arg1 + 0x59;
        lim = r * r;
        n = HeadOfBalls;
        if (n != NULL) {
            do {
                o = n->Engine;
                if (o != NULL) {
                    dx = o->XYZ.x - sp10.x;
                    dz = o->XYZ.z - sp10.z;
                    d = dx * dx + dz * dz;
                    if (d < lim) {
                        e = FindExtension((NAS *)n, 0x800);
                        if (e != NULL) {
                            ang = get_angle(dx, dz) & 0xFFF;
                            a = angle_diff_abs(ang, e->Xa);
                            if (a < 0x300) {
                                s32 s = int_sqrt(d);
                                d = s >> 6;
                                if (a < (s >> 8)) {
                                    d = r - d;
                                    e->Za = ang;
                                    e->Zvel = d >> 4;
                                }
                            }
                        }
                    }
                }
                n = n->Group.Child;
            } while (n != NULL);
        }
    }
}

bool TestArkObjectObstacles(EXTengine *eng, EXTobject *self) {
    FlagRecord *box;
    FlagRecord *rec;
    EXTengine *other;
    NAS *it;
    EXTmotion *mine;
    EXTmotion *m;
    ArkenoidFuxF *fux;
    s32 hit;
    s32 rad;
    s32 bot;
    s32 top;
    s32 lo;
    s32 hi;
    s32 dx;
    s32 dz;
    s32 r;
    s32 d;
    s32 ang;

    hit = 0;
    box = FindCollisionBox(eng, 0x40);
    if (box != NULL) {
        top = eng->XYZ.y + box->dy;
        bot = eng->XYZ.y + box->height;
        rad = box->radius;
        mine = FindExtension(((NAS **)eng)[-1], 0x800);
        it = HeadOfSolids;
        if (it != NULL) {
            do {
                if (it->Class & 0x200) {
                    other = it->Engine;
                    if (other != NULL && other != eng) {
                        rec = FindCollisionBox(other, 0x40);
                        if (rec != NULL) {
                            lo = other->XYZ.y + rec->dy;
                            hi = other->XYZ.y + rec->height;
                            if (bot < lo && hi < top) {
                                dx = other->XYZ.x - eng->XYZ.x;
                                dz = other->XYZ.z - eng->XYZ.z;
                                r = rec->radius;
                                r += rad;
                                if ((d = dx * dx + dz * dz) < r * r) {
                                    d = int_sqrt(d) >> 6;
                                    do {
                                    if (d < r) {
                                        ang = get_angle(-dx, -dz) & 0xFFF;
                                        d = r - d + 1;
                                        fux = (ArkenoidFuxF *)it->FUX;
                                        if (fux != NULL) {
                                            if (self->can_do & 0x80) {
                                                m = FindExtension(it, 0x800);
                                                if (m != NULL) {
                                                    other->XYZ.x -= (d * sin_cos_table[(ang - 0x400) & 0xFFF].unk2) >> 12;
                                                    other->XYZ.z -= (d * sin_cos_table[ang].unk2) >> 12;
                                                    ang += 0x800;
                                                    ang &= 0xFFF;
                                                    ang += angle_diff((m->Xa + 0x800) & 0xFFF, ang);
                                                    ang &= 0xFFF;
                                                    m->Xa = ang;
                                                    PlaySfx(0x580, NULL, &eng->XYZ, 0x1000, 0x1E00, 0);
                                                }
                                            } else {
                                                if (r / 2 < d) {
                                                    d = r;
                                                }
                                                eng->XYZ.x += (d * sin_cos_table[(ang - 0x400) & 0xFFF].unk2) >> 12;
                                                eng->XYZ.z += (d * sin_cos_table[ang].unk2) >> 12;
                                                if (mine != NULL) {
                                                    m = FindExtension(it, 0x800);
                                                    if (m != NULL) {
                                                        if (!(fux->flags & 0x80)) {
                                                            m->Xa = ang;
                                                            dx = (mine->Xvel + m->Xvel) / 2;
                                                            m->Xvel = dx;
                                                            mine->Xvel = dx;
                                                        }
                                                        PlaySfx(0x580, NULL, &eng->XYZ, 0x1000, 0x1E00, 0);
                                                    }
                                                    ang += 0x800;
                                                    ang &= 0xFFF;
                                                    ang += angle_diff((mine->Xa + 0x800) & 0xFFF, ang);
                                                    ang &= 0xFFF;
                                                    mine->Xa = ang;
                                                }
                                            }
                                            hit = 1;
                                        }
                                    }
                                    } while (0);
                                }
                            }
                        }
                    }
                }
                it = it->Solid.Child;
            } while (it != NULL);
        }
    }
    return hit;
}

s32 TestArkObject2Hero(EXTengine *arg0, u16 arg1) {
    s32 i;
    FlagRecord *rec;
    s32 r;
    s32 dz;
    s32 dx;
    EXTengine *eng;
    HeroInfo *hero;
    HeroInfo *base = Heroes;

    for (i = 0; i < 4; i++) {
        hero = &base[i];
        if (hero->hero_status & 0xF800) {
            continue;
        }
        eng = hero->hero_eng;
        if (eng == NULL) {
            continue;
        }
        rec = FindCollisionBox(eng, 0x40);
        if (rec == NULL) {
            goto next;
        }
        dx = eng->XYZ.x - arg0->XYZ.x;
        dz = eng->XYZ.z - arg0->XYZ.z;
        r = rec->radius + arg1;
        r = r * r;
        if ((dx * dx) + (dz * dz) < r) {
            return i;
        }
    next:;
    }
    return -1;
}

void Plot_ArkLaserWall(NAS *nas) {
    EXTengine *eng;
    subengine *sub;

    if (GameExitFlags & 0x801) {
        ArkWallFlags &= ~nas->UserInfo.flags;
        KillNAS(nas);
        return;
    }
    eng = nas->Engine;
    if (eng != NULL) {
        if (CrateMasterState == 0) {
            ArkWallFlags &= ~nas->UserInfo.flags;
            if (eng->sfx != NULL) {
                StopSfx(eng->sfx);
            }
            PlaySfx(0x5B8, NULL, &eng->XYZ, 0x1000, 0x1E00, 0);
            KillNAS(nas);
            return;
        }
        sub = eng->sub;
        if (sub != NULL) {
            do {
                sub = sub->next;
            } while (sub != NULL);
        }
    }
}

void Init_RepulseRing(NAS *nas)
{
  EXTengine *eng;
  char new_var;
  subengine *sub;
  eng = nas->Engine;
  if (eng != 0)
  {
    nas->UserInfo.user1 = RoundWinner;
    eng->xform.order = 0;
    eng->xform.hasScale = 1;
    sub = eng->sub;
    eng->flags |= 0x21;
    sub->xform.order = (new_var = 0);
    sub->u6C.dbase = &HeroModelBank[DB_BallsEffects];
    sub->entity = 0x2014;
    sub->xform.hasScale = 1;
    sub->XYZ.y = 0x80;
    sub->flags = (sub->flags & 0xFFFF7FFF) | 0x21;
    PlaySfx(0x5D6, 0, 0, 0x1000, 0x1E00, new_var);
    PlaySfx(0x5D7, &eng->sfx, 0, 0x1000, 0x1E00, 0);
    nas->UserInfo.user2 = 0xF0;
    PickupCounts[0] += 1;
  }
  if (nas->Failure != 0)
  {
    KillNAS(nas);
  }
}

s32 GetArkPIContour(EXTengine *v) {
    return v->XYZ.y - ((World_floor_level - (v->XYZ.z * sin_cos_table[(ArkFloorTiltX - 0x400) & 0xFFF].unk2 >> 12)) +
                       (v->XYZ.x * sin_cos_table[(ArkFloorTiltZ - 0x400) & 0xFFF].unk2 >> 12));
}

s32 GetArkContour(EXTengine *arg0) {
    return arg0->XYZ.y - World_floor_level;
}

void Plot_ArkDeadWall(NAS *arg0) {
    EXTengine *eng;
    subengine *sub;

    if (ArkFloorState == 0) {
        ArkWallFlags &= ~arg0->UserInfo.flags;
        KillNAS(arg0);
        return;
    }
    eng = arg0->Engine;
    if (eng != NULL) {
        if (arg0->UserInfo.user1 != 0) {
            arg0->UserInfo.user1 = arg0->UserInfo.user1 - 1;
        } else {
            eng->flags |= 0x8000;
        }
        sub = eng->sub;
        if (sub != NULL) {
            do {
                sub->entity = (GameFrameCount & 7) + 0x2001;
                sub = sub->next;
            } while (sub != NULL);
        }
    }
}

void Plot_ArkCameraFlash(NAS *arg0)
{
  long new_var;
  EXTengine *eng = arg0->Engine;
  if (eng != 0)
  {
    ArkenoidCircle *base = CameraFlashCircles;
    subengine *sub = eng->sub;
    ArkenoidCircle *c = &base[arg0->UserInfo.user1];
    if (c->x != 0)
    {
      sub->xform.scale.vx = c->x;
      sub->xform.scale.vy = c->z;
      new_var = c->r;
      /* The crowd's camera flashes, off in the dark behind the top goal. In a wide view they stay out of sight, as they looked like blue sparks there. They still run, so nothing else about the game changes. */
      if (gfx_view_extra() > 0) {
        sub->flags &= ~0x8000;
      } else {
        sub->flags |= 0x8000;
      }
      sub->xform.dirty = 1;
      sub->xform.scale.vx = new_var;
      arg0->UserInfo.user1 += 1;
    }
    else
    {
      KillNAS(arg0);
    }
  }
}

void Init_ArkCameraFlash(NAS *arg0) {
    EXTengine *eng = arg0->Engine;
    subengine *sub;
    if (eng != NULL) {
        obj_dbase *val;
        sub = eng->sub;
        val = MapScene->dbase;
        (sub->entity) = 0x2017;
        (sub->xform.hasScale) = 1;
        (sub->xform.order) = 0;
        (sub->u6C.dbase) = val;
        (arg0->UserInfo.user1) = 0;
        if (gfx_view_extra() > 0) {
            sub->flags &= ~0x8000;
        }
    }
    if ((arg0->Failure) != 0) {
        KillNAS(arg0);
    }
}

void Plot_seaweed(NAS *arg0) {
    if ((arg0->Engine) != 0) {
        RunNasAnim(arg0);
    }
}

void Init_seaweed(NAS *arg0) {
    EXTengine *eng = arg0->Engine;
    if (eng != NULL) {
        ScriptCursor *cur;
        eng->sub->u6C.dbase = MapScene->dbase;
        cur = ScriptCursorFirst(arg0, &SeaweedScriptInit);
        if (cur != NULL) {
            u8 *trig = (u8*)arg0->trigger;
            if (trig != NULL) {
                MapTriggerInfo *info = ((NASTrigger *)trig)->InfoStruct;
                s32 n = info->val1;
                ((void (*)(EXTanimator*, s32))GotoLinkAnim)((EXTanimator*)cur, n);
                if (n < 2) {
                    RunNasAnim(arg0);
                    *(u16 *)&cur->frame += Random(8);
                }
                eng->sub->flags |= 0x02000000;
                eng->sub->otz = *(u16 *)&info->val2;
            }
        }
    }
    if (arg0->Failure != 0) {
        KillNAS(arg0);
    }
}

void Init_N_Gin(NAS *nas) {
    EXTengine *eng;
    EXTobject *obj;

    eng = nas->Engine;
    if (eng != NULL) {
        ScriptCursorFirst(nas, &NGinScriptInit);
        ArkBallSpawner = eng;
        eng->sub->u6C.dbase = &HeroModelBank[DB_Ngin];
        eng->sub->entity = 0x2001;
        ArkNGin = obj = (EXTobject *)AddObject(nas);
        if (obj != NULL) {
            LinkObject(nas);
            AddSolid(nas, 0x200);
            nas->FUX = (EXT *)obj;
            obj->whatami = 0xE;
            obj->status = 0;
            obj->countdown = 0x186;
            obj->can_do = 0;
        }
        eng->XYZ.y = -0x1000;
        nas->Class &= 0xFDFF;
        eng->xform.order = 1;
        eng->flags &= 0xFFFF7FFF;
        FetchDefaultColBox(eng, 0x50);
    }
    if (nas->Failure != 0) {
        KillNAS(nas);
    }
}

NAS *ArkFreeBallSlot(void) {
    s32 var_v0;
    NAS *temp_v0;
    EXTobject *temp_v0_2;
    NAS *var_v1;

    var_v1 = HeadOfBalls;
    var_v0 = 0;
    if (var_v1 != NULL) {
        do {
            var_v1 = (var_v1->Group.Child);
            var_v0 += 1;
        } while (var_v1 != NULL);
    }
    if (var_v0 >= 9) {
        return NULL;
    }
    temp_v0 = CreateNAS(0x1000, 0x1000, 0x1000, 0x1501, 0x11);
    if ((temp_v0 != NULL) && ((temp_v0->Engine) != 0)) {
        temp_v0_2 = (EXTobject *)temp_v0->FUX;
        if (temp_v0_2 != NULL) {
            (temp_v0_2->status) = 0;
        }
    }
    return temp_v0;
}

s32 ArkWallIndex(s32 arg0, s32 arg1) {
    s32 row;

    row = arg0 == ArkSidePlayer0;
    if (arg0 == ArkSidePlayer2) {
        row = 2;
    }
    if (arg0 == ArkSidePlayer1) {
        row = 3;
    }
    if (arg1 == *ArkWallTargets[row][0]) {
        return 0;
    }
    if (arg1 == *ArkWallTargets[row][1]) {
        return 1;
    }
    if (arg1 == *ArkWallTargets[row][2]) {
        return 2;
    }
    return 3;
}

void SetArkHeroGrab(u32 arg0) {
    HeroInfo *base;
    HeroInfo *h;

    ArkHeroSetSpeed(arg0);
    base = Heroes;
    h = &base[arg0];
    h->hero_move->velocity_enable = 1;
    SetHeroSeq(arg0, 0x1D);
    h->hero_weapon_timer = 0x96;
    h->hero_attack_counter = 0;
    PlaySfx(ArkGrabTimes[arg0], &h->hero_eng->sfx, NULL, 0x1000, 0x1E00, 0);
}

void SetArkHeroRedKick(u32 arg0) {
    HeroInfo *base;
    HeroInfo *h;

    crystal_note("special kick", arg0);
    ArkHeroSetSpeed(arg0);
    base = Heroes;
    h = &base[arg0];
    h->hero_move->velocity_enable = 1;
    SetHeroSeq(arg0, 0x1D);
    ArkRedKickTimer = Random(0x3C) + 0x3C;
    h->hero_attack_counter = 0;
    PlaySfx(ArkKickFrames[arg0], NULL, NULL, 0x1000, 0x1E00, 0);
}

void ArkHeroDie(u32 arg0) {
    HeroInfo *base = Heroes;
    HeroInfo *h = &base[arg0];

    h->hero_frozen = 5;
    if (h->hero_hit != 0) {
        h->hero_hit--;
    } else {
        SetHeroAction(arg0, 0x25);
    }
    ProcessHeroAnim(arg0);
}

void ArkHeroLose(u32 arg0) {
    Heroes[arg0].hero_frozen = 5;
    ProcessHeroAnim(arg0);
}

void SetArkHeroMove(u32 arg0) {
    ArkHeroSetSpeed(arg0);
    SetHeroSeq(arg0, 0x1A);
}

void SetArkHeroIdle(u32 arg0) {
    HeroInfo *base = Heroes;
    HeroInfo *h = &base[arg0];

    if (h->hero_eng->sfx != NULL) {
        StopSfx(h->hero_eng->sfx);
    }
    ArkHeroSetSpeed(arg0);
    SetHeroSeq(arg0, 0x19);
    h->hero_idle_count = Random(0x96) + 0xB4;
}

bool TestForMove(u32 arg0) {
    s32 act;
    u16 st = Heroes[arg0].hero_status;

    act = 0x22;
    if (!(st & 0x200)) {
        act = 0x23;
        if (!(st & 0x400)) {
            return 0;
        }
    }
    SetHeroAction(arg0, act);
    return 1;
}

bool TestArkenoidStop(u32 arg0) {
    HeroInfo *base = Heroes;
    u16 st = base[arg0].hero_status;
    s32 act;

    if (st & 0x200) {
        act = 0x22;
    } else if (st & 0x2000) {
        act = 0x24;
    } else if (st & 0x400) {
        act = 0x23;
    } else {
        return 0;
    }
    SetHeroAction(arg0, act);
    return 1;
}

void AR_UpdateShadow(u32 arg0) {
    HeroInfo *base = Heroes;
    HeroInfo *h = &base[arg0];
    EXTengine *shadow = h->hero_shadow;

    shadow->XYZ = h->hero_eng->XYZ;
    shadow->XYZ.y -= ApplyContour(shadow);
    shadow->xform.rot.vy = h->hero_eng->xform.rot.vy;
    shadow->xform.dirty = 1;
    if (h->hero_status & 0xF800) {
        shadow->sub->flags &= ~0x8000;
    }
}


void AR_InitShadow(u32 arg0) {
    HeroInfo *base = Heroes;
    HeroInfo *h = &base[arg0];
    EXTengine *s = h->hero_shadow;

    s->sub->u6C.dbase = &HeroModelBank[DB_BallsVehicle];
    s->sub->entity = 0x2002;
    s->XYZ = h->hero_eng->XYZ;
    s->xform.order = 0;
    s->flags |= 0x8041;
    s->sub->scale = 0x200;
    s->sub->flags |= 0x42000000;
    s->sub->otz = -0x10;
}

s32 ArkAddPolar(s32 arg0, s16 arg1, s32 arg2, s16 arg3) {
    s32 a = arg1 * sin_cos_table[((arg0 & 0xFFFF) - 0x400) & 0xFFF].unk2;
    s32 b = arg1 * sin_cos_table[arg0 & 0xFFF].unk2;
    s32 c = arg3 * sin_cos_table[((arg2 & 0xFFFF) - 0x400) & 0xFFF].unk2;
    s32 d = arg3 * sin_cos_table[arg2 & 0xFFF].unk2;
    s32 x = a >> 12;
    s32 z = b >> 12;
    x += c >> 12;
    z += d >> 12;
    return get_angle(x, z) & 0xFFFF;
}

bool AR_PI_TestLaunchBounds(EXTengine *arg0, EXTobject *obj) {
    ArkenoidCircle *base = ArkPosts;
    ArkenoidCircle *c;
    s32 i;
    s32 dx;
    s32 dz;
    s32 r;

    for (i = 0; i < 4; i++) {
        c = &base[i];
        if (arg0->collision_box.flags & 0x40) {
            r = c->r + arg0->collision_box.radius;
        } else {
            r = c->r + 0x80;
        }
        dx = arg0->XYZ.x - c->x;
        dz = arg0->XYZ.z - c->z;
        if (dx * dx + dz * dz < r * r) {
            return 1;
        }
    }
    return 0;
}

bool AR_NG_TestOutOfBounds(EXTengine *arg0, EXTobject *arg1, bool arg2) {
    s32 lim;
    s32 x;
    s32 z;
    s32 d;

    lim = 0xA00;
    if (arg2 != 0) {
        lim = 0x1000;
    }
    x = arg0->XYZ.x;
    if (x > lim) {
        arg1->player = ArkSidePlayer1;
        return 1;
    }
    if (x < -lim) {
        arg1->player = ArkSidePlayer2;
        return 1;
    }
    z = arg0->XYZ.z;
    if (z > lim) {
        arg1->player = ArkSidePlayer3;
        return 1;
    }
    if (z < -lim) {
        arg1->player = ArkSidePlayer0;
        return 1;
    }
    if (arg2 != 0) {
        d = arg1->player;
        if (d == ArkSidePlayer3 || d == ArkSidePlayer0) {
            if (x > 0x680) {
                arg0->XYZ.x = 0x680;
            }
            if (arg0->XYZ.x < -0x680) {
                arg0->XYZ.x = -0x680;
            }
        } else {
            if (z > 0x680) {
                arg0->XYZ.z = 0x680;
            }
            if (arg0->XYZ.z < -0x680) {
                arg0->XYZ.z = -0x680;
            }
        }
    }
    return 0;
}

bool AR_BA_TestOutOfBounds(EXTengine *arg0, EXTobject *arg1, bool arg2) {
    s32 lim;
    s32 x;
    s32 z;
    s32 d;

    lim = 0xA00;
    if (arg2 != 0) {
        lim = 0xB80;
    }
    x = arg0->XYZ.x;
    if (x > lim) {
        arg1->player = ArkSidePlayer1;
        return 1;
    }
    if (x < -lim) {
        arg1->player = ArkSidePlayer2;
        return 1;
    }
    z = arg0->XYZ.z;
    if (z > lim) {
        arg1->player = ArkSidePlayer3;
        return 1;
    }
    if (z < -lim) {
        arg1->player = ArkSidePlayer0;
        return 1;
    }
    if (arg2 != 0) {
        d = arg1->player;
        if (d == ArkSidePlayer3 || d == ArkSidePlayer0) {
            if (x > 0x600) {
                arg0->XYZ.x = 0x600;
            }
            if (arg0->XYZ.x < -0x600) {
                arg0->XYZ.x = -0x600;
            }
        } else {
            if (z > 0x600) {
                arg0->XYZ.z = 0x600;
            }
            if (arg0->XYZ.z < -0x600) {
                arg0->XYZ.z = -0x600;
            }
        }
    }
    return 0;
}

void AR_Triggers(NASTrigger *arg0, s32 arg1) {
}

void AR_EarliestTriggers(void) {
}

void AR_RestartLevel(void) {
}

void AR_SetUp(void) {
    LevelSpecs.LevelPreInit = AR_PreInitLevel;
    LevelSpecs.LevelInit = AR_InitLevel;
    LevelSpecs.LevelRestartInit = AR_InitLevel;
    LevelSpecs.LevelRoutine = AR_UpdateLevel;
    LevelSpecs.PostTriggers = AR_Triggers;
    LevelSpecs.EarliestTriggers = AR_EarliestTriggers;
    LevelSpecs.SpecTriggerFunc = 0;
    LevelSpecs.OnOffWindowTest = 0;
    LevelSpecs.GetContour = GetArkContour;
    LevelSpecs.FinishQuick = FinishArkLevel;
}
