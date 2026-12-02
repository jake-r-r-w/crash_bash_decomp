/* The European disc's (SCES-02834) files as the USA game has them: made by port/pal_table.mjs from both discs, numbers only. Each USA
 * file's place and size in the European CRASHBSH.DAT, and what's done with it (platform/paldata.c; docs/PORT.md, The European disc). */
#include "paldata.h"

const unsigned PalDatSize = 110321664u;
const unsigned PalDatCrc = 0x294864FDu;
/* its program file (SCES_028.34), which a word only it has is read from */
const unsigned PalExeSize = 438272u;
const unsigned PalExeCrc = 0x8F6AE045u;

const PalFile PalFiles[PAL_FILES] = {
    { 0, 14192, PAL_COPY }, { 7, 129834, PAL_COPY }, /* 000 */
    { 71, 14192, PAL_COPY }, { 78, 254780, PAL_COPY }, /* 002 */
    { 203, 14192, PAL_COPY }, { 210, 170284, PAL_COPY }, /* 004 */
    { 294, 14192, PAL_COPY }, { 301, 168866, PAL_COPY }, /* 006 */
    { 384, 10968, PAL_COPY }, { 390, 106360, PAL_COPY }, /* 008 */
    { 442, 10968, PAL_COPY }, { 448, 122242, PAL_COPY }, /* 00A */
    { 508, 10968, PAL_COPY }, { 514, 112480, PAL_COPY }, /* 00C */
    { 569, 10968, PAL_COPY }, { 575, 102246, PAL_COPY }, /* 00E */
    { 625, 18624, PAL_COPY }, { 635, 102394, PAL_COPY }, /* 010 */
    { 686, 18624, PAL_COPY }, { 696, 98294, PAL_COPY }, /* 012 */
    { 745, 16960, PAL_COPY }, { 754, 488, PAL_COPY }, /* 014 */
    { 755, 16960, PAL_COPY }, { 764, 488, PAL_COPY }, /* 016 */
    { 765, 16960, PAL_COPY }, { 774, 488, PAL_COPY }, /* 018 */
    { 775, 16960, PAL_COPY }, { 784, 488, PAL_COPY }, /* 01A */
    { 785, 16960, PAL_COPY }, { 794, 488, PAL_COPY }, /* 01C */
    { 795, 43128, PAL_COPY }, { 817, 214782, PAL_COPY }, /* 01E */
    { 922, 43128, PAL_COPY }, { 944, 274244, PAL_COPY }, /* 020 */
    { 1078, 43128, PAL_COPY }, { 1100, 179566, PAL_COPY }, /* 022 */
    { 1188, 43128, PAL_COPY }, { 1210, 131088, PAL_COPY }, /* 024 */
    { 1275, 55768, PAL_COPY }, { 1303, 126954, PAL_COPY }, /* 026 */
    { 1366, 43928, PAL_COPY }, { 1388, 54568, PAL_COPY }, /* 028 */
    { 1415, 46552, PAL_COPY }, { 1438, 122290, PAL_COPY }, /* 02A */
    { 1498, 21088, PAL_COPY }, { 1509, 44836, PAL_COPY }, /* 02C */
    { 1531, 37048, PAL_COPY }, { 1550, 84730, PAL_COPY }, /* 02E */
    { 1592, 33368, PAL_COPY }, { 1609, 104610, PAL_COPY }, /* 030 */
    { 1661, 45968, PAL_COPY }, { 1684, 68602, PAL_COPY }, /* 032 */
    { 1718, 51712, PAL_COPY }, { 1744, 328240, PAL_COPY }, /* 034 */
    { 1905, 45288, PAL_COPY }, { 1928, 109322, PAL_COPY }, /* 036 */
    { 1982, 35472, PAL_COPY }, { 2000, 82992, PAL_COPY }, /* 038 */
    { 2041, 39720, PAL_COPY }, { 2061, 142764, PAL_COPY }, /* 03A */
    { 2131, 48928, PAL_COPY }, { 2155, 295190, PAL_COPY }, /* 03C */
    { 2300, 45192, PAL_COPY }, { 2323, 170454, PAL_COPY }, /* 03E */
    { 2407, 45192, PAL_COPY }, { 2430, 137644, PAL_COPY }, /* 040 */
    { 2498, 45192, PAL_COPY }, { 2521, 538366, PAL_COPY }, /* 042 */
    { 2784, 51384, PAL_COPY }, { 2810, 223362, PAL_COPY }, /* 044 */
    { 2920, 34504, PAL_COPY }, { 2937, 103932, PAL_COPY }, /* 046 */
    { 2988, 44680, PAL_COPY }, { 3010, 114868, PAL_COPY }, /* 048 */
    { 3067, 46040, PAL_COPY }, { 3090, 217216, PAL_COPY }, /* 04A */
    { 3197, 43984, PAL_COPY }, { 3219, 165110, PAL_COPY }, /* 04C */
    { 3300, 44496, PAL_COPY }, { 3322, 154316, PAL_COPY }, /* 04E */
    { 3398, 59176, PAL_COPY }, { 3427, 304320, PAL_COPY }, /* 050 */
    { 3576, 57648, PAL_COPY }, { 3605, 187454, PAL_COPY }, /* 052 */
    { 3697, 55080, PAL_COPY }, { 3724, 255026, PAL_COPY }, /* 054 */
    { 3849, 48032, PAL_COPY }, { 3873, 224614, PAL_COPY }, /* 056 */
    { 3983, 56032, PAL_COPY }, { 4011, 225728, PAL_COPY }, /* 058 */
    { 4122, 48032, PAL_COPY }, { 4146, 246062, PAL_COPY }, /* 05A */
    { 4308, 58640, PAL_COPY }, { 4337, 246164, PAL_COPY }, /* 05C */
    { 4458, 57104, PAL_COPY }, { 4486, 267372, PAL_COPY }, /* 05E */
    { 4617, 52264, PAL_COPY }, { 4643, 177064, PAL_COPY }, /* 060 */
    { 4730, 59960, PAL_COPY }, { 4760, 208500, PAL_COPY }, /* 062 */
    { 4862, 60144, PAL_COPY }, { 4892, 218312, PAL_COPY }, /* 064 */
    { 4267, 82920, PAL_COPY }, { 4999, 414268, PAL_COPY }, /* 066 */
    { 5202, 44736, PAL_COPY }, { 5224, 153052, PAL_COPY }, /* 068 */
    { 5299, 35624, PAL_COPY }, { 5317, 95940, PAL_COPY }, /* 06A */
    { 5364, 44976, PAL_COPY }, { 5386, 58198, PAL_COPY }, /* 06C */
    { 5415, 52280, PAL_COPY }, { 5441, 156114, PAL_COPY }, /* 06E */
    { 5518, 45416, PAL_COPY }, { 5541, 125884, PAL_COPY }, /* 070 */
    { 5603, 48360, PAL_COPY }, { 5627, 155416, PAL_COPY }, /* 072 */
    { 5703, 37576, PAL_COPY }, { 5722, 69792, PAL_COPY }, /* 074 */
    { 5757, 43928, PAL_COPY }, { 5779, 158978, PAL_COPY }, /* 076 */
    { 5857, 63152, PAL_COPY }, { 5888, 101374, PAL_COPY }, /* 078 */
    { 5951, 7288, PAL_COPY }, { 5955, 65524, PAL_COPY }, /* 07A */
    { 5988, 42576, PAL_COPY }, { 6009, 44764, PAL_COPY }, /* 07C */
    { 6031, 217896, PAL_COPY }, { 6138, 85956, PAL_COPY }, /* 07E */
    { 6180, 161656, PAL_COPY }, { 6259, 127972, PAL_COPY }, /* 080 */
    { 6322, 136160, PAL_PICTURES }, { 6389, 276712, PAL_COPY }, /* 082 */
    { 6525, 224, PAL_COPY }, { 6526, 17384, PAL_COPY }, /* 084 */
    { 6535, 3976, PAL_COPY }, { 6537, 1892, PAL_COPY }, /* 086 */
    { 6538, 262188, PAL_COPY }, { 6667, 245804, PAL_COPY }, /* 088 */
    { 6788, 262188, PAL_COPY }, { 6917, 262188, PAL_COPY }, /* 08A */
    { 7046, 262188, PAL_COPY }, { 7359, 9388, PAL_COPY }, /* 08C */
    { 7364, 5168, PAL_COPY }, { 7367, 7864, PAL_COPY }, /* 08E */
    { 7371, 8520, PAL_COPY }, { 7376, 11608, PAL_COPY }, /* 090 */
    { 7382, 1660, PAL_COPY }, { 7383, 1148, PAL_COPY }, /* 092 */
    { 7384, 4564, PAL_COPY }, { 7387, 4516, PAL_COPY }, /* 094 */
    { 7390, 5128, PAL_COPY }, { 7393, 13112, PAL_COPY }, /* 096 */
    { 7400, 7532, PAL_COPY }, { 7404, 91472, PAL_COPY }, /* 098 */
    { 7449, 175392, PAL_COPY }, { 7535, 143026, PAL_COPY }, /* 09A */
    { 7605, 178220, PAL_COPY }, { 7693, 111804, PAL_COPY }, /* 09C */
    { 7748, 202722, PAL_COPY }, { 7848, 228848, PAL_COPY }, /* 09E */
    { 7960, 219714, PAL_COPY }, { 8068, 192236, PAL_COPY }, /* 0A0 */
    { 8162, 221796, PAL_COPY }, { 8271, 144326, PAL_COPY }, /* 0A2 */
    { 8342, 156178, PAL_COPY }, { 8419, 172634, PAL_COPY }, /* 0A4 */
    { 8504, 171820, PAL_COPY }, { 8588, 172476, PAL_COPY }, /* 0A6 */
    { 8673, 224116, PAL_COPY }, { 8783, 224042, PAL_COPY }, /* 0A8 */
    { 8893, 175692, PAL_COPY }, { 8979, 167258, PAL_COPY }, /* 0AA */
    { 9061, 220176, PAL_COPY }, { 9169, 203402, PAL_COPY }, /* 0AC */
    { 9269, 218914, PAL_COPY }, { 9376, 126388, PAL_COPY }, /* 0AE */
    { 9438, 146424, PAL_COPY }, { 9510, 170826, PAL_COPY }, /* 0B0 */
    { 9594, 154356, PAL_COPY }, { 9670, 169108, PAL_COPY }, /* 0B2 */
    { 9753, 167490, PAL_COPY }, { 9835, 211056, PAL_COPY }, /* 0B4 */
    { 31280, 21750, PAL_COPY }, { 31291, 22454, PAL_COPY }, /* 0B6 */
    { 31302, 22438, PAL_COPY }, { 31313, 22486, PAL_COPY }, /* 0B8 */
    { 31324, 22566, PAL_COPY }, { 31336, 19702, PAL_COPY }, /* 0BA */
    { 31346, 22598, PAL_COPY }, { 31358, 20230, PAL_COPY }, /* 0BC */
    { 31368, 26982, PAL_COPY }, { 31382, 26184, PAL_COPY }, /* 0BE */
    { 31395, 24664, PAL_COPY }, { 31408, 22486, PAL_COPY }, /* 0C0 */
    { 31419, 24504, PAL_COPY }, { 31431, 19702, PAL_COPY }, /* 0C2 */
    { 31441, 25832, PAL_COPY }, { 31454, 20230, PAL_COPY }, /* 0C4 */
    { 31464, 40064, PAL_COPY }, { 31484, 36946, PAL_COPY }, /* 0C6 */
    { 31503, 37232, PAL_COPY }, { 31522, 39888, PAL_COPY }, /* 0C8 */
    { 31542, 39490, PAL_COPY }, { 31562, 36178, PAL_COPY }, /* 0CA */
    { 31580, 37634, PAL_COPY }, { 31599, 36416, PAL_COPY }, /* 0CC */
    { 31617, 39062, PAL_COPY }, { 31637, 38728, PAL_COPY }, /* 0CE */
    { 31656, 38294, PAL_COPY }, { 31675, 35510, PAL_COPY }, /* 0D0 */
    { 31693, 40312, PAL_COPY }, { 31713, 33702, PAL_COPY }, /* 0D2 */
    { 31730, 39864, PAL_COPY }, { 31750, 34966, PAL_COPY }, /* 0D4 */
    { 31768, 137040, PAL_COPY }, { 31835, 143056, PAL_COPY }, /* 0D6 */
    { 31905, 162240, PAL_COPY }, { 31985, 177920, PAL_COPY }, /* 0D8 */
    { 32072, 188368, PAL_COPY }, { 32164, 170640, PAL_COPY }, /* 0DA */
    { 32248, 162240, PAL_COPY }, { 32328, 177920, PAL_COPY }, /* 0DC */
    { 32415, 237952, PAL_COPY }, { 32532, 149344, PAL_COPY }, /* 0DE */
    { 32605, 186240, PAL_COPY }, { 32696, 186240, PAL_COPY }, /* 0E0 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0E2 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0E4 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0E6 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0E8 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0EA */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0EC */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0EE */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0F0 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 0F2 */
    { 0, 0, PAL_NONE }, { 20711, 128640, PAL_COPY }, /* 0F4 */
    { 20774, 128640, PAL_COPY }, { 20837, 128640, PAL_COPY }, /* 0F6 */
    { 20900, 128640, PAL_COPY }, { 20963, 128640, PAL_COPY }, /* 0F8 */
    { 21026, 128640, PAL_COPY }, { 21089, 128640, PAL_COPY }, /* 0FA */
    { 21152, 128640, PAL_COPY }, { 21215, 128640, PAL_COPY }, /* 0FC */
    { 21278, 128640, PAL_COPY }, { 21341, 128640, PAL_COPY }, /* 0FE */
    { 21404, 254640, PAL_COPY }, { 21529, 254640, PAL_COPY }, /* 100 */
    { 21654, 254640, PAL_COPY }, { 21779, 254640, PAL_COPY }, /* 102 */
    { 21904, 254640, PAL_COPY }, { 22029, 254640, PAL_COPY }, /* 104 */
    { 22154, 254640, PAL_COPY }, { 22279, 254640, PAL_COPY }, /* 106 */
    { 22404, 254640, PAL_COPY }, { 22529, 254640, PAL_COPY }, /* 108 */
    { 22654, 254640, PAL_COPY }, { 22779, 254640, PAL_COPY }, /* 10A */
    { 22904, 254640, PAL_COPY }, { 23029, 254640, PAL_COPY }, /* 10C */
    { 23154, 254640, PAL_COPY }, { 23279, 254640, PAL_COPY }, /* 10E */
    { 32787, 137596, PAL_COPY }, { 32855, 167352, PAL_COPY }, /* 110 */
    { 32937, 279558, PAL_COPY }, { 33074, 202098, PAL_COPY }, /* 112 */
    { 33173, 8422, PAL_COPY }, { 33178, 80862, PAL_COPY }, /* 114 */
    { 33218, 82996, PAL_COPY }, { 33259, 156289, PAL_COPY }, /* 116 */
    { 33336, 143924, PAL_COPY }, { 33407, 130845, PAL_COPY }, /* 118 */
    { 33471, 138947, PAL_COPY }, { 33539, 139604, PAL_COPY }, /* 11A */
    { 33608, 137599, PAL_COPY }, { 33676, 141562, PAL_COPY }, /* 11C */
    { 33746, 147155, PAL_COPY }, { 33818, 150804, PAL_COPY }, /* 11E */
    { 33892, 240105, PAL_COPY }, { 34010, 138204, PAL_COPY }, /* 120 */
    { 34078, 146647, PAL_COPY }, { 34150, 134731, PAL_COPY }, /* 122 */
    { 34216, 125098, PAL_COPY }, { 34278, 146118, PAL_COPY }, /* 124 */
    { 34350, 273922, PAL_COPY }, { 34484, 142102, PAL_COPY }, /* 126 */
    { 34554, 154828, PAL_COPY }, { 34630, 134244, PAL_COPY }, /* 128 */
    { 34696, 144214, PAL_COPY }, { 34767, 146906, PAL_COPY }, /* 12A */
    { 34839, 120129, PAL_COPY }, { 34898, 2808, PAL_COPY }, /* 12C */
    { 34900, 130713, PAL_COPY }, { 34964, 260115, PAL_COPY }, /* 12E */
    { 35321, 112968, PAL_COPY }, { 35377, 32580, PAL_COPY }, /* 130 */
    { 35393, 2328, PAL_COPY }, { 35395, 2936, PAL_COPY }, /* 132 */
    { 35397, 69456, PAL_COPY }, { 35431, 14372, PAL_COPY }, /* 134 */
    { 35439, 224, PAL_COPY }, { 35440, 22612, PAL_COPY }, /* 136 */
    { 35452, 44296, PAL_INTERFACE }, { 35474, 29640, PAL_COPY }, /* 138 */
    { 35489, 33168, PAL_FONT }, { 35506, 120, PAL_COPY }, /* 13A */
    { 35507, 10768, PAL_COPY }, { 35513, 22288, PAL_COPY }, /* 13C */
    { 35524, 15352, PAL_COPY }, { 35532, 32498, PAL_COPY }, /* 13E */
    { 35548, 34536, PAL_COPY }, { 35565, 22824, PAL_COPY }, /* 140 */
    { 35577, 2328, PAL_COPY }, { 35579, 2936, PAL_COPY }, /* 142 */
    { 35581, 69456, PAL_COPY }, { 35615, 14372, PAL_COPY }, /* 144 */
    { 35623, 224, PAL_COPY }, { 35624, 22612, PAL_COPY }, /* 146 */
    { 35636, 44296, PAL_INTERFACE }, { 35658, 29640, PAL_COPY }, /* 148 */
    { 35673, 33168, PAL_FONT }, { 35690, 120, PAL_COPY }, /* 14A */
    { 35691, 21072, PAL_COPY }, { 35702, 15240, PAL_COPY }, /* 14C */
    { 35710, 69456, PAL_COPY }, { 35744, 14372, PAL_COPY }, /* 14E */
    { 35752, 224, PAL_COPY }, { 35753, 22612, PAL_COPY }, /* 150 */
    { 35765, 44296, PAL_INTERFACE }, { 35787, 29640, PAL_COPY }, /* 152 */
    { 35802, 33168, PAL_FONT }, { 35819, 120, PAL_COPY }, /* 154 */
    { 35820, 21072, PAL_COPY }, { 35831, 15240, PAL_COPY }, /* 156 */
    { 35839, 35456, PAL_COPY }, { 35857, 4984, PAL_COPY }, /* 158 */
    { 35860, 224, PAL_COPY }, { 35861, 22612, PAL_COPY }, /* 15A */
    { 35873, 44296, PAL_INTERFACE }, { 35895, 29640, PAL_COPY }, /* 15C */
    { 35910, 33168, PAL_FONT }, { 35927, 120, PAL_COPY }, /* 15E */
    { 35928, 17808, PAL_COPY }, { 35937, 14840, PAL_COPY }, /* 160 */
    { 35945, 27040, PAL_COPY }, { 35959, 22700, PAL_COPY }, /* 162 */
    { 35971, 69456, PAL_COPY }, { 36005, 14372, PAL_COPY }, /* 164 */
    { 36013, 224, PAL_COPY }, { 36014, 22612, PAL_COPY }, /* 166 */
    { 36026, 44296, PAL_INTERFACE }, { 36048, 29640, PAL_COPY }, /* 168 */
    { 36063, 33168, PAL_FONT }, { 36080, 120, PAL_COPY }, /* 16A */
    { 36081, 69456, PAL_COPY }, { 36115, 14372, PAL_COPY }, /* 16C */
    { 36123, 44296, PAL_INTERFACE }, { 36145, 29640, PAL_COPY }, /* 16E */
    { 36160, 33168, PAL_FONT }, { 36177, 120, PAL_COPY }, /* 170 */
    { 36178, 224, PAL_COPY }, { 36179, 22612, PAL_COPY }, /* 172 */
    { 36191, 33168, PAL_FONT }, { 36208, 120, PAL_COPY }, /* 174 */
    { 36209, 44296, PAL_INTERFACE }, { 36231, 29640, PAL_COPY }, /* 176 */
    { 36246, 16440, PAL_COPY }, { 36255, 80016, PAL_COPY }, /* 178 */
    { 36295, 29512, PAL_COPY }, { 36310, 71552, PAL_COPY }, /* 17A */
    { 36345, 146200, PAL_COPY }, { 36417, 98948, PAL_COPY }, /* 17C */
    { 36466, 140272, PAL_COPY }, { 36535, 94852, PAL_COPY }, /* 17E */
    { 36582, 307216, PAL_COPY }, { 36733, 203196, PAL_COPY }, /* 180 */
    { 36833, 443416, PAL_COPY }, { 37050, 235260, PAL_COPY }, /* 182 */
    { 37165, 341584, PAL_COPY }, { 37332, 236416, PAL_COPY }, /* 184 */
    { 37448, 360976, PAL_COPY }, { 37625, 181068, PAL_COPY }, /* 186 */
    { 37714, 313584, PAL_COPY }, { 37868, 198584, PAL_COPY }, /* 188 */
    { 37965, 44296, PAL_INTERFACE }, { 37987, 29640, PAL_COPY }, /* 18A */
    { 38002, 33168, PAL_FONT }, { 38019, 120, PAL_COPY }, /* 18C */
    { 38020, 13760, PAL_COPY }, { 38027, 12484, PAL_COPY }, /* 18E */
    { 38034, 27040, PAL_COPY }, { 38048, 22700, PAL_COPY }, /* 190 */
    { 38060, 76368, PAL_COPY }, { 38098, 24768, PAL_COPY }, /* 192 */
    { 38111, 123328, PAL_COPY }, { 38172, 14564, PAL_COPY }, /* 194 */
    { 38180, 69456, PAL_COPY }, { 38214, 14372, PAL_COPY }, /* 196 */
    { 38222, 224, PAL_COPY }, { 38223, 22612, PAL_COPY }, /* 198 */
    { 38235, 44296, PAL_INTERFACE }, { 38257, 29640, PAL_COPY }, /* 19A */
    { 38272, 33168, PAL_FONT }, { 38289, 120, PAL_COPY }, /* 19C */
    { 38290, 69456, PAL_COPY }, { 38324, 14372, PAL_COPY }, /* 19E */
    { 38332, 8008, PAL_COPY }, { 38336, 44288, PAL_COPY }, /* 1A0 */
    { 38358, 408, PAL_COPY }, { 38359, 25810, PAL_COPY }, /* 1A2 */
    { 38372, 76368, PAL_COPY }, { 38410, 24768, PAL_COPY }, /* 1A4 */
    { 38423, 224, PAL_COPY }, { 38424, 22612, PAL_COPY }, /* 1A6 */
    { 38436, 44296, PAL_INTERFACE }, { 38458, 29640, PAL_COPY }, /* 1A8 */
    { 38473, 33168, PAL_FONT }, { 38490, 120, PAL_COPY }, /* 1AA */
    { 38491, 408, PAL_COPY }, { 38492, 25810, PAL_COPY }, /* 1AC */
    { 38505, 76368, PAL_COPY }, { 38543, 24768, PAL_COPY }, /* 1AE */
    { 38556, 224, PAL_COPY }, { 38557, 22612, PAL_COPY }, /* 1B0 */
    { 38569, 44296, PAL_INTERFACE }, { 38591, 29640, PAL_COPY }, /* 1B2 */
    { 38606, 33168, PAL_FONT }, { 38623, 120, PAL_COPY }, /* 1B4 */
    { 38624, 76368, PAL_COPY }, { 38662, 24768, PAL_COPY }, /* 1B6 */
    { 38675, 224, PAL_COPY }, { 38676, 22612, PAL_COPY }, /* 1B8 */
    { 38688, 44296, PAL_INTERFACE }, { 38710, 29640, PAL_COPY }, /* 1BA */
    { 38725, 33168, PAL_FONT }, { 38742, 120, PAL_COPY }, /* 1BC */
    { 38743, 178240, PAL_COPY }, { 38831, 169440, PAL_COPY }, /* 1BE */
    { 38914, 168554, PAL_COPY }, { 38997, 173626, PAL_COPY }, /* 1C0 */
    { 39082, 173202, PAL_COPY }, { 39167, 173164, PAL_COPY }, /* 1C2 */
    { 39252, 127196, PAL_COPY }, { 39315, 146298, PAL_COPY }, /* 1C4 */
    { 39387, 139826, PAL_COPY }, { 39456, 87144, PAL_COPY }, /* 1C6 */
    { 39499, 28620, PAL_COPY }, { 39513, 38424, PAL_COPY }, /* 1C8 */
    { 39532, 94488, PAL_COPY }, { 39579, 66664, PAL_COPY }, /* 1CA */
    { 39612, 33920, PAL_COPY }, { 39629, 8008, PAL_COPY }, /* 1CC */
    { 39633, 44288, PAL_COPY }, { 39655, 3760, PAL_COPY }, /* 1CE */
    { 39657, 105316, PAL_COPY }, { 39709, 77384, PAL_COPY }, /* 1D0 */
    { 39747, 27776, PAL_COPY }, { 39761, 2408, PAL_COPY }, /* 1D2 */
    { 39763, 29528, PAL_COPY }, { 39778, 53808, PAL_COPY }, /* 1D4 */
    { 39805, 175692, PAL_COPY }, { 39891, 111568, PAL_COPY }, /* 1D6 */
    { 39946, 201838, PAL_COPY }, { 40045, 55264, PAL_COPY }, /* 1D8 */
    { 40073, 96536, PAL_COPY }, { 40121, 53648, PAL_COPY }, /* 1DA */
    { 40148, 54128, PAL_COPY }, { 40175, 105808, PAL_COPY }, /* 1DC */
    { 40227, 30336, PAL_COPY }, { 40242, 76368, PAL_COPY }, /* 1DE */
    { 40280, 24768, PAL_COPY }, { 40293, 13760, PAL_COPY }, /* 1E0 */
    { 40300, 12484, PAL_COPY }, { 40307, 408, PAL_COPY }, /* 1E2 */
    { 40308, 25810, PAL_COPY }, { 40321, 87528, PAL_COPY }, /* 1E4 */
    { 40364, 21436, PAL_COPY }, { 0, 0, PAL_NONE }, /* 1E6 */
    { 40445, 5656, PAL_COPY }, { 40448, 35732, PAL_COPY }, /* 1E8 */
    { 40466, 34536, PAL_COPY }, { 40483, 22824, PAL_COPY }, /* 1EA */
    { 40495, 2136, PAL_COPY }, { 40497, 9676, PAL_COPY }, /* 1EC */
    { 40502, 2328, PAL_COPY }, { 40504, 2936, PAL_COPY }, /* 1EE */
    { 40506, 69456, PAL_COPY }, { 40540, 14372, PAL_COPY }, /* 1F0 */
    { 40548, 224, PAL_COPY }, { 40549, 22612, PAL_COPY }, /* 1F2 */
    { 40561, 44296, PAL_INTERFACE }, { 40583, 29640, PAL_COPY }, /* 1F4 */
    { 40598, 33168, PAL_FONT }, { 40615, 120, PAL_COPY }, /* 1F6 */
    { 40616, 2136, PAL_COPY }, { 40618, 9676, PAL_COPY }, /* 1F8 */
    { 40623, 34536, PAL_COPY }, { 40640, 22824, PAL_COPY }, /* 1FA */
    { 40652, 2328, PAL_COPY }, { 40654, 2936, PAL_COPY }, /* 1FC */
    { 40656, 69456, PAL_COPY }, { 40690, 14372, PAL_COPY }, /* 1FE */
    { 40698, 224, PAL_COPY }, { 40699, 22612, PAL_COPY }, /* 200 */
    { 40711, 44296, PAL_INTERFACE }, { 40733, 29640, PAL_COPY }, /* 202 */
    { 40748, 33168, PAL_FONT }, { 40765, 120, PAL_COPY }, /* 204 */
    { 40766, 1344, PAL_COPY }, { 40767, 78482, PAL_COPY }, /* 206 */
    { 40806, 42264, PAL_COPY }, { 40827, 34732, PAL_COPY }, /* 208 */
    { 40844, 224, PAL_COPY }, { 40845, 22612, PAL_COPY }, /* 20A */
    { 40857, 44296, PAL_INTERFACE }, { 40879, 29640, PAL_COPY }, /* 20C */
    { 40894, 33168, PAL_FONT }, { 40911, 120, PAL_COPY }, /* 20E */
    { 40912, 42264, PAL_COPY }, { 40933, 34732, PAL_COPY }, /* 210 */
    { 40950, 224, PAL_COPY }, { 40951, 22612, PAL_COPY }, /* 212 */
    { 40963, 44296, PAL_INTERFACE }, { 40985, 29640, PAL_COPY }, /* 214 */
    { 41000, 33168, PAL_FONT }, { 41017, 120, PAL_COPY }, /* 216 */
    { 41018, 65048, PAL_COPY }, { 41050, 57530, PAL_COPY }, /* 218 */
    { 41079, 69720, PAL_COPY }, { 41114, 49900, PAL_COPY }, /* 21A */
    { 41139, 2328, PAL_COPY }, { 41141, 2936, PAL_COPY }, /* 21C */
    { 41143, 69456, PAL_COPY }, { 41177, 14372, PAL_COPY }, /* 21E */
    { 41185, 224, PAL_COPY }, { 41186, 22612, PAL_COPY }, /* 220 */
    { 41198, 44296, PAL_INTERFACE }, { 41220, 29640, PAL_COPY }, /* 222 */
    { 41235, 33168, PAL_FONT }, { 41252, 120, PAL_COPY }, /* 224 */
    { 41253, 25024, PAL_COPY }, { 41266, 54304, PAL_COPY }, /* 226 */
    { 41293, 69720, PAL_COPY }, { 41328, 49900, PAL_COPY }, /* 228 */
    { 41353, 2328, PAL_COPY }, { 41355, 2936, PAL_COPY }, /* 22A */
    { 41357, 69456, PAL_COPY }, { 41391, 14372, PAL_COPY }, /* 22C */
    { 41399, 224, PAL_COPY }, { 41400, 22612, PAL_COPY }, /* 22E */
    { 41412, 44296, PAL_INTERFACE }, { 41434, 29640, PAL_COPY }, /* 230 */
    { 41449, 33168, PAL_FONT }, { 41466, 120, PAL_COPY }, /* 232 */
    { 41467, 4872, PAL_COPY }, { 41470, 110628, PAL_COPY }, /* 234 */
    { 41525, 6184, PAL_COPY }, { 41529, 182384, PAL_COPY }, /* 236 */
    { 41619, 27040, PAL_COPY }, { 41633, 22700, PAL_COPY }, /* 238 */
    { 41645, 2328, PAL_COPY }, { 41647, 2936, PAL_COPY }, /* 23A */
    { 41649, 69456, PAL_COPY }, { 41683, 14372, PAL_COPY }, /* 23C */
    { 41691, 224, PAL_COPY }, { 41692, 22612, PAL_COPY }, /* 23E */
    { 41704, 44296, PAL_INTERFACE }, { 41726, 29640, PAL_COPY }, /* 240 */
    { 41741, 33168, PAL_FONT }, { 41758, 120, PAL_COPY }, /* 242 */
    { 41759, 2432, PAL_COPY }, { 41761, 35006, PAL_COPY }, /* 244 */
    { 41779, 27040, PAL_COPY }, { 41793, 22700, PAL_COPY }, /* 246 */
    { 41805, 2328, PAL_COPY }, { 41807, 2936, PAL_COPY }, /* 248 */
    { 41809, 69456, PAL_COPY }, { 41843, 14372, PAL_COPY }, /* 24A */
    { 41851, 224, PAL_COPY }, { 41852, 22612, PAL_COPY }, /* 24C */
    { 41864, 44296, PAL_INTERFACE }, { 41886, 29640, PAL_COPY }, /* 24E */
    { 41901, 33168, PAL_FONT }, { 41918, 120, PAL_COPY }, /* 250 */
    { 41919, 27040, PAL_COPY }, { 41933, 22700, PAL_COPY }, /* 252 */
    { 41945, 2328, PAL_COPY }, { 41947, 2936, PAL_COPY }, /* 254 */
    { 41949, 69456, PAL_COPY }, { 41983, 14372, PAL_COPY }, /* 256 */
    { 41991, 224, PAL_COPY }, { 41992, 22612, PAL_COPY }, /* 258 */
    { 42004, 44296, PAL_INTERFACE }, { 42026, 29640, PAL_COPY }, /* 25A */
    { 42041, 33168, PAL_FONT }, { 42058, 120, PAL_COPY }, /* 25C */
    { 42059, 128352, PAL_COPY }, { 42122, 56548, PAL_COPY }, /* 25E */
    { 42150, 48032, PAL_COPY }, { 42174, 28580, PAL_COPY }, /* 260 */
    { 42188, 68632, PAL_COPY }, { 42222, 159466, PAL_COPY }, /* 262 */
    { 42300, 169984, PAL_COPY }, { 42383, 233202, PAL_COPY }, /* 264 */
    { 42497, 76616, PAL_COPY }, { 42535, 35544, PAL_COPY }, /* 266 */
    { 42553, 92024, PAL_COPY }, { 42598, 25304, PAL_COPY }, /* 268 */
    { 42611, 35456, PAL_COPY }, { 42629, 4984, PAL_COPY }, /* 26A */
    { 42632, 47488, PAL_COPY }, { 42656, 32448, PAL_COPY }, /* 26C */
    { 42672, 29232, PAL_COPY }, { 42687, 28168, PAL_COPY }, /* 26E */
    { 42701, 17280, PAL_COPY }, { 42710, 38844, PAL_COPY }, /* 270 */
    { 42729, 14608, PAL_COPY }, { 42737, 36268, PAL_COPY }, /* 272 */
    { 42755, 81352, PAL_COPY }, { 42795, 52780, PAL_COPY }, /* 274 */
    { 42821, 93032, PAL_COPY }, { 42867, 101332, PAL_COPY }, /* 276 */
    { 42917, 78136, PAL_COPY }, { 42956, 87784, PAL_COPY }, /* 278 */
    { 42999, 134416, PAL_COPY }, { 43065, 121162, PAL_COPY }, /* 27A */
    { 43125, 97392, PAL_COPY }, { 43173, 85578, PAL_COPY }, /* 27C */
    { 43215, 128064, PAL_COPY }, { 43278, 121162, PAL_COPY }, /* 27E */
    { 43338, 77456, PAL_COPY }, { 43376, 48684, PAL_COPY }, /* 280 */
    { 43400, 81976, PAL_COPY }, { 43441, 89044, PAL_COPY }, /* 282 */
    { 43485, 109544, PAL_COPY }, { 43539, 42748, PAL_COPY }, /* 284 */
    { 43560, 73592, PAL_COPY }, { 43596, 42540, PAL_COPY }, /* 286 */
    { 43617, 39568, PAL_COPY }, { 43637, 77556, PAL_COPY }, /* 288 */
    { 43675, 118560, PAL_COPY }, { 43733, 77616, PAL_COPY }, /* 28A */
    { 43771, 194632, PAL_COPY }, { 43867, 67700, PAL_COPY }, /* 28C */
    { 43901, 161920, PAL_COPY }, { 43981, 63604, PAL_COPY }, /* 28E */
    { 44013, 41672, PAL_COPY }, { 44034, 74776, PAL_COPY }, /* 290 */
    { 44071, 37408, PAL_COPY }, { 44090, 60032, PAL_COPY }, /* 292 */
    { 44120, 107552, PAL_COPY }, { 44173, 49888, PAL_COPY }, /* 294 */
    { 44198, 87392, PAL_COPY }, { 44241, 42472, PAL_COPY }, /* 296 */
    { 44262, 121552, PAL_COPY }, { 44322, 44508, PAL_COPY }, /* 298 */
    { 44344, 86048, PAL_COPY }, { 44387, 48896, PAL_COPY }, /* 29A */
    { 44411, 81184, PAL_COPY }, { 44451, 131008, PAL_COPY }, /* 29C */
    { 44515, 178576, PAL_COPY }, { 44603, 136300, PAL_COPY }, /* 29E */
    { 44670, 88344, PAL_COPY }, { 44714, 72536, PAL_COPY }, /* 2A0 */
    { 44750, 56288, PAL_COPY }, { 44778, 37044, PAL_COPY }, /* 2A2 */
    { 44797, 123216, PAL_COPY }, { 44858, 57312, PAL_COPY }, /* 2A4 */
    { 44887, 69400, PAL_COPY }, { 44921, 37260, PAL_COPY }, /* 2A6 */
    { 44940, 80432, PAL_COPY }, { 44980, 23612, PAL_COPY }, /* 2A8 */
    { 44992, 129856, PAL_COPY }, { 45056, 37534, PAL_COPY }, /* 2AA */
    { 45075, 97912, PAL_COPY }, { 45123, 26612, PAL_COPY }, /* 2AC */
    { 45137, 91152, PAL_COPY }, { 45182, 43784, PAL_COPY }, /* 2AE */
    { 45204, 60808, PAL_COPY }, { 45234, 35212, PAL_COPY }, /* 2B0 */
    { 45252, 42056, PAL_COPY }, { 45273, 25852, PAL_COPY }, /* 2B2 */
    { 45286, 96904, PAL_COPY }, { 45334, 23180, PAL_COPY }, /* 2B4 */
    { 45346, 81472, PAL_COPY }, { 45386, 27420, PAL_COPY }, /* 2B6 */
    { 45400, 35928, PAL_COPY }, { 45418, 47564, PAL_COPY }, /* 2B8 */
    { 45442, 16200, PAL_COPY }, { 45450, 23688, PAL_COPY }, /* 2BA */
    { 45462, 51144, PAL_COPY }, { 45487, 45164, PAL_COPY }, /* 2BC */
    { 45510, 78968, PAL_COPY }, { 45549, 39556, PAL_COPY }, /* 2BE */
    { 45569, 75352, PAL_COPY }, { 45606, 26952, PAL_COPY }, /* 2C0 */
    { 45620, 43672, PAL_COPY }, { 45642, 29212, PAL_COPY }, /* 2C2 */
    { 45657, 49888, PAL_COPY }, { 45682, 62544, PAL_COPY }, /* 2C4 */
    { 45713, 65120, PAL_COPY }, { 45745, 60684, PAL_COPY }, /* 2C6 */
    { 45775, 120664, PAL_COPY }, { 45834, 53436, PAL_COPY }, /* 2C8 */
    { 45861, 110992, PAL_COPY }, { 45916, 35356, PAL_COPY }, /* 2CA */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 2CC */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 2CE */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 2D0 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 2D2 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 2D4 */
    { 0, 0, PAL_NONE }, { 0, 0, PAL_NONE }, /* 2D6 */
    { 0, 0, PAL_NONE }, { 5938, 224, PAL_COPY }, /* 2D8 */
    { 5939, 22612, PAL_COPY }, { 46370, 44296, PAL_INTERFACE }, /* 2DA */
    { 46392, 29640, PAL_COPY }, { 35489, 33168, PAL_FONT }, /* 2DC */
    { 35320, 120, PAL_COPY }, { 46328, 69456, PAL_COPY }, /* 2DE */
    { 46362, 14372, PAL_COPY }, { 46407, 112968, PAL_COPY }, /* 2E0 */
    { 46463, 32580, PAL_COPY }, { 46479, 15352, PAL_COPY }, /* 2E2 */
    { 46487, 32498, PAL_COPY }, { 46503, 10768, PAL_COPY }, /* 2E4 */
    { 46509, 22288, PAL_COPY }, { 46520, 2440, PAL_COPY }, /* 2E6 */
    { 46522, 42066, PAL_COPY }, { 46543, 2720, PAL_COPY }, /* 2E8 */
    { 46545, 74628, PAL_COPY }, { 46582, 3432, PAL_COPY }, /* 2EA */
    { 46584, 63256, PAL_COPY }, { 46615, 4200, PAL_COPY }, /* 2EC */
    { 46618, 67598, PAL_COPY }, { 46652, 1896, PAL_COPY }, /* 2EE */
    { 46653, 52466, PAL_COPY }, { 46679, 2096, PAL_COPY }, /* 2F0 */
    { 46681, 53266, PAL_COPY }, { 46708, 2624, PAL_COPY }, /* 2F2 */
    { 46710, 66900, PAL_COPY }, { 46743, 2832, PAL_COPY }, /* 2F4 */
    { 46745, 58836, PAL_COPY }, { 46774, 123328, PAL_COPY }, /* 2F6 */
    { 46835, 14564, PAL_COPY }, { 46843, 34536, PAL_COPY }, /* 2F8 */
    { 46860, 22824, PAL_COPY }, { 46872, 5656, PAL_COPY }, /* 2FA */
    { 46875, 35732, PAL_COPY }, { 46893, 2136, PAL_COPY }, /* 2FC */
    { 46895, 9676, PAL_COPY }, { 46900, 1344, PAL_COPY }, /* 2FE */
    { 46901, 78482, PAL_COPY }, { 46940, 42264, PAL_COPY }, /* 300 */
    { 46961, 34732, PAL_COPY }, { 46978, 21608, PAL_COPY }, /* 302 */
    { 46989, 2396, PAL_COPY }, { 46991, 65048, PAL_COPY }, /* 304 */
    { 47023, 57530, PAL_COPY }, { 47052, 36192, PAL_COPY }, /* 306 */
    { 47070, 60698, PAL_COPY }, { 47100, 9672, PAL_COPY }, /* 308 */
    { 47105, 73100, PAL_COPY }, { 47141, 4280, PAL_COPY }, /* 30A */
    { 47144, 74948, PAL_COPY }, { 47181, 124488, PAL_COPY }, /* 30C */
    { 47242, 64000, PAL_COPY }, { 47274, 25024, PAL_COPY }, /* 30E */
    { 47287, 54304, PAL_COPY }, { 47314, 69720, PAL_COPY }, /* 310 */
    { 47349, 49900, PAL_COPY }, { 47374, 4872, PAL_COPY }, /* 312 */
    { 47377, 110628, PAL_COPY }, { 47432, 6184, PAL_COPY }, /* 314 */
    { 47436, 182384, PAL_COPY }, { 47526, 2328, PAL_COPY }, /* 316 */
    { 47528, 2936, PAL_COPY }, { 47530, 17808, PAL_COPY }, /* 318 */
    { 47539, 14840, PAL_COPY }, { 47547, 27040, PAL_COPY }, /* 31A */
    { 47561, 22700, PAL_COPY }, { 47573, 2432, PAL_COPY }, /* 31C */
    { 47575, 35006, PAL_COPY }, { 47593, 3232, PAL_COPY }, /* 31E */
    { 47595, 138274, PAL_COPY }, { 47663, 4712, PAL_COPY }, /* 320 */
    { 47666, 147580, PAL_COPY }, { 47739, 3760, PAL_COPY }, /* 322 */
    { 47741, 187532, PAL_COPY }, { 47833, 5136, PAL_COPY }, /* 324 */
    { 47836, 155696, PAL_COPY }, { 47913, 4992, PAL_COPY }, /* 326 */
    { 47916, 118960, PAL_COPY }, { 47975, 5904, PAL_COPY }, /* 328 */
    { 47978, 172204, PAL_COPY }, { 48063, 3616, PAL_COPY }, /* 32A */
    { 48065, 153444, PAL_COPY }, { 48140, 3968, PAL_COPY }, /* 32C */
    { 48142, 181060, PAL_COPY }, { 48231, 3960, PAL_COPY }, /* 32E */
    { 48233, 69814, PAL_COPY }, { 48268, 4240, PAL_COPY }, /* 330 */
    { 48271, 72470, PAL_COPY }, { 48307, 5320, PAL_COPY }, /* 332 */
    { 48310, 69596, PAL_COPY }, { 48345, 3600, PAL_COPY }, /* 334 */
    { 48347, 73482, PAL_COPY }, { 48383, 7064, PAL_COPY }, /* 336 */
    { 48387, 78506, PAL_COPY }, { 48426, 7976, PAL_COPY }, /* 338 */
    { 48430, 77802, PAL_COPY }, { 48469, 5688, PAL_COPY }, /* 33A */
    { 48472, 77776, PAL_COPY }, { 48510, 6040, PAL_COPY }, /* 33C */
    { 48513, 88398, PAL_COPY }, { 48557, 5320, PAL_COPY }, /* 33E */
    { 48560, 129982, PAL_COPY }, { 48624, 4328, PAL_COPY }, /* 340 */
    { 48627, 133676, PAL_COPY }, { 48693, 3416, PAL_COPY }, /* 342 */
    { 48695, 138066, PAL_COPY }, { 48763, 4512, PAL_COPY }, /* 344 */
    { 48766, 130034, PAL_COPY }, { 48830, 4608, PAL_COPY }, /* 346 */
    { 48833, 135562, PAL_COPY }, { 48900, 6088, PAL_COPY }, /* 348 */
    { 48903, 152490, PAL_COPY }, { 48978, 3800, PAL_COPY }, /* 34A */
    { 48980, 143974, PAL_COPY }, { 49051, 4720, PAL_COPY }, /* 34C */
    { 49054, 138018, PAL_COPY }, { 49122, 10880, PAL_COPY }, /* 34E */
    { 49128, 153230, PAL_COPY }, { 49203, 11648, PAL_COPY }, /* 350 */
    { 49209, 182316, PAL_COPY }, { 49299, 4728, PAL_COPY }, /* 352 */
    { 49302, 157428, PAL_COPY }, { 49379, 5008, PAL_COPY }, /* 354 */
    { 49382, 158188, PAL_COPY }, { 49460, 8840, PAL_COPY }, /* 356 */
    { 49465, 200028, PAL_COPY }, { 49563, 9224, PAL_COPY }, /* 358 */
    { 49568, 186466, PAL_COPY }, { 49660, 7920, PAL_COPY }, /* 35A */
    { 49664, 116884, PAL_COPY }, { 49722, 8496, PAL_COPY }, /* 35C */
    { 49727, 105044, PAL_COPY }, { 49779, 12960, PAL_COPY }, /* 35E */
    { 49786, 108146, PAL_COPY }, { 49839, 13952, PAL_COPY }, /* 360 */
    { 49846, 131994, PAL_COPY }, { 49911, 13240, PAL_COPY }, /* 362 */
    { 49918, 107604, PAL_COPY }, { 49971, 12600, PAL_COPY }, /* 364 */
    { 49978, 91838, PAL_COPY }, { 50023, 14720, PAL_COPY }, /* 366 */
    { 50031, 133156, PAL_COPY }, { 50097, 12432, PAL_COPY }, /* 368 */
    { 50104, 112518, PAL_COPY }, { 50159, 14632, PAL_COPY }, /* 36A */
    { 50167, 107576, PAL_COPY }, { 50220, 13352, PAL_COPY }, /* 36C */
    { 50227, 114442, PAL_COPY }, { 50283, 1888, PAL_COPY }, /* 36E */
    { 50284, 64222, PAL_COPY }, { 50316, 3248, PAL_COPY }, /* 370 */
    { 50318, 61050, PAL_COPY }, { 50348, 2168, PAL_COPY }, /* 372 */
    { 50350, 59650, PAL_COPY }, { 50380, 1528, PAL_COPY }, /* 374 */
    { 50381, 72854, PAL_COPY }, { 50417, 3448, PAL_COPY }, /* 376 */
    { 50419, 66080, PAL_COPY }, { 50452, 1912, PAL_COPY }, /* 378 */
    { 50453, 69418, PAL_COPY }, { 50487, 2168, PAL_COPY }, /* 37A */
    { 50489, 72106, PAL_COPY }, { 50525, 2080, PAL_COPY }, /* 37C */
    { 50527, 62648, PAL_COPY }, { 50558, 3432, PAL_COPY }, /* 37E */
    { 50560, 60780, PAL_COPY }, { 50590, 3632, PAL_COPY }, /* 380 */
    { 50592, 67776, PAL_COPY }, { 50626, 2072, PAL_COPY }, /* 382 */
    { 50628, 70844, PAL_COPY }, { 50663, 2352, PAL_COPY }, /* 384 */
    { 50665, 65024, PAL_COPY }, { 50697, 1712, PAL_COPY }, /* 386 */
    { 50698, 79048, PAL_COPY }, { 50737, 2096, PAL_COPY }, /* 388 */
    { 50739, 78548, PAL_COPY }, { 50778, 2352, PAL_COPY }, /* 38A */
    { 50780, 70190, PAL_COPY }, { 50815, 2264, PAL_COPY }, /* 38C */
    { 50817, 125312, PAL_COPY }, { 50879, 7008, PAL_COPY }, /* 38E */
    { 50883, 122400, PAL_COPY }, { 50943, 4864, PAL_COPY }, /* 390 */
    { 50946, 151656, PAL_COPY }, { 51021, 6616, PAL_COPY }, /* 392 */
    { 51025, 145766, PAL_COPY }, { 51097, 5144, PAL_COPY }, /* 394 */
    { 51100, 126776, PAL_COPY }, { 51162, 6864, PAL_COPY }, /* 396 */
    { 51166, 133386, PAL_COPY }, { 51232, 6080, PAL_COPY }, /* 398 */
    { 51235, 179382, PAL_COPY }, { 51323, 4840, PAL_COPY }, /* 39A */
    { 51326, 112800, PAL_COPY }, { 51382, 5112, PAL_COPY }, /* 39C */
    { 51385, 113896, PAL_COPY }, { 51441, 2440, PAL_COPY }, /* 39E */
    { 51443, 94400, PAL_COPY }, { 51490, 3432, PAL_COPY }, /* 3A0 */
    { 51492, 74482, PAL_COPY }, { 51529, 3216, PAL_COPY }, /* 3A2 */
    { 51531, 66874, PAL_COPY }, { 51564, 2720, PAL_COPY }, /* 3A4 */
    { 51566, 106552, PAL_COPY }, { 51619, 4200, PAL_COPY }, /* 3A6 */
    { 51622, 99828, PAL_COPY }, { 51671, 4168, PAL_COPY }, /* 3A8 */
    { 51674, 100736, PAL_COPY }, { 51724, 2992, PAL_COPY }, /* 3AA */
    { 51726, 89428, PAL_COPY }, { 51770, 3400, PAL_COPY }, /* 3AC */
    { 51772, 75240, PAL_COPY }, { 51809, 2992, PAL_COPY }, /* 3AE */
    { 51811, 151656, PAL_COPY }, { 51886, 3800, PAL_COPY }, /* 3B0 */
    { 51888, 122400, PAL_COPY }, { 51948, 3624, PAL_COPY }, /* 3B2 */
    { 51950, 145766, PAL_COPY }, { 52022, 3272, PAL_COPY }, /* 3B4 */
    { 52024, 126776, PAL_COPY }, { 52086, 4568, PAL_COPY }, /* 3B6 */
    { 52089, 133386, PAL_COPY }, { 52155, 4536, PAL_COPY }, /* 3B8 */
    { 52158, 179382, PAL_COPY }, { 52246, 3360, PAL_COPY }, /* 3BA */
    { 52248, 112800, PAL_COPY }, { 52304, 3584, PAL_COPY }, /* 3BC */
    { 52306, 113764, PAL_COPY }, { 52362, 3560, PAL_COPY }, /* 3BE */
    { 52364, 76540, PAL_COPY }, { 52402, 3840, PAL_COPY }, /* 3C0 */
    { 52404, 101494, PAL_COPY }, { 52454, 4000, PAL_COPY }, /* 3C2 */
    { 52456, 119042, PAL_COPY }, { 52515, 4768, PAL_COPY }, /* 3C4 */
    { 52518, 115080, PAL_COPY }, { 52575, 3216, PAL_COPY }, /* 3C6 */
    { 52577, 65164, PAL_COPY }, { 52609, 4168, PAL_COPY }, /* 3C8 */
    { 52612, 108604, PAL_COPY }, { 52666, 2624, PAL_COPY }, /* 3CA */
    { 52668, 108386, PAL_COPY }, { 52721, 3400, PAL_COPY }, /* 3CC */
    { 52723, 110770, PAL_COPY }, { 52778, 3432, PAL_COPY }, /* 3CE */
    { 52780, 211402, PAL_COPY }, { 52884, 2440, PAL_COPY }, /* 3D0 */
    { 52886, 227114, PAL_COPY }, { 52997, 2720, PAL_COPY }, /* 3D2 */
    { 52999, 247650, PAL_COPY }, { 53120, 4200, PAL_COPY }, /* 3D4 */
    { 53123, 240802, PAL_COPY }, { 53241, 2080, PAL_COPY }, /* 3D6 */
    { 53243, 206126, PAL_COPY }, { 53344, 2280, PAL_COPY }, /* 3D8 */
    { 53346, 235046, PAL_COPY }, { 53461, 4112, PAL_COPY }, /* 3DA */
    { 53464, 215678, PAL_COPY }, { 53570, 4688, PAL_COPY }, /* 3DC */
    { 53573, 228390, PAL_COPY }, { 0, 0, PAL_NONE }, /* 3DE */
};

/* the USA font's glyphs, each the European font's picture of the same letter: the rest of the European ones follow */
const short PalFontOrder[PAL_FONT_GLYPHS] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 16, 29, 30, 31, 32, 33,
    34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68,
    69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 107,
    108, 109, 110, 111, 112, 113, 114, 115, 117, 116, 118, 119,
};

/* the USA interface's pictures, each the European interface's: -1 the USA's player tags, which it hasn't (a clear picture this size) */
const short PalInterfaceOrder[PAL_INTERFACE_PICTURES] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
    -1, -1, -1, -1, 34, 35, 36, 37, 38, 39, 40, 41,
};
const unsigned short PalTagSize[2] = { 8, 16 };

/* the main menu's pictures (082) in the USA's order, each the European's: the rest of the European ones follow (archive.c) */
const short PalPicturesOrder[PAL_PICTURES_COUNT] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
    34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65,
    66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97,
    98, 99, 100, 101, 102, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 129, 130, 136, 137, 143,
    144, 145,
};
/* and each one's frames where they aren't the European's (0: as they are) */
const signed char PalPicturesFrames[PAL_PICTURES_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 2, 0, 2, 0, 0, 0, 0,
};
/* and for one with a frame for each language, the European English one's picture (-1: none), the others following it */
const short PalPicturesLanguage[PAL_PICTURES_COUNT] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, 103, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 124, -1, 131, -1, 138, -1, -1, -1, -1,
};

/* the European mode text's load address, and each language's roots in its files: each game mode's pause and rules menus (modetext.c) */
const unsigned PalModeTextBase = 0x800AECB0u;
/* the model banks the European mode text's records name that the USA's numbers otherwise: European, USA */
const short PalModeTextModels[][2] = {
    { 61, 55 },
    { 62, 56 },
    { 85, 79 },
    { 89, 83 },
    { 98, 92 },
    { 128, 122 },
    { 136, 130 },
    { 176, 170 },
    { 202, 196 },
    { 207, 202 },
};
const int PalModeTextModelCount = 10;
const unsigned short PalModeTextRoots[PAL_LANGUAGES][PAL_MODES] = {
    { 0x3028, 0x3100, 0x31D8, 0x32B0, 0x64C, 0x2434, 0x2224, 0x2384, 0x22D4, 0x247C, 0x2AF0, 0x2BA0, 0x2C64, 0x2D28, 0x1B40, 0x1BF0, 0x1CA0, 0x1D3C, 0x1F60, 0x1EB0, 0x2010, 0x20D0, 0x2118, 0x1C3C, 0x1D00, 0x1E88, 0x1DC4, 0x1400, 0x11A4, 0x13D8, 0x1174, 0x44C, 0x3308, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 },
    { 0x31F8, 0x32D0, 0x33A8, 0x3480, 0x69C, 0x2580, 0x2370, 0x24D0, 0x2420, 0x25C8, 0x2D44, 0x2E08, 0x2ECC, 0x2F90, 0x1FD4, 0x2098, 0x215C, 0x220C, 0x204C, 0x1F9C, 0x20FC, 0x21B8, 0x2200, 0x1DE8, 0x1EAC, 0x2034, 0x1F70, 0x1468, 0x11E4, 0x14B0, 0x1254, 0x478, 0x34D8, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 },
    { 0x30A0, 0x3178, 0x3250, 0x3328, 0x66C, 0x250C, 0x22FC, 0x245C, 0x23AC, 0x2554, 0x2BC4, 0x2C74, 0x2D38, 0x2DFC, 0x1D90, 0x1E40, 0x1EF0, 0x1F8C, 0x20CC, 0x201C, 0x217C, 0x223C, 0x2284, 0x1D58, 0x1E1C, 0x1FA4, 0x1EE0, 0x1448, 0x1204, 0x1414, 0x11FC, 0x460, 0x3380, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 },
    { 0x307C, 0x3154, 0x322C, 0x3304, 0x684, 0x24A4, 0x2294, 0x23F4, 0x2344, 0x24EC, 0x2BF8, 0x2CBC, 0x2D80, 0x2E44, 0x1E94, 0x1F44, 0x1FF4, 0x2090, 0x21AC, 0x20FC, 0x2248, 0x2308, 0x234C, 0x1D04, 0x1DC8, 0x1F50, 0x1E8C, 0x1420, 0x11C8, 0x1408, 0x11BC, 0x46C, 0x335C, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 },
    { 0x3030, 0x3108, 0x31E0, 0x32CC, 0x654, 0x2428, 0x2218, 0x2378, 0x22C8, 0x2470, 0x2BD4, 0x2C98, 0x2D5C, 0x2E20, 0x1DF0, 0x1EA0, 0x1F50, 0x1FEC, 0x2050, 0x1FA0, 0x2100, 0x21C0, 0x2208, 0x1C48, 0x1D0C, 0x1E94, 0x1DD0, 0x1408, 0x11B0, 0x13DC, 0x11A8, 0x450, 0x3324, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 },
};

/* the USA files with a version for each language: the French's, German's, Italian's and Spanish's place and size (the English is PalFiles') */
const PalLanguageFile PalLanguageFiles[] = {
    { 141, PAL_TEXT, { { 7312, 9720 }, { 7267, 9604 }, { 7221, 9500 }, { 7175, 9376 } } }, /* 08D */
    { 142, PAL_TEXT, { { 7317, 5272 }, { 7272, 5240 }, { 7226, 5200 }, { 7180, 5176 } } }, /* 08E */
    { 143, PAL_TEXT, { { 7320, 8292 }, { 7275, 8148 }, { 7229, 8064 }, { 7183, 7876 } } }, /* 08F */
    { 144, PAL_TEXT, { { 7325, 8752 }, { 7279, 8884 }, { 7233, 9084 }, { 7187, 8760 } } }, /* 090 */
    { 145, PAL_TEXT, { { 7330, 12224 }, { 7284, 11820 }, { 7238, 11892 }, { 7192, 11856 } } }, /* 091 */
    { 146, PAL_TEXT, { { 7336, 1740 }, { 7290, 1692 }, { 7244, 1716 }, { 7198, 1668 } } }, /* 092 */
    { 147, PAL_TEXT, { { 7337, 1192 }, { 7291, 1168 }, { 7245, 1180 }, { 7199, 1152 } } }, /* 093 */
    { 148, PAL_TEXT, { { 7338, 4628 }, { 7292, 4660 }, { 7246, 4600 }, { 7200, 4576 } } }, /* 094 */
    { 149, PAL_TEXT, { { 7341, 4740 }, { 7295, 4652 }, { 7249, 4588 }, { 7203, 4568 } } }, /* 095 */
    { 150, PAL_TEXT, { { 7344, 5344 }, { 7298, 5188 }, { 7252, 5176 }, { 7206, 5132 } } }, /* 096 */
    { 151, PAL_TEXT, { { 7347, 13576 }, { 7301, 13232 }, { 7255, 13196 }, { 7209, 13140 } } }, /* 097 */
    { 152, PAL_TEXT, { { 7354, 8764 }, { 7308, 8124 }, { 7262, 8384 }, { 7216, 8220 } } }, /* 098 */
    { 245, PAL_SOUND, { { 18018, 128640 }, { 15325, 128640 }, { 12632, 128640 }, { 9939, 128640 } } }, /* 0F5 */
    { 246, PAL_SOUND, { { 18081, 128640 }, { 15388, 128640 }, { 12695, 128640 }, { 10002, 128640 } } }, /* 0F6 */
    { 247, PAL_SOUND, { { 18144, 128640 }, { 15451, 128640 }, { 12758, 128640 }, { 10065, 128640 } } }, /* 0F7 */
    { 248, PAL_SOUND, { { 18207, 128640 }, { 15514, 128640 }, { 12821, 128640 }, { 10128, 128640 } } }, /* 0F8 */
    { 249, PAL_SOUND, { { 18270, 128640 }, { 15577, 128640 }, { 12884, 128640 }, { 10191, 128640 } } }, /* 0F9 */
    { 250, PAL_SOUND, { { 18333, 128640 }, { 15640, 128640 }, { 12947, 128640 }, { 10254, 128640 } } }, /* 0FA */
    { 251, PAL_SOUND, { { 18396, 128640 }, { 15703, 128640 }, { 13010, 128640 }, { 10317, 128640 } } }, /* 0FB */
    { 252, PAL_SOUND, { { 18459, 128640 }, { 15766, 128640 }, { 13073, 128640 }, { 10380, 128640 } } }, /* 0FC */
    { 253, PAL_SOUND, { { 18522, 128640 }, { 15829, 128640 }, { 13136, 128640 }, { 10443, 128640 } } }, /* 0FD */
    { 254, PAL_SOUND, { { 18585, 128640 }, { 15892, 128640 }, { 13199, 128640 }, { 10506, 128640 } } }, /* 0FE */
    { 255, PAL_SOUND, { { 18648, 128640 }, { 15955, 128640 }, { 13262, 128640 }, { 10569, 128640 } } }, /* 0FF */
    { 256, PAL_SOUND, { { 18711, 254640 }, { 16018, 254640 }, { 13325, 254640 }, { 10632, 254640 } } }, /* 100 */
    { 257, PAL_SOUND, { { 18836, 254640 }, { 16143, 254640 }, { 13450, 254640 }, { 10757, 254640 } } }, /* 101 */
    { 258, PAL_SOUND, { { 18961, 254640 }, { 16268, 254640 }, { 13575, 254640 }, { 10882, 254640 } } }, /* 102 */
    { 259, PAL_SOUND, { { 19086, 254640 }, { 16393, 254640 }, { 13700, 254640 }, { 11007, 254640 } } }, /* 103 */
    { 260, PAL_SOUND, { { 19211, 254640 }, { 16518, 254640 }, { 13825, 254640 }, { 11132, 254640 } } }, /* 104 */
    { 261, PAL_SOUND, { { 19336, 254640 }, { 16643, 254640 }, { 13950, 254640 }, { 11257, 254640 } } }, /* 105 */
    { 262, PAL_SOUND, { { 19461, 254640 }, { 16768, 254640 }, { 14075, 254640 }, { 11382, 254640 } } }, /* 106 */
    { 263, PAL_SOUND, { { 19586, 254640 }, { 16893, 254640 }, { 14200, 254640 }, { 11507, 254640 } } }, /* 107 */
    { 264, PAL_SOUND, { { 19711, 254640 }, { 17018, 254640 }, { 14325, 254640 }, { 11632, 254640 } } }, /* 108 */
    { 265, PAL_SOUND, { { 19836, 254640 }, { 17143, 254640 }, { 14450, 254640 }, { 11757, 254640 } } }, /* 109 */
    { 266, PAL_SOUND, { { 19961, 254640 }, { 17268, 254640 }, { 14575, 254640 }, { 11882, 254640 } } }, /* 10A */
    { 267, PAL_SOUND, { { 20086, 254640 }, { 17393, 254640 }, { 14700, 254640 }, { 12007, 254640 } } }, /* 10B */
    { 268, PAL_SOUND, { { 20211, 254640 }, { 17518, 254640 }, { 14825, 254640 }, { 12132, 254640 } } }, /* 10C */
    { 269, PAL_SOUND, { { 20336, 254640 }, { 17643, 254640 }, { 14950, 254640 }, { 12257, 254640 } } }, /* 10D */
    { 270, PAL_SOUND, { { 20461, 254640 }, { 17768, 254640 }, { 15075, 254640 }, { 12382, 254640 } } }, /* 10E */
    { 271, PAL_SOUND, { { 20586, 254640 }, { 17893, 254640 }, { 15200, 254640 }, { 12507, 254640 } } }, /* 10F */
    { 182, PAL_SOUND, { { 29305, 21750 }, { 27348, 21750 }, { 25374, 21734 }, { 23404, 21750 } } }, /* 0B6 */
    { 183, PAL_SOUND, { { 29316, 22454 }, { 27359, 22454 }, { 25385, 22358 }, { 23415, 22454 } } }, /* 0B7 */
    { 184, PAL_SOUND, { { 29327, 22438 }, { 27370, 22438 }, { 25396, 22438 }, { 23426, 22438 } } }, /* 0B8 */
    { 185, PAL_SOUND, { { 29338, 22486 }, { 27381, 22486 }, { 25407, 22486 }, { 23437, 22470 } } }, /* 0B9 */
    { 186, PAL_SOUND, { { 29349, 22566 }, { 27392, 22566 }, { 25418, 22566 }, { 23448, 22566 } } }, /* 0BA */
    { 187, PAL_SOUND, { { 29361, 19702 }, { 27404, 19686 }, { 25430, 19702 }, { 23460, 19702 } } }, /* 0BB */
    { 188, PAL_SOUND, { { 29371, 22598 }, { 27414, 22566 }, { 25440, 22054 }, { 23470, 22086 } } }, /* 0BC */
    { 189, PAL_SOUND, { { 29383, 20230 }, { 27426, 19782 }, { 25451, 19910 }, { 23481, 20070 } } }, /* 0BD */
    { 190, PAL_SOUND, { { 29393, 26982 }, { 27436, 26982 }, { 25461, 26966 }, { 23491, 26982 } } }, /* 0BE */
    { 191, PAL_SOUND, { { 29407, 26184 }, { 27450, 26184 }, { 25475, 26088 }, { 23505, 26184 } } }, /* 0BF */
    { 192, PAL_SOUND, { { 29420, 24664 }, { 27463, 24664 }, { 25488, 24664 }, { 23518, 24664 } } }, /* 0C0 */
    { 193, PAL_SOUND, { { 29433, 22486 }, { 27476, 22486 }, { 25501, 22486 }, { 23531, 22470 } } }, /* 0C1 */
    { 194, PAL_SOUND, { { 29444, 24504 }, { 27487, 24504 }, { 25512, 24504 }, { 23542, 24504 } } }, /* 0C2 */
    { 195, PAL_SOUND, { { 29456, 19702 }, { 27499, 19686 }, { 25524, 19702 }, { 23554, 19702 } } }, /* 0C3 */
    { 196, PAL_SOUND, { { 29466, 25832 }, { 27509, 25800 }, { 25534, 25288 }, { 23564, 25320 } } }, /* 0C4 */
    { 197, PAL_SOUND, { { 29479, 20230 }, { 27522, 19782 }, { 25547, 19910 }, { 23577, 20070 } } }, /* 0C5 */
    { 198, PAL_SOUND, { { 29489, 40064 }, { 27532, 40064 }, { 25557, 40048 }, { 23587, 40064 } } }, /* 0C6 */
    { 199, PAL_SOUND, { { 29509, 36946 }, { 27552, 36946 }, { 25577, 36850 }, { 23607, 36946 } } }, /* 0C7 */
    { 200, PAL_SOUND, { { 29528, 37232 }, { 27571, 37232 }, { 25596, 37232 }, { 23626, 37232 } } }, /* 0C8 */
    { 201, PAL_SOUND, { { 29547, 39888 }, { 27590, 39888 }, { 25615, 39888 }, { 23645, 39872 } } }, /* 0C9 */
    { 202, PAL_SOUND, { { 29567, 39490 }, { 27610, 39490 }, { 25635, 39490 }, { 23665, 39490 } } }, /* 0CA */
    { 203, PAL_SOUND, { { 29587, 36178 }, { 27630, 36162 }, { 25655, 36178 }, { 23685, 36178 } } }, /* 0CB */
    { 204, PAL_SOUND, { { 29605, 37634 }, { 27648, 37602 }, { 25673, 37090 }, { 23703, 37122 } } }, /* 0CC */
    { 205, PAL_SOUND, { { 29624, 36416 }, { 27667, 35968 }, { 25692, 36096 }, { 23722, 36256 } } }, /* 0CD */
    { 206, PAL_SOUND, { { 29642, 39062 }, { 27685, 39062 }, { 25710, 39046 }, { 23740, 39062 } } }, /* 0CE */
    { 207, PAL_SOUND, { { 29662, 38728 }, { 27705, 38728 }, { 25730, 38632 }, { 23760, 38728 } } }, /* 0CF */
    { 208, PAL_SOUND, { { 29681, 38294 }, { 27724, 38294 }, { 25749, 38294 }, { 23779, 38294 } } }, /* 0D0 */
    { 209, PAL_SOUND, { { 29700, 35510 }, { 27743, 35510 }, { 25768, 35510 }, { 23798, 35494 } } }, /* 0D1 */
    { 210, PAL_SOUND, { { 29718, 40312 }, { 27761, 40312 }, { 25786, 40312 }, { 23816, 40312 } } }, /* 0D2 */
    { 211, PAL_SOUND, { { 29738, 33702 }, { 27781, 33686 }, { 25806, 33702 }, { 23836, 33702 } } }, /* 0D3 */
    { 212, PAL_SOUND, { { 29755, 39864 }, { 27798, 39832 }, { 25823, 39320 }, { 23853, 39352 } } }, /* 0D4 */
    { 213, PAL_SOUND, { { 29775, 34966 }, { 27818, 34518 }, { 25843, 34646 }, { 23873, 34806 } } }, /* 0D5 */
    { 214, PAL_SOUND, { { 29793, 137040 }, { 27835, 137040 }, { 25860, 137040 }, { 23891, 137040 } } }, /* 0D6 */
    { 215, PAL_SOUND, { { 29860, 143056 }, { 27902, 143056 }, { 25927, 143056 }, { 23958, 143056 } } }, /* 0D7 */
    { 216, PAL_SOUND, { { 29930, 162240 }, { 27972, 162240 }, { 25997, 162240 }, { 24028, 162240 } } }, /* 0D8 */
    { 217, PAL_SOUND, { { 30010, 177920 }, { 28052, 177920 }, { 26077, 177920 }, { 24108, 177920 } } }, /* 0D9 */
    { 218, PAL_SOUND, { { 30097, 188368 }, { 28139, 188368 }, { 26164, 188368 }, { 24195, 188368 } } }, /* 0DA */
    { 219, PAL_SOUND, { { 30189, 170640 }, { 28231, 170640 }, { 26256, 170640 }, { 24287, 170640 } } }, /* 0DB */
    { 220, PAL_SOUND, { { 30273, 162240 }, { 28315, 162240 }, { 26340, 162240 }, { 24371, 162240 } } }, /* 0DC */
    { 221, PAL_SOUND, { { 30353, 177920 }, { 28395, 177920 }, { 26420, 177920 }, { 24451, 177920 } } }, /* 0DD */
    { 222, PAL_SOUND, { { 30440, 237952 }, { 28482, 237952 }, { 26507, 237952 }, { 24538, 237952 } } }, /* 0DE */
    { 223, PAL_SOUND, { { 30557, 149344 }, { 28599, 149344 }, { 26624, 149344 }, { 24655, 149344 } } }, /* 0DF */
    { 224, PAL_SOUND, { { 30630, 186240 }, { 28672, 186240 }, { 26697, 186240 }, { 24728, 186240 } } }, /* 0E0 */
    { 225, PAL_SOUND, { { 30721, 186240 }, { 28763, 186240 }, { 26788, 186240 }, { 24819, 186240 } } }, /* 0E1 */
    { 273, PAL_SOUND, { { 30880, 165960 }, { 28922, 157288 }, { 26947, 166680 }, { 24978, 164456 } } }, /* 111 */
    { 274, PAL_SOUND, { { 30962, 277702 }, { 28999, 267942 }, { 27029, 278678 }, { 25059, 275862 } } }, /* 112 */
    { 275, PAL_SOUND, { { 31098, 200242 }, { 29130, 190482 }, { 27166, 201218 }, { 25194, 198402 } } }, /* 113 */
    { 277, PAL_SOUND, { { 31201, 79518 }, { 29229, 77710 }, { 27270, 78382 }, { 25296, 78158 } } }, /* 115 */
    { 278, PAL_SOUND, { { 31240, 80820 }, { 29267, 77380 }, { 27309, 78724 }, { 25335, 78436 } } }, /* 116 */
    { 312, PAL_WORDS, { { 35264, 44296 }, { 35209, 44296 }, { 35159, 44296 }, { 35106, 44296 } } }, /* 138 */
    { 311, PAL_MODEL, { { 35250, 26732 }, { 35198, 20712 }, { 35146, 26372 }, { 35093, 24640 } } }, /* 137 */
    { 313, PAL_MODEL, { { 35286, 34728 }, { 35231, 35012 }, { 35181, 31536 }, { 35128, 33056 } } }, /* 139 */
};
const int PalLanguageFileCount = 91;

/* the font's letters past the USA's (its accented ones): page, code (Latin-1, as the European text has them), glyph in the made font */
const PalGlyph PalGlyphs[] = {
    { 0, 0xA1, 0, 113 },
    { 0, 0xBF, 0, 114 },
    { 0, 0xC7, 0, 121 },
    { 0, 0xC4, 4, 122 },
    { 0, 0xDC, 4, 123 },
    { 0, 0xC1, 4, 124 },
    { 0, 0xC9, 4, 125 },
    { 0, 0xCD, 4, 126 },
    { 0, 0xD3, 4, 127 },
    { 0, 0xDA, 4, 128 },
    { 0, 0xD1, 4, 129 },
    { 0, 0xC0, 4, 130 },
    { 0, 0xC8, 4, 131 },
    { 0, 0xCC, 4, 132 },
    { 0, 0xD2, 4, 133 },
    { 0, 0xD9, 4, 134 },
    { 0, 0xD6, 4, 135 },
    { 0, 0xE7, 0, 121 },
    { 0, 0xE4, 4, 122 },
    { 0, 0xE1, 4, 124 },
    { 0, 0xE9, 4, 125 },
    { 0, 0xED, 4, 126 },
    { 0, 0xF3, 4, 127 },
    { 0, 0xFA, 4, 128 },
    { 0, 0xF1, 4, 129 },
    { 0, 0xE0, 4, 130 },
    { 0, 0xF2, 4, 133 },
    { 0, 0xEC, 4, 132 },
    { 0, 0xE8, 4, 131 },
    { 0, 0xF9, 4, 134 },
    { 0, 0xF6, 4, 135 },
    { 1, 0xBF, 0, 111 },
    { 1, 0xA1, 0, 112 },
    { 1, 0xC4, 4, 136 },
    { 1, 0xDC, 4, 137 },
    { 1, 0xC1, 4, 138 },
    { 1, 0xC9, 4, 139 },
    { 1, 0xCD, 4, 140 },
    { 1, 0xD3, 4, 141 },
    { 1, 0xDA, 4, 142 },
    { 1, 0xD1, 4, 143 },
    { 1, 0xCB, 4, 151 },
    { 1, 0xEB, 4, 151 },
    { 1, 0xD6, 4, 149 },
    { 1, 0xF6, 4, 149 },
    { 1, 0xC7, 4, 150 },
    { 1, 0xE7, 4, 150 },
    { 1, 0xC0, 4, 144 },
    { 1, 0xC8, 4, 145 },
    { 1, 0xCC, 4, 146 },
    { 1, 0xD2, 4, 147 },
    { 1, 0xD9, 4, 148 },
    { 1, 0xE4, 4, 136 },
    { 1, 0xE1, 4, 138 },
    { 1, 0xE9, 4, 139 },
    { 1, 0xED, 4, 140 },
    { 1, 0xF3, 4, 141 },
    { 1, 0xFA, 4, 142 },
    { 1, 0xF1, 4, 143 },
    { 1, 0xE0, 4, 144 },
    { 1, 0xE8, 4, 145 },
    { 1, 0xEC, 4, 146 },
    { 1, 0xF2, 4, 147 },
    { 1, 0xF9, 4, 148 },
};
const int PalGlyphCount = 64;

/* the game's words: where each English string and its French, German, Italian and Spanish are in the European code: the sector and size
   in the European CRASHBSH.DAT of its engine or overlay, or -1 and its size for its program file, then the five offsets in it
   (paldata.c copies them from the player's disc) */
const PalString PalStrings[] = {
    { -1, 438272, { 250152, 250824, 251368, 252052, 252692 }, -1, 0 }, /* CONTINUE */
    { -1, 438272, { 250164, 250836, 251376, 252064, 252704 }, -1, 0 }, /* SHOW RULES */
    { -1, 438272, { 250176, 250176, 251388, 252080, 252716 }, -1, 0 }, /* OPTIONS */
    { -1, 438272, { 250184, 250852, 251400, 252088, 252728 }, -1, 0 }, /* CHANGE ARENA */
    { -1, 438272, { 250200, 250868, 251416, 252104, 252744 }, -1, 0 }, /* CHANGE ARENA? */
    { -1, 438272, { 250216, 250888, 251432, 252128, 252760 }, -1, 0 }, /* QUIT GAME */
    { -1, 438272, { 250228, 250908, 251448, 252144, 252776 }, -1, 0 }, /* EXIT ARENA */
    { -1, 438272, { 250240, 250924, 251464, 252160, 252788 }, -1, 0 }, /* EXIT ARENA? */
    { -1, 438272, { 250252, 250944, 251484, 252192, 252804 }, -1, 0 }, /* RETURN TO WARP ROOM */
    { -1, 438272, { 250272, 250952, 251508, 252208, 252828 }, -1, 0 }, /* RETURN TO WARP ROOM? */
    { -1, 438272, { 250296, 250964, 251532, 252248, 252852 }, -1, 0 }, /* REPLAY THIS ARENA */
    { -1, 438272, { 250316, 250316, 250316, 250316, 250316 }, -1, 0 }, /* CHEAT MENU */
    { -1, 438272, { 250328, 250984, 251552, 252272, 252872 }, -1, 0 }, /* QUIT GAME? */
    { -1, 438272, { 250340, 251004, 251568, 252288, 252892 }, -1, 0 }, /* YES       NO */
    { -1, 438272, { 250356, 251020, 251584, 252300, 252908 }, -1, 0 }, /* YES          */
    { -1, 438272, { 250372, 251036, 251600, 250372, 250372 }, -1, 0 }, /*           NO */
    { -1, 438272, { 250388, 250388, 250388, 252312, 252924 }, -1, 0 }, /* VIBRATION */
    { -1, 438272, { 250400, 250400, 251616, 252324, 252936 }, -1, 0 }, /* |ON */
    { -1, 438272, { 250404, 250404, 251620, 252328, 252328 }, -1, 0 }, /* OFF */
    { -1, 438272, { 250408, 251052, 251624, 252332, 252940 }, -1, 0 }, /* CONTROLLER 1 IS UNPLUGGED! */
    { -1, 438272, { 250436, 251076, 251664, 252364, 252964 }, -1, 0 }, /* CONTROLLER 2 IS UNPLUGGED! */
    { -1, 438272, { 250464, 251100, 251704, 252396, 252988 }, -1, 0 }, /* CONTROLLER 1-A IS UNPLUGGED! */
    { -1, 438272, { 250496, 251124, 251744, 252428, 253012 }, -1, 0 }, /* CONTROLLER 1-B IS UNPLUGGED! */
    { -1, 438272, { 250528, 251148, 251784, 252460, 253036 }, -1, 0 }, /* CONTROLLER 1-C IS UNPLUGGED! */
    { -1, 438272, { 250560, 251172, 251824, 252492, 253060 }, -1, 0 }, /* CONTROLLER 1-D IS UNPLUGGED! */
    { -1, 438272, { 250592, 251196, 251864, 252524, 253084 }, -1, 0 }, /* PLEASE INSERT A CONTROLLER */
    { -1, 438272, { 250620, 250620, 250620, 250620, 250620 }, -1, 0 }, /* DEMO */
    { -1, 438272, { 250628, 251220, 251900, 252548, 253100 }, -1, 0 }, /* SOUND */
    { -1, 438272, { 250636, 251228, 251908, 252556, 250636 }, -1, 0 }, /* SOUND OPTIONS */
    { -1, 438272, { 250652, 251240, 251924, 252572, 253116 }, -1, 0 }, /* AUDIO MODE */
    { -1, 438272, { 250664, 251252, 251936, 252588, 253128 }, -1, 0 }, /* MUSIC VOLUME */
    { -1, 438272, { 250680, 251260, 251952, 252604, 253144 }, -1, 0 }, /* FX VOLUME */
    { -1, 438272, { 250692, 251272, 250692, 250692, 253156 }, -1, 0 }, /* CONTROLLER */
    { -1, 438272, { 250704, 251280, 251280, 250704, 253164 }, -1, 0 }, /* <STEREO> */
    { -1, 438272, { 250716, 251288, 251288, 250716, 250716 }, -1, 0 }, /* < MONO > */
    { -1, 438272, { 250744, 251296, 251968, 252620, 253176 }, -1, 0 }, /* EXIT */
    { -1, 438272, { 250752, 251304, 251976, 252628, 253184 }, -1, 0 }, /* PRESS ü BUTTON TO ACCEPT */
    { -1, 438272, { 250780, 251328, 252008, 252652, 253208 }, -1, 0 }, /* PRESS ÿ BUTTON TO CHANGE */
    { -1, 438272, { 250808, 251352, 252036, 252676, 251352 }, -1, 0 }, /* P1 */
    { -1, 438272, { 250812, 251356, 252040, 252680, 251356 }, -1, 0 }, /* P2 */
    { -1, 438272, { 250816, 251360, 252044, 252684, 251360 }, -1, 0 }, /* P3 */
    { -1, 438272, { 250820, 251364, 252048, 252688, 251364 }, -1, 0 }, /* P4 */
    { -1, 438272, { 253232, 253268, 253308, 253348, 253380 }, -1, 0 }, /* PRESS THE ü BUTTON TO FORCE VICTORY */
    { 53685, 374020, { 207052, 207128, 207220, 207316, 207404 }, 991, 0 }, /* \r08CONFIRM OVERWRITE\n\nPRESS ÿ TO SAVE\r25PRESS þ TO EXIT\ */
    { 53685, 374020, { 207488, 207516, 207540, 207568, 207596 }, 991, 0 }, /* PRESS ü BUTTON TO OVERWRITE */
    { 53685, 374020, { 207624, 207648, 207672, 207692, 207724 }, 991, 0 }, /* PRESS ü BUTTON TO LOAD */
    { 53685, 374020, { 207744, 207768, 207796, 207820, 207852 }, 991, 0 }, /* PRESS ü BUTTON TO SAVE */
    { 53685, 374020, { 207876, 207916, 207956, 207996, 208040 }, 991, 0 }, /* PRESS þ BUTTON TO EXIT WITHOUT SAVING */
    { 53685, 374020, { 208076, 208096, 208124, 208148, 208180 }, 991, 0 }, /* SELECT A GAME SAVE */
    { 53685, 374020, { 208240, 208260, 208284, 208312, 208344 }, 991, 0 }, /* SELECT GAME TO LOAD */
    { 53685, 374020, { 208368, 208424, 208504, 208568, 208640 }, 991, 0 }, /* \nCHECKING MEMORY CARD\nIN MEMORY CARD SLOT 1\nPLEASE WAIT */
    { 53685, 374020, { 208684, 208828, 208960, 209092, 209232 }, 991, 0 }, /* WARNING\r30MEMORY CARD IS UNFORMATTED\nINSERT FORMATTED MEMO */
    { 53685, 374020, { 209352, 209468, 209584, 209704, 209828 }, 991, 0 }, /* WARNING\r25THERE IS NO CRASH BASH\nDATA ON THIS MEMORY CARD\ */
    { 53685, 374020, { 209936, 209948, 209964, 209976, 209992 }, 991, 0 }, /* LOAD GAME */
    { 53685, 374020, { 210004, 210116, 210264, 210372, 210500 }, 991, 0 }, /* WARNING\r30THERE IS NO MEMORY CARD\nIN MEMORY CARD SLOT 1\nP */
    { 53685, 374020, { 210596, 210728, 210856, 210992, 211148 }, 991, 0 }, /* WARNING\r25MEMORY CARD IS UNFORMATTED\nDO YOU WANT TO FORMAT */
    { 53685, 374020, { 211260, 211272, 211292, 211308, 211324 }, 991, 0 }, /* SAVE GAME */
    { 53685, 374020, { 211340, 211508, 211692, 211852, 212044 }, 991, 0 }, /* WARNING\r20THE MEMORY CARD IN MEMORY\r16CARD SLOT 1 HAS\r16I */
    { 53685, 374020, { 212196, 212320, 212468, 212604, 212744 }, 991, 0 }, /* WARNING\r30THERE IS NO MEMORY CARD\nIN MEMORY CARD SLOT 1\nP */
    { 53685, 374020, { 212844, 212892, 212948, 213004, 213060 }, 991, 0 }, /* \r08SAVING\n\nPLEASE DO NOT REMOVE\nTHE MEMORY CARD */
    { 53685, 374020, { 213104, 213152, 213200, 213264, 213324 }, 991, 0 }, /* \r08SAVE COMPLETED\n\nPRESS ü BUTTON\nTO CONTINUE */
    { 53685, 374020, { 213368, 213408, 213452, 213504, 213556 }, 991, 0 }, /* \nSAVE FAILED\n\nPRESS þ BUTTON TO EXIT */
    { 53685, 374020, { 213596, 213652, 213708, 213760, 213820 }, 991, 0 }, /* \r08FORMATTING\n\nPLEASE DO NOT REMOVE\nTHE MEMORY CARD\n */
    { 53685, 374020, { 213864, 213904, 213940, 213976, 214020 }, 991, 0 }, /* PRESS þ BUTTON TO EXIT WITHOUT LOADING */
    { 53685, 374020, { 214052, 214060, 214068, 214076, 214084 }, 991, 0 }, /* EMPTY */
    { 53685, 374020, { 214132, 214264, 214428, 214588, 214740 }, 991, 0 }, /* WARNING\nTHE MEMORY CARD IN\nMEMORY CARD SLOT 1\nIS CORRUPT. */
    { 46046, 93972, { 328, 368, 420, 476, 524 }, 721, 1 }, /* YOU NEED 4 TROPHIES\nTO FACE PAPU PAPU */
    { 46046, 93972, { 568, 636, 716, 796, 868 }, 721, 1 }, /* YOU NEED 9 TROPHIES 6 GEMS\nAND 3 CRYSTALS TO FACE THE BEARM */
    { 46046, 93972, { 944, 1012, 1088, 1160, 1236 }, 721, 1 }, /* YOU NEED 15 TROPHIES 10 GEMS\nAND 7 CRYSTALS TO FACE THE TAN */
    { 46046, 93972, { 1316, 1380, 1464, 1544, 1616 }, 721, 1 }, /* YOU NEED 22 TROPHIES 15 GEMS\nAND 12 CRYSTALS TO FACE N. OXI */
    { 46046, 93972, { 1692, 1736, 1784, 1836, 1880 }, 721, 1 }, /* YOU NEED 19 CRYSTALS\nTO OPEN DRAGON DROP */
    { 46046, 93972, { 1928, 1972, 2024, 2080, 2128 }, 721, 1 }, /* YOU NEED 21 GOLD RELICS\nTO OPEN MALLET MASH */
    { 46046, 93972, { 2184, 2220, 2272, 2324, 2372 }, 721, 1 }, /* YOU NEED 25 GEMS\nTO OPEN KEG KABOOM */
    { 46046, 93972, { 2428, 2472, 2520, 2572, 2624 }, 721, 1 }, /* YOU NEED 27 TROPHIES\nTO OPEN DANTE'S DASH */
    { 46046, 93972, { 2672, 2716, 2768, 2824, 2884 }, 721, 1 }, /* YOU NEED 17 GOLD RELICS\nTO OPEN SPLASH DASH */
    { 46046, 93972, { 2940, 2980, 3028, 3076, 3120 }, 721, 1 }, /* YOU NEED 23 CRYSTALS\nTO OPEN SWAMP FOX */
    { 46046, 93972, { 3164, 3188, 3220, 3248, 3268 }, 721, 1 }, /* PRESS ü BUTTON TO SAVE */
    { 46046, 93972, { 3292, 3316, 3356, 3384, 3408 }, 721, 1 }, /* PRESS ü BUTTON TO START */
    { 46046, 93972, { 5016, 5024, 5028, 5036, 5044 }, 721, 1 }, /* DONE */
    { 46046, 93972, { 5052, 5060, 5068, 5080, 5092 }, 721, 1 }, /* CANCEL */
    { 46046, 93972, { 5236, 5248, 5260, 5276, 5292 }, 721, 1 }, /* ENTER NAME */
    { 46092, 46716, { 4, 48, 104, 152, 220 }, -2, 0 }, /* complete each hub to\nunlock further levels */
    { 46092, 46716, { 268, 308, 360, 400, 448 }, -2, 0 }, /* select a battle\nfrom unlocked levels */
    { 46092, 46716, { 492, 512, 532, 552, 568 }, -2, 0 }, /* play a tournament */
    { 46092, 46716, { 584, 604, 628, 648, 668 }, -2, 0 }, /* change the options */
    { 46092, 46716, { 1564, 1580, 1596, 1612, 1632 }, -2, 0 }, /* GAME OPTIONS */
    { 46092, 46716, { 1652, 1700, 1776, 1868, 1952 }, -2, 0 }, /* LEFT - RIGHT TO\nSELECT CUPS NEEDED\nTO WIN ROUND */
    { 46092, 46716, { 2020, 2052, 2088, 2140, 2184 }, -2, 0 }, /* UP - DOWN TO\nSELECT DIFFICULTY */
    { 46092, 46716, { 2232, 2248, 2276, 2296, 2316 }, -2, 0 }, /* BEGIN BATTLE */
    { 46092, 46716, { 2388, 2412, 2440, 2412, 2472 }, -2, 0 }, /* EASY */
    { 46092, 46716, { 2396, 2420, 2448, 2464, 2480 }, -2, 0 }, /* MEDIUM */
    { 46092, 46716, { 2404, 2428, 2456, 2428, 2488 }, -2, 0 }, /* HARD */
    { 46092, 46716, { 2496, 2520, 2616, 2680, 2764 }, -2, 0 }, /* PRESS ü BUTTON TO START */
    { 46092, 46716, { 2824, 2832, 2840, 2848, 2856 }, -2, 0 }, /* EXIT */
    { 46092, 46716, { 2864, 2872, 2880, 2888, 2896 }, -2, 0 }, /* SOUND */
    { 46092, 46716, { 2912, 2924, 2936, 2948, 2964 }, -2, 0 }, /* AUDIO MODE */
    { 46092, 46716, { 3028, 3044, 3052, 3068, 3084 }, -2, 0 }, /* MUSIC VOLUME */
    { 46092, 46716, { 3100, 3112, 3124, 3140, 3156 }, -2, 0 }, /* FX VOLUME */
    { 46092, 46716, { 3260, 3288, 3312, 3340, 3364 }, -2, 0 }, /* PRESS ÿ BUTTON TO CHANGE */
    { 46092, 46716, { 3388, 3416, 3440, 3472, 3496 }, -2, 0 }, /* PRESS ü BUTTON TO ACCEPT */
    { 46092, 46716, { 3648, 3668, 3700, 3716, 3736 }, -2, 0 }, /* CHARACTER SELECT */
    { 46092, 46716, { 3756, 3764, 3776, 3792, 3804 }, -2, 0 }, /* LOCKED */
    { 46092, 46716, { 3812, 3848, 3908, 3944, 3988 }, -2, 0 }, /* PRESS ý BUTTON\r14TO UNLOCK LEVELS */
    { 46092, 46716, { 4016, 4072, 4136, 4208, 4268 }, -2, 0 }, /* THERE ARE NO MORE\nUNLOCKED LEVELS\nON THIS MEMORY CARD\n */
    { 46092, 46716, { 4320, 4392, 4496, 4588, 4672 }, -2, 0 }, /* INSERT A MEMORY CARD\nWITH CRASH BASH DATA\nTO CHECK FOR\nUN */
    { 46092, 46716, { 4744, 4776, 4820, 4864, 4912 }, -2, 0 }, /* LEFT - RIGHT TO CHANGE ARENA */
    { 46092, 46716, { 4952, 4980, 5020, 5064, 5104 }, -2, 0 }, /* UP - DOWN TO CHANGE LEVEL */
    { 46092, 46716, { 5152, 5180, 5212, 5244, 5272 }, -2, 0 }, /* PRESS ü BUTTON TO SELECT */
    { 46092, 46716, { 5300, 5316, 5336, 5348, 5368 }, -2, 0 }, /* CHOOSE LEVEL */
    { 46092, 46716, { 5428, 5492, 5584, 5664, 5748 }, -2, 0 }, /* CHECKING MEMORY CARD\nIN MEMORY CARD SLOT 1\nFOR UNLOCKED\nL */
    { 46092, 46716, { 5808, 5828, 5852, 5868, 5888 }, -2, 0 }, /* TOURNAMENT SELECT */
    { 46092, 46716, { 6176, 6256, 6392, 6504, 6616 }, -2, 0 }, /* PRESS ýBUTTON TO\r11UNLOCK LOCKED LEVELS\nUSING MEMORY CARD  */
    { 46092, 46716, { 7716, 7736, 7768, 7784, 7804 }, -2, 0 }, /* SELECT BATTLE TYPE */
    { 46092, 46716, { 7824, 7860, 7904, 7944, 7988 }, -2, 0 }, /* LEFT - RIGHT TO CHANGE BATTLE TYPE */
    { 46092, 46716, { 8176, 8188, 8212, 8232, 8244 }, -2, 0 }, /* VS BATTLE */
    { 46092, 46716, { 8252, 8264, 8284, 8296, 8308 }, -2, 0 }, /* TEAM BATTLE */
    { 46092, 46716, { 728, 728, 864, 940, 1004 }, -2, 0 }, /* OPTIONS */
    { 46092, 46716, { 3520, 3524, 3528, 3532, 3524 }, -2, 0 }, /* P1 */
    { 46092, 46716, { 3536, 3540, 3544, 3548, 3540 }, -2, 0 }, /* P2 */
    { 46092, 46716, { 3552, 3556, 3560, 3564, 3556 }, -2, 0 }, /* P3 */
    { 46092, 46716, { 3568, 3572, 3576, 3580, 3572 }, -2, 0 }, /* P4 */
    { 46092, 46716, { 6096, 6680, 6784, 6876, 6960 }, -2, 0 }, /* INSERT A MEMORY CARD\nWITH CRASH BASH DATA\nTO CHECK FOR \nU */
    { 46046, 93972, { 3432, 3472, 3516, 3556, 3592 }, 721, 1 }, /* PRESS LEFT - RIGHT TO SELECT CHALLENGE */
    { 46046, 93972, { 3632, 3696, 3796, 3868, 3940 }, 721, 1 }, /* PRESS LEFT - RIGHT TO SELECT WARP ROOM */
    { 46046, 93972, { 3672, 3760, 3836, 3908, 3984 }, 721, 1 }, /* PRESS ü BUTTON TO ENTER */
    { 46046, 93972, { 4004, 4072, 4152, 4224, 4296 }, 721, 1 }, /* YOU MUST DEFEAT PAPU PAPU BEFORE\nYOU CAN GO TO THE NEXT WAR */
    { 46092, 46716, { 688, 760, 828, 892, 972 }, -2, 0 }, /* ADVENTURE MODE */
    { 46092, 46716, { 704, 776, 844, 912, 988 }, -2, 0 }, /* BATTLE MODE */
    { 46092, 46716, { 716, 788, 856, 932, 932 }, -2, 0 }, /* TOURNAMENT */
    { 46092, 46716, { 740, 796, 876, 948, 1016 }, -2, 0 }, /* SELECT GAME TYPE */
    { 46092, 46716, { 1036, 1112, 1196, 1272, 1348 }, -2, 0 }, /* 1 PLAYER */
    { 46092, 46716, { 1048, 1124, 1208, 1284, 1360 }, -2, 0 }, /* 2 PLAYER */
    { 46092, 46716, { 1060, 1136, 1220, 1296, 1372 }, -2, 0 }, /* 3 PLAYER */
    { 46092, 46716, { 1072, 1148, 1232, 1308, 1384 }, -2, 0 }, /* 4 PLAYER */
    { 46092, 46716, { 1084, 1160, 1244, 1320, 1396 }, -2, 0 }, /* SELECT NUMBER OF PLAYERS */
    { 46092, 46716, { 1424, 1448, 1480, 1504, 1536 }, -2, 0 }, /* NEW GAME */
    { 46092, 46716, { 1436, 1464, 1492, 1520, 1548 }, -2, 0 }, /* LOAD GAME */
    { 46092, 46716, { 2496, 2568, 2648, 2724, 2796 }, -2, 0 }, /* PRESS ü BUTTON TO START\u0001 */
    { 46046, 93972, { 232, 132, 184, 232, 232 }, 721, 1 }, /* COMPLETE ALL CHALLENGES\nTO UNLOCK THIS LEVEL */
};
const int PalStringCount = 139;
/* the game's strings the European English words otherwise, and the word that's each one's (archive.c's pal_text, last) */
const PalAlias PalAliases[] = {
    { "WARNING\r30MEMORY CARD IS UNFORMATTED\nINSERT FORMATTED MEMORY CARD\nINTO MEMORY CARD SLOT 1\n\r35PRESS \376 BUTTON TO EXIT", 51 },
    { "PRESS \374 BUTTON TO FORCE VICTORY", 42 },
    { "complete each warp room to\nunlock further levels", 81 },
    { 0, -1 },
};
const int PalAliasCount = 3;
/* each warp room's doors' screen meshes and its blank screen's map entity in the European warp room models (hubcore.c, pal_warp_frame) */
const int32_t PalWarpFrames[5][5] = {
    { 0x2015, 0x201C, 0x2023, 0x202A, 0x5026 },
    { 0x200F, 0x201D, 0x2024, 0x202B, 0x5032 },
    { 0x200E, 0x2015, 0x2023, 0x202A, 0x502E },
    { 0x200F, 0x2016, 0x201D, 0x202B, 0x502F },
    { 0x200E, 0x2015, 0x201C, 0x2023, 0x5032 },
};
