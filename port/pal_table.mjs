/* Writes port/platform/paltable.c, the European disc's (SCES-02834) files as the USA game has them: node port/pal_table.mjs
 *
 * The port plays the USA game's C, which reads CRASHBSH.DAT through the USA disc's table of its files. The European disc's archive has
 * the same files, most of them byte for byte, in its own order, with four more languages' text, speech and words drawn in pictures.
 * This lines the two up once, here, where both discs are (disc/ and protos/PAL_retail/), and writes for each USA file where the PAL
 * archive has it and what to do with it: numbers, none of either game's data. platform/paldata.c uses them to make a USA-ordered
 * archive from a player's European disc. docs/PORT.md, The European disc, says how the files were matched.
 *
 *   node port/pal_table.mjs [--usa DAT] [--pal DAT] [--pal-exe SCES_028.34]
 */
import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';
import { fileURLToPath } from 'node:url';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const arg = (name, fallback) => { const i = process.argv.indexOf(name); return i > 0 ? process.argv[i + 1] : fallback; };
const usa = fs.readFileSync(arg('--usa', path.join(ROOT, 'disc/files/CRASHBSH/CRASHBSH.DAT')));
const palDat = fs.readFileSync(arg('--pal', path.join(ROOT, 'protos/PAL_retail/files/CRASHBSH/CRASHBSH.DAT')));
const palExe = fs.readFileSync(arg('--pal-exe', path.join(ROOT, 'protos/PAL_retail/files/SCES_028.34')));
const ENTRIES = 992;

/* the USA table, as the port's copy of the game has it */
const words = fs.readFileSync(path.join(ROOT, 'port/game/main/main.c'), 'utf8').match(/file DatIndex\[[^\]]*\] = \{([^}]*)\}/)[1]
    .replace(/\/\*.*?\*\//gs, '').match(/0x[0-9A-Fa-f]+|\d+/g).map(Number);
const U = e => usa.subarray(words[2 * e] * 2048, words[2 * e] * 2048 + words[2 * e + 1]);
const usaSize = e => words[2 * e + 1];

/* the European table, in its program: it starts as the USA's does (the same first two files at the same places) */
const start = Buffer.alloc(16);
start.writeUInt32LE(0, 0); start.writeUInt32LE(words[1], 4); start.writeUInt32LE(words[2], 8); start.writeUInt32LE(words[3], 12);
const at = palExe.indexOf(start);
if (at < 0) {
    throw new Error("the European program's table of files wasn't found");
}
const pal = [];
for (let i = at; i + 8 <= palExe.length; i += 8) {
    const sector = palExe.readUInt32LE(i), size = palExe.readUInt32LE(i + 4);
    if (sector * 2048 + size > palDat.length || (pal.length > 0 && sector < pal.at(-1)[0])) {
        break;
    }
    pal.push([sector, size]);
}
const P = p => palDat.subarray(pal[p][0] * 2048, pal[p][0] * 2048 + pal[p][1]);
console.log(`European table: ${pal.length} files, at 0x${at.toString(16)} in its program`);

/* 1: the files that are the same, byte for byte */
const key = b => `${b.length}:${b.subarray(0, 64).toString('hex')}`;
const byKey = new Map();
pal.forEach((_, p) => { const k = key(P(p)); if (!byKey.has(k)) byKey.set(k, []); byKey.get(k).push(p); });
const map = new Array(ENTRIES).fill(-1), kind = new Array(ENTRIES).fill('copy');
const palOf = new Array(pal.length).fill(-1);
for (let e = 0; e < ENTRIES; e++) {
    if (usaSize(e) === 0) {
        continue;
    }
    const p = (byKey.get(key(U(e))) ?? []).find(q => P(q).equals(U(e)));
    if (p !== undefined) {
        map[e] = p;
        if (palOf[p] < 0) palOf[p] = e;
    }
}
const same = map.filter(p => p >= 0).length;

/* 2: the rest lined up between them: the longest run of same files in the same order on both, and between two of those, as many
   USA files as European ones are each other's (a texture redrawn, a model with a few numbers changed) */
/* every USA file with every European copy of it (the same small model is in every overlay), a file's copies latest first, so the
   chain takes at most one of them */
const pairs = [];
for (let e = 0; e < ENTRIES; e++) {
    if (map[e] < 0) continue;
    const copies = (byKey.get(key(U(e))) ?? []).filter(q => P(q).equals(U(e)));
    for (const p of copies.sort((a, b) => b - a)) pairs.push([e, p]);
}
const tails = [], tailAt = [], prev = [];
pairs.forEach(([, p], i) => {
    let lo = 0, hi = tails.length;
    while (lo < hi) { const m = (lo + hi) >> 1; if (tails[m] < p) lo = m + 1; else hi = m; }
    tails[lo] = p; tailAt[lo] = i; prev[i] = lo > 0 ? tailAt[lo - 1] : -1;
});
const anchors = [];
for (let i = tailAt[tails.length - 1]; i >= 0; i = prev[i]) anchors.unshift(pairs[i]);
for (const [e, p] of anchors) map[e] = p;
anchors.unshift([-1, -1]);
anchors.push([ENTRIES, pal.length]);
for (let i = 1; i < anchors.length; i++) {
    const [u0, p0] = anchors[i - 1], [u1, p1] = anchors[i];
    if (u1 - u0 === p1 - p0) {
        for (let k = 1; u0 + k < u1; k++) if (map[u0 + k] < 0 && usaSize(u0 + k) > 0) map[u0 + k] = p0 + k;
    }
}

/* 3: where the European disc has more than one: its mode text is in five languages, Spanish, Italian, German, French and English, and
   the English is the last; and two pictures before them, as the USA's */
const text = 0x8D, texts = 12;
const first = map[0x8A] + 1; /* the European file after the USA's 08A, the same on both */
map[0x8B] = first;
map[0x8C] = first + 1;
for (let k = 0; k < texts; k++) map[text + k] = first + 2 + 4 * texts + k;
const english = P(map[text]).toString('latin1');
if (!english.includes('OBJECTIVE')) {
    throw new Error("the European disc's last set of mode text isn't the English");
}

/* 4: one overlay's files are in another order there: its interface picture and model are after its others, and it has no font of its
   own: any of the others' does, as every copy is the same */
const used = new Set(map.filter(p => p >= 0));
const loose = pal.map((_, p) => p).filter(p => !used.has(p) && pal[p][1] === pal[map[0x138]][1] && P(p).equals(P(map[0x138])));
if (loose.length !== 1) {
    throw new Error(`the overlay's interface picture: ${loose.length} European ones left over, not 1`);
}
map[0x2DB] = loose[0];
map[0x2DC] = loose[0] + 1;

/* the game's code (the overlays and the engine) is the port's own C: those files are never read, and have none here */
const CODE = [0x1E7, ...Array.from({ length: 13 }, (_, i) => 0x2CC + i), 0x3DF];
for (const e of CODE) map[e] = -1;

/* the font and the interface, whose pictures the code picks by number: in the USA's order (below) */
for (let e = 0; e < ENTRIES; e++) {
    if (usaSize(e) === usaSize(0x13A) && U(e).equals(U(0x13A))) kind[e] = 'font';
    if (usaSize(e) === usaSize(0x138) && U(e).equals(U(0x138))) kind[e] = 'interface';
}
const fontPal = map[0x13A];
if (map[0x2DD] < 0) map[0x2DD] = fontPal;

/* a texture set's pictures, each by its colours, so the same picture with its colours in other places is still the same */
function pictures(b) {
    const n = b.readUInt16LE(8), cluts = [];
    let p = 0x20;
    for (let i = 0; i < b.readUInt16LE(10); i++) {
        const k = b.readUInt32LE(p); const c = [];
        for (let j = 0; j < k; j++) c.push(b.readUInt16LE(p + 4 + 2 * j));
        cluts.push(c); p += 4 + 2 * k;
    }
    const out = [];
    for (let i = 0; i < n; i++) {
        const w = b.readUInt16LE(p), h = b.readUInt16LE(p + 2), f = b.readUInt16LE(p + 12), clut = cluts[f >> 1] ?? [], px = b.subarray(p + 20, p + 20 + w * h * 2);
        const cols = [];
        if (f & 1) for (const v of px) cols.push(clut[v]); else for (const v of px) cols.push(clut[v & 15], clut[v >> 4]);
        out.push({ w, h, flags: b.readUInt16LE(p + 14), frames: b.readInt32LE(p + 16), key: `${w}x${h}:${cols.join(',')}` });
        p += 20 + w * h * 2;
    }
    return out;
}

/* the font: each USA glyph is in the European font, which has the accented letters too, so every USA glyph's number finds its own */
const fu = pictures(U(0x13A)), fp = pictures(P(fontPal));
const fontOrder = fu.map(g => fp.findIndex(q => q.key === g.key));
if (fontOrder.some(j => j < 0)) {
    throw new Error(`a USA glyph isn't in the European font: ${fontOrder.indexOf(-1)}`);
}

/* the interface: the same pictures to 33; the USA's four player tags (34 to 37) aren't in the European one, which draws them another
   way, and its frame and PAUSED and RULES pieces follow at 34, redrawn a little, as the USA's 38 to 45 */
const iu = pictures(U(0x138)), ip = pictures(P(map[0x138]));
const ifaceOrder = iu.map((g, i) => i < 34 ? i : i < 38 ? -1 : i - 4);
ifaceOrder.forEach((j, i) => {
    if (j >= 0 && (ip[j].w !== iu[i].w || ip[j].h !== iu[i].h)) throw new Error(`interface picture ${i} isn't the European ${j}'s size`);
    if (i < 34 && ip[i].key !== iu[i].key) throw new Error(`interface picture ${i} isn't the European's`);
});
const tagSize = [iu[34].w, iu[34].h];

/* Any other texture set the European disc has its pictures of in another order: the main menu's (082), with the hero select's portraits,
   has more pictures before them. The game picks them by number, so it's read in the USA's order (archive.c: put right as the archive
   opens, so data made before this is too). A USA picture the European one hasn't is the European's of its size in the same place (a
   piece of a word, redrawn). One file only, which is what the table has room for. */
const isSet = b => b.length >= 0x20 && b.readUInt32LE(0) === 8 && b.readUInt32LE(4) === b.length && b.readUInt32LE(0x18) === 0;
let picsOrder = null, picsFrames = null, picsLanguage = null;
for (let e = 0; e < ENTRIES; e++) {
    if (kind[e] !== 'copy' || map[e] < 0 || usaSize(e) === 0 || !isSet(U(e)) || !isSet(P(map[e])) || U(e).equals(P(map[e]))) continue;
    const pu = pictures(U(e)), pp = pictures(P(map[e]));
    const order = pu.map(g => pp.findIndex(q => q.key === g.key));
    if (order.every((j, i) => j === i)) continue;
    order.forEach((j, i) => {
        if (j < 0 && i < pp.length && pp[i].w === pu[i].w && pp[i].h === pu[i].h && !order.includes(i)) order[i] = i;
        if (order[i] < 0) throw new Error(`file ${e.toString(16)}: its picture ${i} isn't in the European one`);
    });
    /* a picture with frames (flags 2: it and the next ones, frames of them; the hero select's player tags, P1 and 1P) has one for
       each language after them on the European disc: its frames are the USA's, and those follow the rest */
    order.forEach((j, i) => {
        if (pp[j].flags !== pu[i].flags) throw new Error(`file ${e.toString(16)}: its picture ${i}'s flags aren't the European's`);
    });
    picsFrames = order.map((j, i) => pp[j].frames !== pu[i].frames ? pu[i].frames : 0);
    /* and a picture whose European frames are the USA's and then one for each language: where the English one is, for the machine's
       language's in place of its first (the tags are P1 in English, J1 in French...) */
    picsLanguage = order.map((j, i) => pu[i].frames > 0 && pp[j].frames === pu[i].frames + 5 ? j + pu[i].frames : -1);
    if (picsOrder !== null && (picsOrder.length !== order.length || picsOrder.some((j, i) => j !== order[i]))) {
        throw new Error(`file ${e.toString(16)}: a second texture set in another order`);
    }
    picsOrder = order;
    kind[e] = 'pictures';
    console.log(`file ${e.toString(16)}: its ${pu.length} pictures in the USA's order, of the European's ${pp.length}`);
}
if (picsOrder === null) throw new Error("the main menu's pictures are in the same order: this expects them not to be");

const left = [];
for (let e = 0; e < ENTRIES; e++) if (map[e] < 0 && usaSize(e) > 0) left.push(e);
for (const e of left) kind[e] = 'none';
console.log(`${same} the same, ${map.filter(p => p >= 0).length - same} the European disc's own, ${left.length} with none: ${left.map(e => e.toString(16)).join(' ')}`);

/* The other four languages (docs/PORT.md, The European disc, Languages): each of these USA files has a version for each language on the
   European disc, in sets in the order Spanish, Italian, German, French, English (data), where the game's code has them English, French,
   German, Italian, Spanish (the languages here are the code's: 1 French to 4 Spanish). The English is the one mapped above, last in its
   set, so the others are a set's length before it, one set each: the mode text (12), the cutscene speech (27), and the heroes' voices
   with the sounds after them (51). */
const LANG_NAMES = ['English', 'French', 'German', 'Italian', 'Spanish'];
const langGroups = [
    { name: 'mode text', entries: Array.from({ length: 12 }, (_, k) => 0x8D + k), stride: 12 },
    { name: 'cutscene speech', entries: Array.from({ length: 27 }, (_, k) => 0xF5 + k), stride: 27 },
    { name: 'voices and sounds', entries: [...Array.from({ length: 44 }, (_, k) => 0xB6 + k), ...Array.from({ length: 7 }, (_, k) => 0x110 + k)], stride: 51 },
];
const langFiles = [];
for (const g of langGroups) {
    let kept = 0;
    for (const e of g.entries) {
        const en = map[e];
        if (en < 0) throw new Error(`${g.name}: USA ${e.toString(16)} has no English`);
        const v = [1, 2, 3, 4].map(L => en - L * g.stride); /* French a set before the English, German two, Italian three, Spanish four */
        for (const [i, p] of v.entries()) {
            /* the same kind of file: a mode text's first word is its number, 12 more a set before; anything else's starts the same */
            const head = g.name === 'mode text' ? P(p).readUInt32LE(0) === P(en).readUInt32LE(0) + 12 * (i + 1)
                                                : P(p).subarray(0, 4).compare(P(en).subarray(0, 4)) === 0;
            if (p < 0 || !head || pal[p][1] > pal[en][1] * 2 || pal[p][1] * 2 < pal[en][1]) {
                throw new Error(`${g.name}: USA ${e.toString(16)}'s language version ${p} isn't the same kind of file as its English ${en}`);
            }
        }
        if (v.every(p => P(p).equals(P(en)))) continue; /* the same in every language */
        langFiles.push({ e, v, sound: g.name !== 'mode text' });
        kept++;
    }
    console.log(`${g.name}: ${kept} of ${g.entries.length} differ by language`);
}
/* the mode text's languages, by their first words: the French says OBJECTIF */
if (!P(langFiles.find(f => f.e === text).v[0]).toString('latin1').includes('OBJECTIF')) {
    throw new Error("the mode text's language a set before the English isn't the French");
}

/* The interface's words drawn as pictures (the pause frame's PAUSED and RULES): the European disc has the interface once more for each
   other language, the same pictures but those, in the order Spanish, Italian, German, French, before the first of the English's copies.
   They're the interface's (0x138's) language versions: every interface file the game reads is drawn with the language's (archive.c). */
{
    const en = pictures(P(map[0x138])), frame = en[34].key;
    const others = pal.map((_, p) => p).filter(p => {
        if (p === map[0x138] || pal[p][1] !== pal[map[0x138]][1] || P(p).equals(P(map[0x138]))) return false;
        const o = pictures(P(p));
        return o.length === en.length && o[34].key === frame && o.every((q, i) => q.w === en[i].w && q.h === en[i].h) && o.some((q, i) => q.key !== en[i].key);
    });
    const distinct = others.filter((p, i) => !others.slice(0, i).some(q => P(q).equals(P(p))));
    if (distinct.length !== 4) throw new Error(`the interface's languages: ${distinct.length} found, not 4`);
    /* the disc's order is Spanish, Italian, German, French: the code's French first */
    langFiles.push({ e: 0x138, v: [distinct[3], distinct[2], distinct[1], distinct[0]], words: true });
    console.log(`the interface's words: its languages the European files ${distinct.join(' ')}`);
    /* and beside each language's interface, its models (the countdown's 3 2 1 GO among them) after it, and its LOADING model's textures
       and model before it, as the English's are (0x136 to 0x139). The textures are the English's but for the model's size (at 0x14);
       the models have the English's meshes, as many, and use its pictures, so a draw can use them in the English's place (prims.c,
       language_model). A model's tag, its meshes as many, and each texture file's size the model's, or this isn't that disc. */
    const nMeshes = b => b.readUInt32LE(0) === 0x0C160029 ? b.readInt32LE(0x54) : -1;
    for (const [e, rel, size] of [[0x137, -1, -2], [0x139, 1, 0]]) {
        const v = [distinct[3], distinct[2], distinct[1], distinct[0]].map(p => p + rel);
        v.forEach(p => {
            if (nMeshes(P(p)) < 0 || nMeshes(P(p)) !== nMeshes(P(map[e]))) throw new Error(`the European file ${p} isn't a language's version of USA ${e.toString(16)}`);
            if (P(p + size - rel).readUInt32LE(0x14) !== pal[p][1]) throw new Error(`the European file ${p}'s textures don't say its size`);
        });
        langFiles.push({ e, v, model: true });
    }
    console.log(`the LOADING and panel models' languages: the European files ${langFiles.slice(-2).flatMap(f => f.v).join(' ')}`);
}

/* The European font's letters past the USA's: the accented ones, each code a glyph, as its program's InitSysFont sets them (a run of li
   reg, 0x30NN; sh reg, code * 2 (base)); in the converted font's order, the USA's glyphs first and the European's others after. 0xFC to 0xFF
   are the button icons, which the USA has there too, and keep (ü's 0xFC is stored first, then the icon over it); a code stored twice is
   its last store's. And each one's flags (sb reg, code
   (flags' base)): 4 for a letter with its accent above, which the European DrawSysText draws higher (nascalls.c). */
function fontStores(exe, aPage0, aPage1, flagsOut) {
    const regs = new Map(), rec = [], bytes = [];
    for (let i = 0x800; i + 4 <= exe.length; i += 4) {
        const w = exe.readUInt32LE(i), op = w >>> 26, rs = (w >> 21) & 31, rt = (w >> 16) & 31, rd = (w >> 11) & 31, imm = w & 0xFFFF;
        if ((op === 9 || op === 13) && rs === 0) { regs.set(rt, imm); continue; }
        /* a move (addu rd, rs, zero) */
        if (op === 0 && (w & 63) === 33 && rt === 0) { if (regs.has(rs)) regs.set(rd, regs.get(rs)); else regs.delete(rd); continue; }
        if (op === 41 && rt !== 0 && regs.has(rt)) { rec.push({ at: i, base: rs, off: imm << 16 >> 16, v: regs.get(rt) }); continue; }
        if (op === 40 && rt !== 0 && regs.has(rt)) { bytes.push({ at: i, base: rs, off: imm << 16 >> 16, v: regs.get(rt) }); continue; }
        if (op === 2 || op === 3 || (op === 0 && (w & 63) === 8)) regs.clear();
    }
    /* the flags' stores: the run with the button icons' 1 at 0xFC to 0xFF and 0x1FC to 0x1FF, the code itself the offset */
    const icon = bytes.find(r => r.off === 0xFC && r.v === 1 && bytes.some(q => q.base === r.base && q.off === 0x1FC && Math.abs(q.at - r.at) < 0x1000));
    if (icon === undefined) throw new Error("the European program's font flags weren't found");
    for (const r of bytes) if (r.base === icon.base && Math.abs(r.at - icon.at) < 0x1000 && r.off >= 0x80 && r.off < 0x200) flagsOut.set(r.off, r.v);
    /* A's glyph is stored for both A (0x41) and a (0x61): the lowest store is A's. Taken as a's, every code came out 0x20 low, and the
       European text's ¡ (0xA1) drew as Á and its ¿ (0xBF) as nothing (issue 21) */
    const a0 = rec.filter(r => r.v === aPage0 && rec.some(q => q.base === r.base && q.v === aPage1 && q.off - r.off === 0x200))
        .reduce((lo, r) => lo === undefined || (r.base === lo.base && r.off < lo.off) ? r : lo, undefined);
    if (a0 === undefined) throw new Error("the European program's InitSysFont wasn't found");
    return rec.filter(r => r.base === a0.base && Math.abs(r.at - a0.at) < 0x4000).map(r => {
        const rel = (r.off - a0.off) / 2 + 0x41;
        return { page: rel >= 256 ? 1 : 0, c: rel % 256, g: r.v & 0xFFF, v: r.v };
    }).filter(r => (r.v & 0xF000) === 0x3000);
}
const leftovers = fp.map((_, i) => i).filter(i => !fontOrder.includes(i));
const ourGlyph = p => fontOrder.includes(p) ? fontOrder.indexOf(p) : fontOrder.length + leftovers.indexOf(p);
/* A on each page: the USA's glyph 0x3A and 0x02, which are the European font's fontOrder[...] */
const glyphFlags = new Map();
const stores = fontStores(palExe, 0x3000 | fontOrder[0x3A], 0x3000 | fontOrder[0x02], glyphFlags);
const accents = new Map();
for (const page of [0, 1]) {
    const high = stores.filter(r => r.page === page && r.c >= 0x80 && r.c < 0xFC);
    for (const r of high) accents.set(`${page}:${r.c}`, { page, c: r.c, g: ourGlyph(r.g), flags: glyphFlags.get(page * 256 + r.c) ?? 0 });
}
console.log(`the font: ${accents.size} letters past the USA's, on its two pages`);

/* The game's words in the five languages, where the European code has them: its program (only on a disc image: -1), its engine and its
   overlays (archive files, where each loads). Two kinds: a message's five strings one after another, English first, with a table of
   five pointers to them; and a menu's array of strings for each language, with a table of five pointers to the arrays, each one's
   strings in the same order. Each is where its English and translations are, by blob and offset: the converter copies them from the
   player's disc, and the game draws a translation in place of the English it matches (paldata.c, pal_text). */
const ENGINE_ENTRY = 1348, OVERLAY_ENTRIES = [848, ...Array.from({ length: 13 }, (_, i) => 1077 + i)];
if (pal[ENGINE_ENTRY][1] !== 374020) throw new Error("the European engine isn't the archive's file " + ENGINE_ENTRY);
/* Some European overlays (the hub's, 1082, and four others) have their first 0x2000 bytes, the hub's words among them, scrambled: each
   byte XORed with 0x28 at an even offset and 0xE7 at an odd one (the game puts them right as they load; zeros read 28 E7). Those are
   read unscrambled, and their words marked so (PalString's scrambled; paldata.c's read_word unscrambles them the same way). */
const SCRAMBLED = 0x2000, SCRAMBLE_KEY = [0x28, 0xe7];
const isScrambled = b => { let x = 0, z = 0; for (let i = 0; i + 1 < Math.min(b.length, SCRAMBLED); i += 2) { if (b[i] === 0x28 && b[i + 1] === 0xe7) x++; if (b[i] === 0 && b[i + 1] === 0) z++; } return x > 64 && x > 4 * z; };
const unscramble = b => { const c = Buffer.from(b); for (let i = 0; i < Math.min(c.length, SCRAMBLED); i++) c[i] ^= SCRAMBLE_KEY[i & 1]; return c; };
const blobs = [{ id: -1, bytes: palExe, base: 0x80010000 - 0x800 }, { id: ENGINE_ENTRY, bytes: P(ENGINE_ENTRY), base: 0x8007A498 },
    ...OVERLAY_ENTRIES.map(e => isScrambled(P(e)) ? { id: e, bytes: unscramble(P(e)), base: 0x800B29B8, scrambled: true } : { id: e, bytes: P(e), base: 0x800B29B8 })];
console.log(`scrambled overlays: ${blobs.filter(b => b.scrambled).map(b => b.id).join(' ')}`);
/* The mode text's roots (modetext.c): the European mode text files load 0x50 later than the USA's (their pointers say where), and its
   engine has a table for each language of where each game mode's pause and rules menus start in its file (45 pointers, 0 for none),
   where the USA has one. The game reads the English (the same on every machine) and draws the language's strings, found by walking
   both files from the same root (modetext.c); so the five tables, in the code's language order. */
const MODES = 45;
const modeTypes = (() => { const m = fs.readFileSync(path.join(ROOT, 'port/game/main/main.c'), 'utf8').match(/u16 ModeTypes\[\d+\] = \{([^}]*)\}/); return m[1].split(',').map(s => s.trim()).filter(Boolean).map(Number); })();
const modeFiles = (() => { const m = fs.readFileSync(path.join(ROOT, 'port/game/overlays/engine/levelload.c'), 'utf8').match(/file \*ModeTextFilesLang\[14\] = \{([^}]*)\}/); return m[1].replace(/\/\*[^]*?\*\//g, '').split(',').map(s => s.trim()).filter(Boolean).map(s => s === '0' ? -1 : Number(s.match(/DatIndex\[(\d+)\]/)[1])); })();
const textOf = (e, L) => L === 0 ? P(map[e]) : P(langFiles.find(f => f.e === e).v[L - 1]);
/* the load address: the one whose first string (at 4) the file points at, of the USA's and the 0x50 later one seen */
const textBase = (() => {
    const b = P(map[text]), hits = base => { let n = 0; for (let p = 4; p + 4 <= b.length; p += 4) n += b.readUInt32LE(p) === base + 4; return n; };
    const base = [0x800AECB0, 0x800AEC60].sort((a, c) => hits(c) - hits(a))[0];
    if (hits(base) === 0) throw new Error("the European mode text's load address wasn't found");
    return base;
})();
const rootTables = [];
{
    const isRoot = x => x === 0 || (x >= textBase && x < textBase + 0x4660 && !(x & 3));
    for (let f = 0; f < pal.length && rootTables.length === 0; f++) {
        const eng = P(f);
        for (let i = 0; i + MODES * 4 * 5 <= eng.length && rootTables.length === 0; i += 4) {
            let ok = true;
            for (let t = 0; t < 5 && ok; t++) for (let k = 0; k < MODES && ok; k++) { const x = eng.readUInt32LE(i + (t * MODES + k) * 4); ok = k >= 33 || (isRoot(x) && x !== 0); }
            if (ok) {
                for (let t = 0; t < 5; t++) rootTables.push(Array.from({ length: MODES }, (_, k) => { const x = eng.readUInt32LE(i + (t * MODES + k) * 4); return k >= 33 || !isRoot(x) || x === 0 ? 0 : x - textBase; }));
                console.log(`the mode text roots: the European file ${f}, at ${i.toString(16)}`);
            }
        }
    }
    if (rootTables.length !== 5) throw new Error("the European mode text roots weren't found");
}
/* which table is which language's: its roots in that language's files are each a pointer into the file */
const modeRoots = [0, 1, 2, 3, 4].map(L => {
    const score = t => { let n = 0; for (let m = 0; m < 33; m++) { const e = modeFiles[modeTypes[m * 3] - 0x101]; if (e < 0) continue; const b = textOf(e, L), r = rootTables[t][m]; if (r > 4 && r + 4 <= b.length) { const x = b.readUInt32LE(r); if (x >= textBase && x < textBase + b.length) n++; } } return n; };
    const best = [0, 1, 2, 3, 4].map(t => [t, score(t)]).sort((a, c) => c[1] - a[1]);
    if (best[0][1] < 30 || best[0][1] === best[1][1]) throw new Error(`the ${LANG_NAMES[L]} mode text roots aren't clear: ${best.map(b => b.join(':')).join(' ')}`);
    return rootTables[best[0][0]];
});
console.log(`the mode text: base ${textBase.toString(16)}, each language's roots found`);

/* Its records are 7 words where the USA's are 9 (modetext.c reads both), and name the European engine's model banks, some of which are
   numbered otherwise: each European bank a record names, the USA's, from the panel lists both discs' English have (the same strings
   in the same lists), every field the same but these and where things are. */
const modelMap = new Map();
{
    const strAt = (d, o) => { let e = o; while (e < d.length && d[e]) e++; return d.toString('latin1', o, e); };
    const s16 = v => (v << 16) >> 16;
    const listStart = (d, o, len) => { while (o - len >= 0) { const t = d.readUInt32LE(o - len) & 0xFF; if (t < 2 || t > 0x20) break; o -= len; } return o; };
    const textRecs = (d, base, len, at) => { const m = new Map(); for (let o = 0; o + len <= d.length; o += 4) { const t = d.readUInt32LE(o) & 0xFF, x = d.readUInt32LE(o + at); if (t === 3 && x >= base + 4 && x < base + d.length) { const s = strAt(d, x - base); if (s.length > 5 && !m.has(s)) m.set(s, o); } } return m; };
    let lists = 0;
    for (let e = text; e < text + texts; e++) {
        const u = U(e), p = P(map[e]);
        const um = textRecs(u, 0x800AEC60, 0x24, 0x14), pm = textRecs(p, textBase, 0x1C, 0x10), done = new Set();
        for (const [s, uo] of um) {
            if (!pm.has(s)) continue;
            let a = listStart(u, uo, 0x24), b = listStart(p, pm.get(s), 0x1C);
            if (done.has(a)) continue;
            done.add(a);
            const pairs = [];
            for (; a + 0x24 <= u.length && b + 0x1C <= p.length; a += 0x24, b += 0x1C) {
                const ut = u.readUInt32LE(a), pt = p.readUInt32LE(b) & 0xFF;
                if (ut < 2 || ut > 0x20 || pt < 2 || pt > 0x20) break;
                pairs.push([ut, s16(u.readUInt32LE(a + 0x1C)), pt, s16(p.readUInt32LE(b + 0x18))]);
            }
            if (!pairs.every(([ut, , pt]) => ut === pt)) continue;
            lists++;
            for (const [, um2, , pm2] of pairs) {
                if (pm2 === um2) continue;
                if (modelMap.has(pm2) && modelMap.get(pm2) !== um2) throw new Error(`the European model bank ${pm2} is the USA's ${modelMap.get(pm2)} and ${um2}`);
                modelMap.set(pm2, um2);
            }
        }
    }
    if (lists < 50) throw new Error(`the mode text's panel lists: only ${lists} the same on both discs`);
    console.log(`the mode text: ${lists} panel lists the same on both discs, ${modelMap.size} model banks numbered otherwise`);
}

const cstr = (b, at) => { let e = at; while (e < b.length && b[e] !== 0) e++; return { s: b.subarray(at, e).toString('latin1'), end: e }; };
const good = s => s.length > 0 && s.length < 300 && !/[\x00-\x09\x0b\x0c\x0e-\x1f]/.test(s);
/* where an address is, seen from blob from: the overlays all load at one place, so an overlay's pointer is into itself, the program or
   the engine, never another overlay */
const seen = from => [from, ...blobs.filter(b => b !== from && b.id !== -2 && (b.id === -1 || b.id === ENGINE_ENTRY))];
const stringAt = (addr, from) => { for (const b of seen(from)) { const o = addr - b.base; if (o >= 0 && o < b.bytes.length && o % 4 === 0) { const { s, end } = cstr(b.bytes, o); if (good(s)) return { b, o, s, end }; } } return null; };
const msgs = new Map();
const sure = new Set(); /* words the record lists and the language arrays gave: no run of five strings' filter takes them back */
const pendingList = new Set(); /* messages that may be the middle of a list: checked against the game's English, below */
const messageAt = new Set(); /* where each message set's table is */ /* English -> { blob, offs[5] } */
/* a set's key: its file and its English (the same English can be two words: PRESS ü TO START is a battle's in the title menus and a
   challenge's in the hub, each its own translation), and the English back from a key */
const K = (blob, en) => blob + '\u0003' + en, E = key => key.slice(key.indexOf('\u0003') + 1);
const keep = (en, tr) => { if (!msgs.has(K(en.b.id, en.s)) && tr.every(x => x.b === en.b)) msgs.set(K(en.b.id, en.s), { blob: en.b.id, offs: [en.o, ...tr.map(x => x.o)] }); };
/* menus first: a table of five pointers to five arrays of strings is surer than five strings in a row, which a menu's own English
   array looks like too */
for (const pass of ['menus', 'messages']) {
    for (const c of blobs) {
        for (let q = 0; q + 20 <= c.bytes.length; q += 4) {
            const ptr = [0, 1, 2, 3, 4].map(k => c.bytes.readUInt32LE(q + 4 * k));
            if (pass === 'messages') {
                /* a message: five strings one after another */
                const str = ptr.map(p => stringAt(p, c));
                if (str.every(x => x !== null) && str.every((x, k) => k === 4 || (str[k + 1].b === x.b && str[k + 1].o === ((x.end + 4) & ~3)))) {
                    /* not the middle of a list: the pointer before it to the string right before it, an English one (EASY, MEDIUM, HARD
                       and the other languages' after them looked like a message from HARD on) */
                    const before = q >= 4 ? stringAt(c.bytes.readUInt32LE(q - 4), c) : null;
                    const mine = !msgs.has(K(str[0].b.id, str[0].s));
                    keep(str[0], str.slice(1));
                    messageAt.add(c.id + ':' + q);
                    /* a set right after another set is a run of messages (EXIT after the sound settings); one inside a list isn't */
                    if (mine && before !== null && before.b === str[0].b && ((before.end + 4) & ~3) === str[0].o && /^[ -~]*$/.test(before.s)) {
                        pendingList.add({ en: K(str[0].b.id, str[0].s), at: c.id + ':' + (q - 20) });
                    }
                }
                continue;
            }
            /* a menu: five arrays of string pointers, each string at the same place in each */
            const arr = ptr.map(p => { for (const b of seen(c)) { const o = p - b.base; if (o >= 0 && o + 12 <= b.bytes.length && o % 4 === 0) return { b, o }; } return null; });
            if (arr.some(x => x === null) || new Set(arr.map(x => x.b.id + ':' + x.o)).size < 5) continue;
            const rows = arr.map(x => { const r = []; for (let k = 0; k < 64 && x.o + 4 * k + 4 <= x.b.bytes.length; k++) { const s = stringAt(x.b.bytes.readUInt32LE(x.o + 4 * k), x.b); if (s === null) break; r.push(s); } return r; });
            const n = Math.min(...rows.map(r => r.length));
            if (n < 3) continue;
            /* five arrays apart: not five places in one list (the level names) */
            const spans = arr.map(x => [x.b.id, x.o, x.o + 4 * n]).sort((p, q) => p[0] - q[0] || p[1] - q[1]);
            if (spans.some((s, k) => k > 0 && s[0] === spans[k - 1][0] && s[1] < spans[k - 1][2])) continue;
            for (let k = 0; k < n; k++) keep(rows[0][k], rows.slice(1).map(r => r[k]));
        }
    }
}
/* Only the words the USA game's code has a language table for (its Lang... tables, each a pointer for each language that the USA's all
   point at its English): their strings, followed through the tables and the arrays and structures of strings they point at. A set whose
   English is one of those, by its letters (the European English is spaced and stopped a little otherwise), is kept. */
/* every C file of the port's game, by path */
const portCFiles = (() => { const all = []; const walk = d => { for (const e of fs.readdirSync(d, { withFileTypes: true })) { const p = path.join(d, e.name); if (e.isDirectory()) walk(p); else if (p.endsWith('.c')) all.push(p); } }; walk(path.join(ROOT, 'port/game')); return all; })();
const cSource = (() => { const all = []; const walk = d => { for (const e of fs.readdirSync(d, { withFileTypes: true })) { const p = path.join(d, e.name); if (e.isDirectory()) walk(p); else if (p.endsWith('.c')) all.push(fs.readFileSync(p, 'utf8')); } }; walk(path.join(ROOT, 'port/game')); return all.join('\n'); })();
const unescape = s => s.replace(/\\n/g, '\n').replace(/\\r/g, '\r').replace(/\\"/g, '"').replace(/\\x([0-9A-Fa-f]{2})/g, (_, h) => String.fromCharCode(parseInt(h, 16))).replace(/\\([0-7]{1,3})/g, (_, o) => String.fromCharCode(parseInt(o, 8))).replace(/\\\\/g, '\\'); /* and octal: "PRESS \374 BUTTON TO SAVE" */
/* a string's definition, with its size or none, to its first zero (some keep the bytes the disc has after it) */
const stringDefs = new Map([...cSource.matchAll(/\b(\w+)\[\w*\]\s*=\s*"((?:[^"\\]|\\.)*)"/g)].map(m => [m[1], unescape(m[2]).split('\0')[0]]));
const bodyOf = name => { const m = cSource.match(new RegExp(`\\b${name}\\s*(?:\\[[^\\]]*\\])*\\s*=\\s*\\{`)); if (!m) return null; let i = m.index + m[0].length, depth = 1, s = i; while (depth > 0 && i < cSource.length) { if (cSource[i] === '{') depth++; else if (cSource[i] === '}') depth--; i++; } return cSource.slice(s, i - 1); };
const langKeys = new Set();
const follow = (name, depth) => {
    if (stringDefs.has(name)) { langKeys.add(stringDefs.get(name)); return; }
    if (depth > 2) return;
    const body = bodyOf(name);
    if (body === null) return;
    for (const m of body.matchAll(/"((?:[^"\\]|\\.)*)"/g)) langKeys.add(unescape(m[1]));
    for (const m of body.matchAll(/&?\s*\(?\s*(?:void\s*\*\s*\)\s*&?)?\s*\b([A-Z]\w+)\b/g)) follow(m[1], depth + 1);
};
for (const m of cSource.matchAll(/\b(Lang\w+|PauseMenuSetsByLang)\s*\[[^\]]*\]\s*=/g)) follow(m[1], 0);
/* and the menus' own words: the strings the title menus, the game's flow and the pause menus define */
for (const file of portCFiles) {
    for (const m of fs.readFileSync(file, 'utf8').matchAll(/\b(\w+)\[\w*\]\s*=\s*"((?:[^"\\]|\\.)*)"/g)) langKeys.add(unescape(m[2]).split('\0')[0]);
}
for (const [name, s] of stringDefs) if (/^PauseText/.test(name)) langKeys.add(s);
/* (archive.c's letters_of: no layout code, \r and two digits; a question mark kept, a question being another word than its row) */
const letters = s => s.replace(/\r\d\d/g, '').toUpperCase().replace(/[^A-Z0-9?]/g, '');
const langLetters = new Set([...langKeys].map(letters).filter(l => l.length > 0));
/* one of the game's words: by its letters, or the USA's with PRESS before it (the European English says LEFT - RIGHT TO CHANGE ARENA
   where the USA's says PRESS LEFT - RIGHT...; archive.c's pal_text matches so too) */
const isKey = s => langLetters.has(letters(s)) || (letters(s).length > 0 && langLetters.has('PRESS' + letters(s)));
console.log(`the words the USA code has language tables for: ${langKeys.size}`);
/* A third kind, after the others: a language table of five pointers each to a string, apart (the title menus' words: each language's
   strings are together, ADVENTURE MODE, BATTLE MODE... then MODE AVENTURE, MODE COMBAT...), where the code's Lang tables point. The
   English is one of the game's words and the other four aren't (a list of the English isn't a translation); a language whose word is
   the English's points at the English (OPTIONS in French). */
{
    let found = 0;
    for (const c of blobs) {
        for (let q = 0; q + 20 <= c.bytes.length; q += 4) {
            const ptr = [0, 1, 2, 3, 4].map(k => c.bytes.readUInt32LE(q + 4 * k));
            if (ptr[0] === ptr[1] && ptr[0] === ptr[2]) continue;
            const str = ptr.map(p => stringAt(p, c));
            if (str.some(x => x === null) || str.some(x => x.b !== str[0].b) || !isKey(str[0].s) || msgs.has(K(str[0].b.id, str[0].s))) continue;
            const others = str.slice(1).filter((x, k) => ptr[k + 1] !== ptr[0]);
            if (others.length < 3 || others.some(x => langKeys.has(x.s) || langLetters.has(letters(x.s)))) continue;
            keep(str[0], str.slice(1));
            found++;
        }
    }
    console.log(`the words in language tables of five strings apart: ${found}`);
}
/* And a fourth: the title menus keep a copy of each menu's panel records for each language, each pointing at its own language's strings
   (MainMenuPlace's records, then the French's...), with a language table of five pointers to the five lists. A list's records are the
   same kinds in the same order in each, so the strings in the same place in each are one word in five languages. The records are the
   European format's (7 words: the type in the first byte, the data at 0x10; modetext.c). */
{
    let found = 0;
    const records = (b, o) => {
        const r = [];
        for (let k = 0; k < 64 && o >= 0 && o + 0x1C <= b.length; k++, o += 0x1C) {
            const w0 = b.readUInt32LE(o), t = w0 & 0xFF;
            if (t < 2 || t > 0x20 || (w0 >>> 24 === 0x80 && ((w0 >>> 16) & 0xFF) >= 0x0A && ((w0 >>> 16) & 0xFF) <= 0x0D)) break;
            r.push({ t, d: b.readUInt32LE(o + 0x10) });
        }
        return r;
    };
    for (const c of blobs) {
        for (let q = 0; q + 20 <= c.bytes.length; q += 4) {
            const ptr = [0, 1, 2, 3, 4].map(k => c.bytes.readUInt32LE(q + 4 * k));
            if (new Set(ptr).size < 3 || ptr.some(p => p - c.base < 0 || p - c.base >= c.bytes.length || (p - c.base) % 4 !== 0)) continue;
            const lists = ptr.map(p => records(c.bytes, p - c.base));
            if (lists[0].length < 2 || lists.some(l => l.length !== lists[0].length || l.some((r, k) => r.t !== lists[0][k].t))) continue;
            for (let k = 0; k < lists[0].length; k++) {
                const str = lists.map(l => stringAt(l[k].d, c));
                if (str.some(x => x === null) || str.some(x => x.b !== str[0].b) || !isKey(str[0].s)) continue;
                /* surer than a run of five strings, which a menu's English list looks like: it takes the word's place */
                msgs.set(K(str[0].b.id, str[0].s), { blob: str[0].b.id, offs: str.map(x => x.o) });
                sure.add(K(str[0].b.id, str[0].s));
                found++;
            }
        }
    }
    console.log(`the words in the title menus' records for each language: ${found}`);
}
/* And a fifth: an array of a few words for each language, one language after another (the difficulties: EASY MEDIUM HARD FACILE NORMAL
   DIFFICILE...; the start line's battle and tournament: the USA's TextDifficulties[lang][3], TextBattleKinds[lang][2]). The English row's
   words are the game's and the others aren't. Where the English row has a word twice (PRESS ü BUTTON TO START, for a battle and a
   tournament) the second is kept as its own, its key the word and \u0001: archive.c's pal_text gives it for a string the game asks the
   second of (pal_text_second). */
{
    let found = 0;
    /* the USA code's own such arrays, [1][n] for its one language: a European one is the same words in the same order, so a run of
       pointers one along (MEDIUM HARD, FACILE NORMAL...) isn't taken for one */
    const usaRows = [...cSource.matchAll(/void\s*\*\s*\w+\[1\]\[(\d+)\]\s*=\s*\{\s*\{([^}]*)\}/g)]
        .map(m => m[2].split(',').map(s => s.trim().replace(/^\(void \*\)/, '').replace(/^&/, '')).filter(Boolean).map(name => stringDefs.get(name)))
        .filter(row => row.every(s => s !== undefined)).map(row => row.map(letters).join('|'));
    for (const c of blobs) {
        for (let q = 0; q + 40 <= c.bytes.length; q += 4) {
            for (const n of [2, 3]) {
                if (q + 20 * n > c.bytes.length) continue;
                const ptr = Array.from({ length: 5 * n }, (_, k) => c.bytes.readUInt32LE(q + 4 * k));
                const str = ptr.map(p => stringAt(p, c));
                if (str.some(x => x === null) || str.some(x => x.b !== str[0].b)) continue;
                const rows = [0, 1, 2, 3, 4].map(L => str.slice(L * n, L * n + n));
                if (!usaRows.includes(rows[0].map(x => letters(x.s)).join('|'))) continue;
                if (!rows[0].every(x => isKey(x.s)) || rows.slice(1).some(r => r.some((x, k) => ptr[rows.indexOf(r) * n + k] !== ptr[k] && isKey(x.s)))) continue;
                if (new Set(ptr).size <= 2 * n) continue; /* (languages share words: FACILE is French and Italian) */
                /* a language table's words are together, the English's first (a run of pointers that happens to start with the game's
                   words and go on to others is anything: MEDIUM's "translations" were DIE, ATTACK, HOLD... the animations' names) */
                const offs = str.map(x => x.o);
                if (Math.max(...offs) - Math.min(...offs) > 0x400 || rows[0].some(x => x.o > Math.min(...rows.slice(1).flat().map(y => y.o)))) continue;
                rows[0].forEach((x, k) => {
                    const before = rows[0].slice(0, k).filter(y => y.s === x.s).length;
                    msgs.set(K(c.id, x.s + '\u0001'.repeat(before)), { blob: c.id, offs: rows.map(r => r[k].o) });
                    sure.add(K(c.id, x.s + '\u0001'.repeat(before)));
                    found++;
                });
            }
        }
    }
    console.log(`the words in arrays of each language's few: ${found} (the USA's arrays: ${usaRows.length})`);
}
/* The game's strings the European English words otherwise (complete each hub to unlock further levels: COMPLETE EACH WARP ROOM TO
   UNLOCK FURTHER LEVELS): each paired with the set whose English has the most of its words, three at least and three in five of them
   all, and the same numbers; archive.c's pal_text gives that set's words for it, last (PalAliases) */
const wordsOf = t => new Set(t.replace(/\r\d\d/g, ' ').toUpperCase().replace(/[^A-Z0-9 \n]/g, ' ').split(/\s+/).filter(w => w.length > 1));
const numbersOf = t => (t.replace(/\r\d\d/g, '').match(/\d+/g) || []).join(',');
const matched = new Set([...msgs.keys()].map(k => letters(E(k))));
const aliases = [];
for (const u of langKeys) {
    const lu = letters(u);
    if (lu.length === 0 || matched.has(lu) || matched.has(lu.replace(/^PRESS/, ''))) continue;
    const wu = wordsOf(u);
    if (wu.size < 4) continue;
    let best = null, second = 0;
    for (const key of msgs.keys()) {
        const en = E(key), we = wordsOf(en);
        if (numbersOf(en) !== numbersOf(u)) continue;
        const both = [...wu].filter(w => we.has(w)).length, score = both / new Set([...wu, ...we]).size;
        if (both < 3) continue;
        if (best === null || score > best.score) { second = best ? best.score : second; best = { key, score }; } else if (score > second) second = score;
    }
    if (best !== null && best.score >= 0.6 && best.score > second) aliases.push({ usa: u, key: best.key });
}
const aliasKeys = new Set(aliases.map(a => a.key));
for (const [key] of [...msgs]) { const en = E(key); if (((!langKeys.has(en) && !isKey(en)) && !aliasKeys.has(key)) || !/[A-Za-z]/.test(en) || letters(en).length < 2) msgs.delete(key); }
/* (and no numbers: <090%>; and two letters or digits at least, P1 the shortest word: a byte or two that happen to read as a letter, ;z or
   N´, matched the name entry's keys, and its J, N, S and Z were drawn as rubbish) */
/* not in the middle of a list of the game's English, nor with German where French or Spanish should be */
for (const [key, v] of [...msgs]) {
    const en = E(key), b = blobs.find(x => x.id === v.blob), tr = v.offs.slice(1).map(o => cstr(b.bytes, o).s);
    const german = s => /[ÄÖÜäöüß]/.test(s.replace(/ü (BUTTON|TASTE)|ü-TASTE|TOUCHE ü|TECLA ü|PULSA ü|TASTO ü|ü/g, ''));
    /* and four languages that start alike where the English doesn't are four of one language's messages, not a translation */
    const first = s => s.trim().split(/[\s|]+/).filter(Boolean)[0] ?? '';
    const alike = tr.every(s => first(s) === first(tr[0])) && first(tr[0]) !== first(en) && first(tr[0]).length > 1;
    if (german(tr[0]) || german(tr[3]) || alike) msgs.delete(key);
}
for (const { en, at } of pendingList) {
    const v = msgs.get(en);
    if (v === undefined || messageAt.has(at) || sure.has(en)) continue;
    const b = blobs.find(x => x.id === v.blob), prev = (() => { let o = v.offs[0] - 2; while (o > 0 && b.bytes[o - 1] !== 0) o--; return cstr(b.bytes, o).s; })();
    if (langKeys.has(prev)) msgs.delete(en); /* (en is the set's key here) */
}
/* and not a list of the game's English names one after another (the level names, the modes'), whose "translations" are the next ones */
for (const [key, v] of [...msgs]) {
    const en = E(key), b = blobs.find(x => x.id === v.blob);
    if (v.offs.slice(1).some(o => { const s = cstr(b.bytes, o).s; return s !== en && langKeys.has(s); })) msgs.delete(key);
}
/* The hub's lock message (COMPLETE ALL CHALLENGES TO UNLOCK THIS LEVEL) is a word out in the European hub: its English runs into the
   French with no zero between them, and its table of five pointers starts at the English, so the French game draws the German, the
   German the English again (a second copy), the Italian a placeholder ("SP COMPLETE ALL...") and the Spanish nothing. The disc has no
   Italian or Spanish for it. So the set: the second, whole English copy; the French where the first English ends; the German; and the
   English for the other two, as nothing in the game drawn in them is better (pal_text gives a language's string even when it's the
   English). */
{
    const LOCK = 'COMPLETE ALL CHALLENGES\nTO UNLOCK THIS LEVEL', hub = blobs.find(b => b.scrambled && b.bytes.includes(LOCK, 0, 'latin1'));
    if (hub !== undefined && langKeys.has(LOCK)) {
        const first = hub.bytes.indexOf(LOCK, 0, 'latin1'), fr = first + LOCK.length;
        const ptr = Buffer.alloc(4);
        ptr.writeUInt32LE(hub.base + first);
        const table = hub.bytes.indexOf(ptr);
        const de = table >= 0 ? hub.bytes.readUInt32LE(table + 4) - hub.base : -1, again = table >= 0 ? hub.bytes.readUInt32LE(table + 8) - hub.base : -1;
        if (hub.bytes[fr] !== 0 && de > 0 && de < hub.bytes.length && again > 0 && again < hub.bytes.length && cstr(hub.bytes, again).s === LOCK &&
            /[A-Z]/.test(cstr(hub.bytes, fr).s) && /[ÄÖÜ]/.test(cstr(hub.bytes, de).s)) {
            msgs.set(K(hub.id, LOCK), { blob: hub.id, offs: [again, fr, de, again, again] });
        } else {
            console.log("the hub's lock message isn't as this expects: it stays English");
        }
    }
}
const palKeys = [...msgs.keys()];
const palStrings = [...msgs.entries()].map(([key, v]) => [E(key), v]);
const palAliases = aliases.filter(a => msgs.has(a.key)).map(a => ({ usa: a.usa, word: palKeys.indexOf(a.key) }));
console.log(`the game's strings worded otherwise in the European English: ${palAliases.length}`);
if (process.env.PAL_ALIASES) for (const a of palAliases) console.log('  ' + JSON.stringify(a.usa) + ' = ' + JSON.stringify(palStrings[a.word][0]));
/* Each set's home: the USA archive entry of the overlay its European file is (the port's overlay whose strings it has most of), the
   engine's (991) or -1 for the program; archive.c's pal_text prefers the set whose home is loaded */
const usaOverlays = [...fs.readFileSync(path.join(ROOT, 'port/platform/overlay_list.h'), 'utf8').matchAll(/OVL\((\w+), (\d+)\)/g)].map(m => ({ name: m[1], entry: +m[2] }));
const homeOf = new Map([[-1, -1], [ENGINE_ENTRY, 991]]);
for (const id of OVERLAY_ENTRIES) {
    const bytes = blobs.find(b => b.id === id).bytes.toString('latin1');
    let best = null;
    for (const o of usaOverlays) {
        const dir = path.join(ROOT, 'port/game/overlays', o.name);
        if (!fs.existsSync(dir)) continue;
        const src = fs.readdirSync(dir).filter(n => n.endsWith('.c')).map(n => fs.readFileSync(path.join(dir, n), 'utf8')).join('\n');
        const strs = [...new Set([...src.matchAll(/"((?:[^"\\]|\\.)*)"/g)].map(m => unescape(m[1]).split('\0')[0]).filter(x => x.length >= 8 && /[A-Z]{3}/.test(x)))];
        const hits = strs.filter(x => bytes.includes(x)).length;
        if (process.env.PAL_HOMES) (globalThis.homeDbg ??= []).push(id + " " + o.name + " " + hits + "/" + strs.length);
        if (best === null || hits > best.hits) best = { entry: o.entry, name: o.name, hits };
    }
    homeOf.set(id, best && best.hits >= 10 ? best.entry : -2);
    if (process.env.PAL_HOMES) console.log(globalThis.homeDbg.filter(x => x.startsWith(id + " ")).filter(x => !x.includes(" 0/")).join("; "));
    console.log(`  European overlay ${id}: ${best && best.hits > 0 ? best.name + ' (' + best.hits + ' strings)' : 'none found'}`);
}
if (process.env.PAL_WORDS_LIST) console.log(palStrings.map(([en]) => en).join(' | '));
console.log(`the words: ${palStrings.length} English strings with their four languages (${palStrings.filter(([, v]) => v.blob === -1).length} in the program, which only a disc image has)`);
if (process.env.PAL_SHOW) for (const [en, v] of palStrings) if (new RegExp(process.env.PAL_SHOW).test(en)) { const b = blobs.find(x => x.id === v.blob); console.log("  [" + v.blob + "] " + JSON.stringify(en) + " -> es " + JSON.stringify(cstr(b.bytes, v.offs[4]).s) + " fr " + JSON.stringify(cstr(b.bytes, v.offs[1]).s)); }
const hasEn = w => palStrings.some(([en]) => en === w), firstOf = w => palStrings.find(([en]) => en === w)[1];
if (!['SELECT A GAME SAVE', 'CONTINUE', 'QUIT GAME', 'EXIT'].every(hasEn)) throw new Error("the European code's words weren't found: " + ['SELECT A GAME SAVE', 'CONTINUE', 'QUIT GAME', 'EXIT'].filter(w => !hasEn(w)).join(', '));
console.log('  CONTINUE ->', firstOf('CONTINUE').offs.slice(1).map(o => cstr(blobs.find(b => b.id === firstOf('CONTINUE').blob).bytes, o).s).join(' | '));

/* a C string literal's insides: octal for what isn't plain (the button icons' \374...) */
/* The warp rooms' screens: the European warp room models have each screen's mesh once for each of its languages (English, Japanese, then
   English, French, German, Italian, Spanish: seven where the USA's have two), so its meshes have other numbers. The game's warp room
   table (the engine's WarpRooms: each room's doors' screen meshes, and its blank screen's map entity) is the European engine's own there;
   the hub draws a room's screen by it (hubcore.c, pal_warp_frame). Found by its rooms' numbers, 0x21 to 0x25, four doors each, and its
   doors' rooms the USA table's. */
const warpFrames = (() => {
    const usaTable = fs.readFileSync(path.join(ROOT, 'port/game/overlays/engine/gameflow.c'), 'utf8');
    const usaDoors = [1, 2, 3, 4, 5].map(r => [...usaTable.match(new RegExp(`WarpRoom${r}Doors\\[4\\] = \\{([^;]*)\\};`))[1].matchAll(/\{\s*(0x[0-9A-F]+),\s*(0x[0-9A-F]+)\s*\}/gi)].map(m => [Number(m[1]), Number(m[2])]));
    const eng = blobs.find(b => b.id === ENGINE_ENTRY), b = eng.bytes, found = [];
    for (let o = 0; o + 100 <= b.length; o += 4) {
        if (![0, 1, 2, 3, 4].every(k => b.readUInt32LE(o + 20 * k) === 0x21 + k && b.readUInt32LE(o + 20 * k + 8) === 4)) continue;
        const rooms = [0, 1, 2, 3, 4].map(k => {
            const doors = b.readUInt32LE(o + 20 * k + 12) - eng.base;
            if (doors < 0 || doors + 32 > b.length) return null;
            const d = [0, 1, 2, 3].map(j => [b.readUInt32LE(doors + 8 * j), b.readUInt32LE(doors + 8 * j + 4)]);
            return d.every(([f], j) => (f & 0xF000) === 0x2000 && d[j][1] === usaDoors[k][j][1]) ? [...d.map(([f]) => f), b.readUInt32LE(o + 20 * k + 16)] : null;
        });
        if (rooms.every(r => r !== null && (r[4] & 0xF000) === 0x5000)) found.push(rooms);
    }
    if (found.length !== 1) throw new Error(`the European warp room table: ${found.length} found, not 1`);
    console.log(`the warp rooms' screens: ${found[0].map(r => r.map(f => f.toString(16)).join(' ')).join(', ')}`);
    return found[0];
})();
const cEscape = t => [...t].map(ch => { const c = ch.charCodeAt(0); return c === 92 ? '\\\\' : c === 34 ? '\\"' : c === 10 ? '\\n' : c === 13 ? '\\r' : c < 0x20 || c > 0x7E ? '\\' + c.toString(8).padStart(3, '0') : ch; }).join('');
const crc = zlib.crc32(palDat) >>> 0, exeCrc = zlib.crc32(palExe) >>> 0;
const kinds = { copy: 'PAL_COPY', font: 'PAL_FONT', interface: 'PAL_INTERFACE', none: 'PAL_NONE', pictures: 'PAL_PICTURES' };
let c = `/* The European disc's (SCES-02834) files as the USA game has them: made by port/pal_table.mjs from both discs, numbers only. Each USA
 * file's place and size in the European CRASHBSH.DAT, and what's done with it (platform/paldata.c; docs/PORT.md, The European disc). */
#include "paldata.h"

const unsigned PalDatSize = ${palDat.length}u;
const unsigned PalDatCrc = 0x${crc.toString(16).toUpperCase().padStart(8, '0')}u;
/* its program file (SCES_028.34), which a word only it has is read from */
const unsigned PalExeSize = ${palExe.length}u;
const unsigned PalExeCrc = 0x${exeCrc.toString(16).toUpperCase().padStart(8, '0')}u;

const PalFile PalFiles[PAL_FILES] = {
`;
for (let e = 0; e < ENTRIES; e += 2) {
    const one = k => map[k] >= 0 ? `{ ${pal[map[k]][0]}, ${pal[map[k]][1]}, ${kinds[kind[k]]} }` : `{ 0, 0, PAL_NONE }`;
    c += `    ${one(e)}, ${one(e + 1)}, /* ${e.toString(16).toUpperCase().padStart(3, '0')} */\n`;
}
c += `};

/* the USA font's glyphs, each the European font's picture of the same letter: the rest of the European ones follow */
const short PalFontOrder[PAL_FONT_GLYPHS] = {
${fontOrder.map(String).join(', ').replace(/(.{1,126})(, |$)/g, '    $1,\n').replace(/,,\n$/, ',\n')}};

/* the USA interface's pictures, each the European interface's: -1 the USA's player tags, which it hasn't (a clear picture this size) */
const short PalInterfaceOrder[PAL_INTERFACE_PICTURES] = {
${ifaceOrder.map(String).join(', ').replace(/(.{1,126})(, |$)/g, '    $1,\n').replace(/,,\n$/, ',\n')}};
const unsigned short PalTagSize[2] = { ${tagSize[0]}, ${tagSize[1]} };

/* the main menu's pictures (082) in the USA's order, each the European's: the rest of the European ones follow (archive.c) */
const short PalPicturesOrder[PAL_PICTURES_COUNT] = {
${picsOrder.map(String).join(', ').replace(/(.{1,126})(, |$)/g, '    $1,\n').replace(/,,\n$/, ',\n')}};
/* and each one's frames where they aren't the European's (0: as they are) */
const signed char PalPicturesFrames[PAL_PICTURES_COUNT] = {
${picsFrames.map(String).join(', ').replace(/(.{1,126})(, |$)/g, '    $1,\n').replace(/,,\n$/, ',\n')}};
/* and for one with a frame for each language, the European English one's picture (-1: none), the others following it */
const short PalPicturesLanguage[PAL_PICTURES_COUNT] = {
${picsLanguage.map(String).join(', ').replace(/(.{1,126})(, |$)/g, '    $1,\n').replace(/,,\n$/, ',\n')}};

/* the European mode text's load address, and each language's roots in its files: each game mode's pause and rules menus (modetext.c) */
const unsigned PalModeTextBase = 0x${textBase.toString(16).toUpperCase()}u;
/* the model banks the European mode text's records name that the USA's numbers otherwise: European, USA */
const short PalModeTextModels[][2] = {
${[...modelMap.entries()].sort((a, c) => a[0] - c[0]).map(([p, u]) => `    { ${p}, ${u} },`).join('\n')}
};
const int PalModeTextModelCount = ${modelMap.size};
const unsigned short PalModeTextRoots[PAL_LANGUAGES][PAL_MODES] = {
${modeRoots.map(r => '    { ' + r.map(x => '0x' + x.toString(16).toUpperCase()).join(', ') + ' },').join('\n')}
};

/* the USA files with a version for each language: the French's, German's, Italian's and Spanish's place and size (the English is PalFiles') */
const PalLanguageFile PalLanguageFiles[] = {
${langFiles.map(f => `    { ${f.e}, ${f.model ? 'PAL_MODEL' : f.words ? 'PAL_WORDS' : f.sound ? 'PAL_SOUND' : 'PAL_TEXT'}, { ${f.v.map(p => `{ ${pal[p][0]}, ${pal[p][1]} }`).join(', ')} } }, /* ${f.e.toString(16).toUpperCase().padStart(3, '0')} */`).join('\n')}
};
const int PalLanguageFileCount = ${langFiles.length};

/* the font's letters past the USA's (its accented ones): page, code (Latin-1, as the European text has them), glyph in the made font */
const PalGlyph PalGlyphs[] = {
${[...accents.values()].map(a => `    { ${a.page}, 0x${a.c.toString(16).toUpperCase()}, ${a.flags}, ${a.g} },`).join('\n')}
};
const int PalGlyphCount = ${accents.size};

/* the game's words: where each English string and its French, German, Italian and Spanish are in the European code: the sector and size
   in the European CRASHBSH.DAT of its engine or overlay, or -1 and its size for its program file, then the five offsets in it
   (paldata.c copies them from the player's disc) */
const PalString PalStrings[] = {
${palStrings.map(([en, v]) => `    { ${v.blob === -1 ? -1 : pal[v.blob][0]}, ${v.blob === -1 ? palExe.length : pal[v.blob][1]}, { ${v.offs.join(', ')} }, ${homeOf.get(v.blob) ?? -2}, ${blobs.find(b => b.id === v.blob).scrambled ? 1 : 0} }, /* ${JSON.stringify(en).slice(1, -1).replace(/\*\//g, '* /').slice(0, 60)} */`).join('\n')}
};
const int PalStringCount = ${palStrings.length};
/* the game's strings the European English words otherwise, and the word that's each one's (archive.c's pal_text, last) */
const PalAlias PalAliases[] = {
${palAliases.map(x => `    { "${cEscape(x.usa)}", ${x.word} },`).join('\n')}
    { 0, -1 },
};
const int PalAliasCount = ${palAliases.length};
/* each warp room's doors' screen meshes and its blank screen's map entity in the European warp room models (hubcore.c, pal_warp_frame) */
const int32_t PalWarpFrames[5][5] = {
${warpFrames.map(r => `    { ${r.map(f => '0x' + f.toString(16).toUpperCase()).join(', ')} },`).join('\n')}
};
`;
fs.writeFileSync(path.join(ROOT, 'port/platform/paltable.c'), c);
console.log(`port/platform/paltable.c: ${ENTRIES} files, the font's ${fontOrder.length} glyphs, the interface's ${ifaceOrder.length} pictures; European CRASHBSH.DAT ${palDat.length} bytes, CRC ${crc.toString(16)}`);
