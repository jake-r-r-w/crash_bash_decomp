#!/usr/bin/env node
/* The remaster's look in motion, measured (docs/REMASTER_QA.md). Host Node, nothing to install.
 *
 * A still shot can't show flashing, and every earlier check of the remaster was stills taken flat out at 30 pictures a second. This
 * plays a scene at 60, saves the pictures of consecutive vblanks (every picture a player at 60 sees: a game frame and the one drawn
 * between it and the last), once with the remaster on and once with the game's own look at the same vblanks (a test run plays the
 * same either way), and scores both:
 *   flash   blocks of the picture (8 x 8 pixels) that change for one or two pictures and come back: a thing drawn in the wrong place
 *           for a picture, a fire that's another shape every frame. In 1/10000 of the picture, a picture.
 *   strobe  the share of the picture that goes back and forth from each picture to the next (something that's one thing on a game
 *           frame and another on the picture between).
 *   held    the share of what moves that only moves on every other picture: a thing the pictures between leave where it was.
 * The game's own look is the measure: it has explosions and fast things too, and what it scores is what the remaster may.
 * The remaster's wind, water and fires' flicker go by the pictures drawn in these runs, not the clock (CRASHBASH_GFX_CLOCK, gfx.c): a
 * shot takes a third of a second, and by the clock they ran 18 times too fast. So a run's pictures are what a player at that rate
 * sees, and the same every time: a number that moves is the code's doing.
 *
 *   node port/tests/remasterqa.mjs list
 *   node port/tests/remasterqa.mjs check SCENE... | --all      capture, score, and say which are worse than the baseline or newly
 *                                                              failing (exit 1 if any is; --strict: if any fails at all)
 *   node port/tests/remasterqa.mjs capture SCENE... | --all    only the pictures
 *   node port/tests/remasterqa.mjs score SCENE... | --all      only the scores, of pictures already there
 *   node port/tests/remasterqa.mjs follow SCENE... [--hero N]  every hero close up over 4.3 seconds, the remaster's row over the
 *                                                              game's own at the same moments (out/SCENE_heroes.png; with --hero,
 *                                                              all 32 pictures of that one, out/SCENE_hero_N.png; --kept: of the
 *                                                              pictures already there)
 *                                                              and how each was posed, a line a frame, in
 *                                                              cap/SCENE_follow_r/pose-N.txt (pose.c's CRASHBASH_REMASTER_POSELOG:
 *                                                              a hero the pose gave up on is a line ending 0)
 *   node port/tests/remasterqa.mjs strip SCENE X Y W H [--from N] [--count 16] [--scale 2]
 *                                                              a part of the picture over consecutive vblanks, the remaster's row
 *                                                              over the game's: how a prop moves
 *   node port/tests/remasterqa.mjs baseline                    put every scored scene's numbers in remasterqa-baseline.json (the
 *                                                              scenes scored change, the rest stay: a line a scene)
 * A SCENE is a name from list, or part of one ("pogo" is every Pogo level and its crystal arena).
 * Options: --exe FILE (this checkout's windows-clang build), --fps N (60), --first N (the scene's own), --frames N (64; more is more
 * runs, 64 pictures each), --every N (1; 2 with --fps 30, which draws a picture every other vblank: the game's frames alone),
 * --render W H (the pictures' size; the window stays 1720 x 720), --heroes "A B C D", --no-game (not the game's own look again),
 * --jobs N (3), --out DIR (build/port/remasterqa), --shared-cache (the player's own remaster folder: only for a build whose
 * reader's source is the player's build's), --keep-going (score what's there if a capture fails).
 *
 * What it writes, under --out: cap/SCENE_r and cap/SCENE_g (the pictures and each run's log), and out/SCENE.json (the scores and
 * where each flash is), SCENE_events.png (the biggest flashes, a row each: the remaster before, during and after, then the game's
 * own at the same three vblanks), SCENE_pair.png (the whole picture at three times, the remaster beside the game's own),
 * SCENE_strobe.png (what strobes, blue, and what's held, red, over the remaster's picture and the game's).
 *
 * Several checkouts can run this at once (worktrees, each a session fixing one thing): at most CRASHBASH_QA_SLOTS (3) copies of the
 * game run on this PC between them all, by lock files in the temporary folder, and each checkout has its own user folder
 * (build/port/remasterqa/user) with a copy of the models the player's build keeps ready: a change to the reader's source makes
 * them again, and two builds on one folder would each throw the other's away. Windows open on a desktop nobody sees (CRASHBASH_DESKTOP=hidden,
 * platform/desktop.c), whatever CRASHBASH_DESKTOP was: CRASHBASH_TEST_DESKTOP=1 for a virtual desktop instead, or empty for the one that's up. */
import { spawn, execFileSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import zlib from 'node:zlib';
import { fileURLToPath } from 'node:url';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const B = 8;                 /* a block's side, in pixels */
const FLASH_FAR = 14, FLASH_BACK = 6; /* a flash: this far from the pictures either side, which are this near each other */
const PER_RUN = 64;          /* main.c's MAX_SHOTS */

const NAMES = ['jungle_bash', 'space_bash', 'snow_bash', 'drain_bash', 'papu_pummel', 'swamp_fox', 'desert_fox', 'jungle_fox', 'metal_fox',
    'big_bad_fox', 'pogo_painter', 'pogo_a_gogo', 'el_pogo_loco', 'pogo_padlock', 'crashball', 'beach_ball', 'n_ballism', 'sky_balls',
    'tilt_panic', 'polar_panic', 'melt_panic', 'manic_panic', 'bearminator', 'dot_dash', 'toxic_dash', 'splash_dash', 'dantes_dash',
    'ring_ding', 'dragon_drop', 'mallet_mash', 'keg_kaboom', 'oxide_ride', 'tie_breaker'];
/* the levels with a crystal arena (the bosses and the tie-breaker have none) */
const CRYSTAL = new Set([0, 1, 2, 3, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 23, 24, 25, 26, 27, 28, 29, 30]);

function scenes() {
    const all = [];
    for (let m = 0; m <= 32; m++) {
        const name = String(m).padStart(2, '0') + '_' + NAMES[m];
        all.push({ name, args: ['--mode', '' + m], heroes: '1 3 5 7', first: 700 });
        if (CRYSTAL.has(m)) {
            /* a crystal arena: the challenge's flag, and its two questions answered */
            all.push({ name: name + '_crystal', args: ['--mode', '' + m, '--level-flags', '80', '--press', '300', '4000', '--press', '360', '4000'], heroes: '2 4 6 8', first: 900 });
        }
    }
    for (let m = 33; m <= 36; m++) {
        all.push({ name: m + '_warp_room_' + (m - 32), args: ['--mode', '' + m], heroes: '1 3 5 7', first: 500 });
    }
    all.push({ name: '37_credits', args: ['--mode', '37'], heroes: '1 3 5 7', first: 500 });
    all.push({ name: '40_titles', args: [], heroes: '1 3 5 7', first: 500 });
    all.push({ name: '43_podium', args: ['--mode', '43'], heroes: null, first: 400 });
    for (let m = 100; m <= 115; m++) {
        all.push({ name: m + '_cutscene', args: ['--mode', '' + m], heroes: null, first: 500 });
    }
    return all;
}

function option(args, name, fallback) {
    const i = args.indexOf(name);

    return i < 0 ? fallback : args[i + 1];
}

/* ---- pictures ---- */

function read_png(file) {
    const b = fs.readFileSync(file), idat = [];
    let p = 8, w = 0, h = 0, kind = 0;

    while (p + 8 <= b.length) {
        const len = b.readUInt32BE(p), name = b.toString('latin1', p + 4, p + 8);

        if (name === 'IHDR') {
            w = b.readUInt32BE(p + 8);
            h = b.readUInt32BE(p + 12);
            kind = b[p + 17];
            if (b[p + 16] !== 8 || b[p + 20] !== 0 || (kind !== 2 && kind !== 6)) {
                throw new Error(file + ': not an 8-bit RGB or RGBA picture');
            }
        } else if (name === 'IDAT') {
            idat.push(b.subarray(p + 8, p + 8 + len));
        }
        p += 12 + len;
    }
    const n = kind === 6 ? 4 : 3, row = w * n, raw = zlib.inflateSync(Buffer.concat(idat)), rgb = Buffer.alloc(w * h * 3);
    let prev = Buffer.alloc(row);

    for (let y = 0; y < h; y++) {
        const at = y * (row + 1), cur = raw.subarray(at + 1, at + 1 + row);

        switch (raw[at]) {
        case 1:
            for (let i = n; i < row; i++) cur[i] = (cur[i] + cur[i - n]) & 255;
            break;
        case 2:
            for (let i = 0; i < row; i++) cur[i] = (cur[i] + prev[i]) & 255;
            break;
        case 3:
            for (let i = 0; i < row; i++) cur[i] = (cur[i] + (((i >= n ? cur[i - n] : 0) + prev[i]) >> 1)) & 255;
            break;
        case 4:
            for (let i = 0; i < row; i++) {
                const a = i >= n ? cur[i - n] : 0, up = prev[i], c = i >= n ? prev[i - n] : 0, pa = Math.abs(up - c), pb = Math.abs(a - c), pc = Math.abs(a + up - 2 * c);

                cur[i] = (cur[i] + (pa <= pb && pa <= pc ? a : pb <= pc ? up : c)) & 255;
            }
            break;
        default:
            break;
        }
        for (let x = 0, o = y * w * 3; x < w; x++, o += 3) {
            rgb[o] = cur[x * n];
            rgb[o + 1] = cur[x * n + 1];
            rgb[o + 2] = cur[x * n + 2];
        }
        prev = cur;
    }
    return { w, h, rgb };
}

const CRC = (() => {
    const t = new Uint32Array(256);

    for (let n = 0; n < 256; n++) {
        let c = n;

        for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1;
        t[n] = c >>> 0;
    }
    return t;
})();

function crc32(buf) {
    let c = 0xFFFFFFFF;

    for (let i = 0; i < buf.length; i++) c = CRC[(c ^ buf[i]) & 255] ^ (c >>> 8);
    return (c ^ 0xFFFFFFFF) >>> 0;
}

function write_png(file, img) {
    const { w, h, rgb } = img, raw = Buffer.alloc((w * 3 + 1) * h), head = Buffer.alloc(13);
    const chunk = (name, data) => {
        const out = Buffer.alloc(12 + data.length);

        out.writeUInt32BE(data.length, 0);
        out.write(name, 4, 'latin1');
        data.copy(out, 8);
        out.writeUInt32BE(crc32(out.subarray(4, 8 + data.length)), 8 + data.length);
        return out;
    };

    for (let y = 0; y < h; y++) {
        rgb.copy(raw, y * (w * 3 + 1) + 1, y * w * 3, (y + 1) * w * 3);
    }
    head.writeUInt32BE(w, 0);
    head.writeUInt32BE(h, 4);
    head[8] = 8;
    head[9] = 2;
    fs.writeFileSync(file, Buffer.concat([Buffer.from([0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A]), chunk('IHDR', head),
        chunk('IDAT', zlib.deflateSync(raw, { level: 6 })), chunk('IEND', Buffer.alloc(0))]));
}

function blank(w, h, r, g, b) {
    const rgb = Buffer.alloc(w * h * 3);

    for (let i = 0; i < w * h; i++) {
        rgb[i * 3] = r;
        rgb[i * 3 + 1] = g;
        rgb[i * 3 + 2] = b;
    }
    return { w, h, rgb };
}

/* A part of a picture (x, y, w, h, kept inside it) made dw x dh: the nearest pixel going up in size, the mean of what's under each going down */
function part(img, x, y, w, h, dw, dh) {
    const out = Buffer.alloc(dw * dh * 3);

    for (let j = 0; j < dh; j++) {
        const y0 = y + Math.floor(j * h / dh), y1 = Math.max(y0 + 1, y + Math.floor((j + 1) * h / dh));

        for (let i = 0; i < dw; i++) {
            const x0 = x + Math.floor(i * w / dw), x1 = Math.max(x0 + 1, x + Math.floor((i + 1) * w / dw));
            let r = 0, g = 0, b = 0, n = 0;

            for (let yy = y0; yy < y1; yy++) {
                for (let xx = x0; xx < x1; xx++) {
                    if (xx >= 0 && yy >= 0 && xx < img.w && yy < img.h) {
                        const o = (yy * img.w + xx) * 3;

                        r += img.rgb[o];
                        g += img.rgb[o + 1];
                        b += img.rgb[o + 2];
                        n++;
                    }
                }
            }
            if (n > 0) {
                out[(j * dw + i) * 3] = r / n;
                out[(j * dw + i) * 3 + 1] = g / n;
                out[(j * dw + i) * 3 + 2] = b / n;
            }
        }
    }
    return { w: dw, h: dh, rgb: out };
}

function paste(to, img, x, y) {
    for (let j = 0; j < img.h && y + j < to.h; j++) {
        img.rgb.copy(to.rgb, ((y + j) * to.w + x) * 3, j * img.w * 3, (j * img.w + Math.min(img.w, to.w - x)) * 3);
    }
}

/* Blocks marked (a mask a block each, 0: none) in a colour over a picture, dimmed first */
function marked(img, masks) {
    const out = { w: img.w, h: img.h, rgb: Buffer.from(img.rgb) }, sw = Math.floor(img.w / B), sh = Math.floor(img.h / B);

    for (let i = 0; i < out.rgb.length; i++) out.rgb[i] = out.rgb[i] * 2 / 3;
    for (const { mask, colour, much } of masks) {
        for (let by = 0; by < sh; by++) {
            for (let bx = 0; bx < sw; bx++) {
                if (!mask[by * sw + bx]) continue;
                for (let y = by * B; y < by * B + B; y++) {
                    for (let x = bx * B; x < bx * B + B; x++) {
                        const o = (y * img.w + x) * 3;

                        for (let c = 0; c < 3; c++) out.rgb[o + c] = out.rgb[o + c] * (1 - much) + colour[c] * much;
                    }
                }
            }
        }
    }
    return out;
}

/* ---- scores ---- */

/* A picture's blocks: the mean of each colour */
function blocks_of(img) {
    const sw = Math.floor(img.w / B), sh = Math.floor(img.h / B), out = new Float32Array(sw * sh * 3);

    for (let by = 0; by < sh; by++) {
        for (let y = by * B; y < by * B + B; y++) {
            let o = (y * img.w) * 3;

            for (let bx = 0; bx < sw; bx++) {
                let r = 0, g = 0, b = 0;

                for (let x = 0; x < B; x++, o += 3) {
                    r += img.rgb[o];
                    g += img.rgb[o + 1];
                    b += img.rgb[o + 2];
                }
                out[(by * sw + bx) * 3] += r;
                out[(by * sw + bx) * 3 + 1] += g;
                out[(by * sw + bx) * 3 + 2] += b;
            }
        }
    }
    for (let i = 0; i < out.length; i++) out[i] /= B * B;
    return out;
}

function far(a, b, i) {
    return Math.max(Math.abs(a[i * 3] - b[i * 3]), Math.abs(a[i * 3 + 1] - b[i * 3 + 1]), Math.abs(a[i * 3 + 2] - b[i * 3 + 2]));
}

function pictures_in(dir) {
    return fs.existsSync(dir) ? fs.readdirSync(dir).filter(f => /^\d+\.png$/.test(f)).sort().map(f => path.join(dir, f)) : [];
}

function score_run(dir) {
    const files = pictures_in(dir);

    if (files.length < 8) {
        return null;
    }
    const first = read_png(files[0]), sw = Math.floor(first.w / B), sh = Math.floor(first.h / B), cells = sw * sh, n = files.length;
    const bl = files.map((f, i) => blocks_of(i === 0 ? first : read_png(f)));
    const vblank = files.map(f => parseInt(path.basename(f), 10));
    const events = [];
    let flashing = 0, big = 0;

    /* flashes, a picture at a time: one picture long, or two */
    for (let k = 1; k < n - 1; k++) {
        const mask = new Uint8Array(cells);
        let count = 0;

        for (let i = 0; i < cells; i++) {
            if (far(bl[k - 1], bl[k], i) <= FLASH_FAR) continue;
            if ((far(bl[k], bl[k + 1], i) > FLASH_FAR && far(bl[k - 1], bl[k + 1], i) < FLASH_BACK) ||
                (k + 2 < n && far(bl[k + 1], bl[k + 2], i) > FLASH_FAR && far(bl[k - 1], bl[k + 2], i) < FLASH_BACK && far(bl[k], bl[k + 1], i) < FLASH_BACK)) {
                mask[i] = 1;
                count++;
            }
        }
        flashing += count;
        big += count > 0.003 * cells ? 1 : 0;
        /* each flash as a patch of blocks that touch */
        for (let i = 0; i < cells; i++) {
            if (mask[i] !== 1) continue;
            const stack = [i];
            let size = 0, x0 = sw, y0 = sh, x1 = 0, y1 = 0;

            mask[i] = 2;
            while (stack.length) {
                const c = stack.pop(), cx = c % sw, cy = (c - cx) / sw;

                size++;
                x0 = Math.min(x0, cx); x1 = Math.max(x1, cx + 1); y0 = Math.min(y0, cy); y1 = Math.max(y1, cy + 1);
                for (let dy = -1; dy <= 1; dy++) {
                    for (let dx = -1; dx <= 1; dx++) {
                        const nx = cx + dx, ny = cy + dy;

                        if (nx >= 0 && ny >= 0 && nx < sw && ny < sh && mask[ny * sw + nx] === 1) {
                            mask[ny * sw + nx] = 2;
                            stack.push(ny * sw + nx);
                        }
                    }
                }
            }
            if (size >= 3) {
                events.push({ blocks: size, k, vblank: vblank[k], x: (x0 + x1) * B / 2, y: (y0 + y1) * B / 2, w: (x1 - x0) * B, h: (y1 - y0) * B });
            }
        }
    }
    events.sort((a, b) => b.blocks - a.blocks);

    /* strobing and held blocks, over the whole run, by brightness */
    const strobe = new Uint8Array(cells), held = new Uint8Array(cells), lum = bl.map(b => {
        const l = new Float32Array(cells);

        for (let i = 0; i < cells; i++) l[i] = 0.299 * b[i * 3] + 0.587 * b[i * 3 + 1] + 0.114 * b[i * 3 + 2];
        return l;
    });
    let strobing = 0, power = 0, moving = 0, holding = 0;

    for (let i = 0; i < cells; i++) {
        let a1 = 0, a2 = 0;
        const to = [0, 0], count = [0, 0];

        for (let k = 0; k + 1 < n; k++) {
            a1 += Math.abs(lum[k + 1][i] - lum[k][i]);
            to[vblank[k + 1] & 1] += far(bl[k], bl[k + 1], i);
            count[vblank[k + 1] & 1]++;
        }
        for (let k = 0; k + 2 < n; k++) a2 += Math.abs(lum[k + 2][i] - lum[k][i]);
        a1 /= n - 1;
        a2 /= n - 2;
        if (a1 > 1 && a2 < 0.6 * a1) {
            strobe[i] = 1;
            strobing++;
            power += a1;
        }
        const e = to[0] / Math.max(1, count[0]), o = to[1] / Math.max(1, count[1]);

        if (e + o > 3) {
            moving++;
            if (Math.max(e, o) > 4 * Math.min(e, o) + 0.5) {
                held[i] = 1;
                holding++;
            }
        }
    }
    return { files, vblank, w: first.w, h: first.h, first, strobe, held, events,
        flash: 10000 * flashing / ((n - 2) * cells), big, pictures: n,
        strobe_pc: 100 * strobing / cells, strobe_by: strobing ? power / strobing : 0,
        held_pc: moving ? 100 * holding / moving : 0, moving };
}

/* What a capture's log says went wrong on the way */
function log_trouble(dir) {
    const out = { unread: 0, stays: 0, crash: '' };

    for (const f of fs.existsSync(dir) ? fs.readdirSync(dir).filter(f => f.endsWith('.log')) : []) {
        const text = fs.readFileSync(path.join(dir, f), 'latin1');

        out.unread += (text.match(/isn't read|isn't as expected/g) ?? []).length;
        out.stays += new Set(text.match(/model \d+ entity \d+ stays the game's/g) ?? []).size;
        out.crash = out.crash || (text.match(/^crash: .*$/m) ?? [''])[0];
    }
    return out;
}

/* Why a scene fails, or nothing: against the game's own look at the same vblanks */
function verdict(r, g) {
    const why = [];

    if (r.flash > Math.max(2 * g.flash, g.flash + 3)) why.push(`flashes ${r.flash.toFixed(1)} (the game ${g.flash.toFixed(1)})`);
    if (r.strobe_pc > g.strobe_pc + 0.5) why.push(`${r.strobe_pc.toFixed(1)}% strobes (the game ${g.strobe_pc.toFixed(1)}%)`);
    if (r.moving > 200 && r.held_pc > g.held_pc + 10) why.push(`${r.held_pc.toFixed(0)}% held (the game ${g.held_pc.toFixed(0)}%)`);
    return why;
}

function score_scene(name, out) {
    const r = score_run(path.join(out, 'cap', name + '_r')), g = score_run(path.join(out, 'cap', name + '_g'));

    if (r == null) {
        return null;
    }
    fs.mkdirSync(path.join(out, 'out'), { recursive: true });
    /* the biggest flashes, apart from each other */
    const picked = [];

    for (const e of r.events) {
        if (picked.every(p => Math.abs(p.x - e.x) >= 120 || Math.abs(p.y - e.y) >= 120)) picked.push(e);
        if (picked.length === 5) break;
    }
    if (picked.length) {
        const S = 250, sheet = blank(S * 6 + 5 * 3 + 8, (S + 4) * picked.length, 30, 30, 30);

        picked.forEach((e, row) => {
            const half = Math.max(90, Math.min(170, Math.max(e.w, e.h) / 2 + 50));
            const x = Math.round(Math.max(0, Math.min(r.w - 2 * half, e.x - half))), y = Math.round(Math.max(0, Math.min(r.h - 2 * half, e.y - half)));

            for (let j = 0; j < 3; j++) {
                paste(sheet, part(read_png(r.files[e.k - 1 + j]), x, y, 2 * half, 2 * half, S, S), j * (S + 3), row * (S + 4));
                if (g != null && e.k + 1 < g.files.length) {
                    paste(sheet, part(read_png(g.files[e.k - 1 + j]), x, y, 2 * half, 2 * half, S, S), 3 * (S + 3) + 8 + j * (S + 3), row * (S + 4));
                }
            }
        });
        write_png(path.join(out, 'out', name + '_events.png'), sheet);
    }
    if (g != null) {
        const pw = 860, ph = Math.round(860 * r.h / r.w), sheet = blank(pw * 2 + 4, (ph + 2) * 3, 255, 0, 255);

        [1, r.pictures >> 1, r.pictures - 2].forEach((k, i) => {
            paste(sheet, part(read_png(r.files[k]), 0, 0, r.w, r.h, pw, ph), 0, i * (ph + 2));
            if (k < g.files.length) paste(sheet, part(read_png(g.files[k]), 0, 0, g.w, g.h, pw, ph), pw + 4, i * (ph + 2));
        });
        write_png(path.join(out, 'out', name + '_pair.png'), sheet);
    }
    {
        const pw = 900, ph = Math.round(900 * r.h / r.w), sheet = blank(pw * (g != null ? 2 : 1) + 4, ph, 255, 0, 255);
        const paint = s => part(marked(s.first, [{ mask: s.held, colour: [255, 40, 40], much: 0.6 }, { mask: s.strobe, colour: [40, 80, 255], much: 0.7 }]), 0, 0, s.w, s.h, pw, ph);

        paste(sheet, paint(r), 0, 0);
        if (g != null) paste(sheet, paint(g), pw + 4, 0);
        write_png(path.join(out, 'out', name + '_strobe.png'), sheet);
    }
    const numbers = s => s == null ? null : { flash: +s.flash.toFixed(2), big: s.big, strobe: +s.strobe_pc.toFixed(2), strobe_by: +s.strobe_by.toFixed(2), held: +s.held_pc.toFixed(1), moving: s.moving, pictures: s.pictures };
    const res = { scene: name, remaster: numbers(r), game: numbers(g), fails: g != null ? verdict(r, g) : [], log: log_trouble(path.join(out, 'cap', name + '_r')),
        flashes: picked.map(e => ({ vblank: e.vblank, x: e.x, y: e.y, blocks: e.blocks })) };

    fs.writeFileSync(path.join(out, 'out', name + '.json'), JSON.stringify(res, null, 1));
    return res;
}

/* A scene against the baseline's numbers for it: worse, better or the same, and why. A run's pictures are the same every time
   (the game plays a test run the same, and the remaster's own movement goes by the pictures drawn), so the margins are small:
   they're for a change to the game's play, which moves every number a little. */
function against(res, was) {
    const r = res.remaster, g = res.game ?? { flash: 0, strobe: 0, held: 0 }, why = [];
    let better = 0;

    if (was?.remaster == null) {
        return { worse: [], better: 0 };
    }
    /* (more than it was, and more than the game's own: a scene that stops flashing has more of its movement left to be held, as
       the game's own is, and that isn't worse) */
    if (r.flash > was.remaster.flash * 1.15 + 1 && r.flash > g.flash) why.push(`flash ${was.remaster.flash} -> ${r.flash}`);
    if (r.strobe > was.remaster.strobe + 0.5 && r.strobe > g.strobe) why.push(`strobe ${was.remaster.strobe}% -> ${r.strobe}%`);
    if (r.moving > 200 && r.held > was.remaster.held + 5 && r.held > g.held) why.push(`held ${was.remaster.held}% -> ${r.held}%`);
    better += r.flash < was.remaster.flash * 0.85 - 1 ? 1 : 0;
    better += r.strobe < was.remaster.strobe - 0.5 ? 1 : 0;
    better += r.held < was.remaster.held - 5 ? 1 : 0;
    return { worse: why, better };
}

/* What a scene's line starts with, and whether it fails the run: worse than the baseline, or failing where the baseline has it
   passing (or doesn't have it). One that fails as the baseline says it does is known: it's on the plan, and not this run's doing. */
function state_of(res, was, strict) {
    const { worse, better } = against(res, was);

    if (worse.length) return { tag: 'WORSE', bad: true, worse };
    if (res.fails.length) return was != null && was.fails > 0 && !strict ? { tag: better ? 'known, better' : 'known', bad: false, worse } : { tag: 'FAIL', bad: true, worse };
    return { tag: better ? 'ok, better' : 'ok', bad: false, worse };
}

function line_of(res, was, strict) {
    const r = res.remaster, g = res.game ?? { flash: 0, strobe: 0, held: 0 };
    const state = state_of(res, was, strict);
    const then = (was?.remaster ? `  (was flash ${was.remaster.flash}, strobe ${was.remaster.strobe}, held ${was.remaster.held})` : '') + (state.worse.length ? '\n       worse than the baseline: ' + state.worse.join('; ') : '');

    return `${state.tag.padEnd(13)} ${res.scene.padEnd(28)} flash ${String(r.flash).padStart(6)} / ${String(g.flash).padStart(5)}   strobe ${String(r.strobe).padStart(5)}% / ${String(g.strobe).padStart(4)}%   held ${String(r.held).padStart(4)}% / ${String(g.held).padStart(4)}%` +
        `${res.log.unread || res.log.stays ? `   log: ${res.log.unread} unread, ${res.log.stays} left the game's` : ''}${then}${res.fails.length ? '\n       ' + res.fails.join('; ') : ''}`;
}

/* ---- runs of the game ---- */

function sleep(ms) {
    return new Promise(done => setTimeout(done, ms));
}

/* One of the PC's few places for a copy of the game, held by a file with this process's number: all the checkouts share them */
async function take_slot() {
    const dir = path.join(os.tmpdir(), 'crashbash-qa-slots'), slots = Math.max(1, parseInt(process.env.CRASHBASH_QA_SLOTS ?? '3', 10) || 3);

    fs.mkdirSync(dir, { recursive: true });
    /* (longer than a waiting one's look: a run that has just given a place up lets another checkout's have it, or a long run
       here would hold every place until it's done) */
    await sleep(450 + Math.random() * 450);
    for (;;) {
        for (let i = 0; i < slots; i++) {
            const file = path.join(dir, 'slot-' + i);

            try {
                fs.writeFileSync(file, String(process.pid), { flag: 'wx' });
                return file;
            } catch {
                /* held: by a process that's gone? */
                try {
                    const pid = parseInt(fs.readFileSync(file, 'latin1'), 10);

                    try {
                        process.kill(pid, 0);
                    } catch (e) {
                        if (e.code === 'ESRCH') fs.rmSync(file, { force: true });
                    }
                } catch {
                    /* (taken away between the two looks) */
                }
            }
        }
        await sleep(400);
    }
}

const Held = new Set();

process.on('exit', () => {
    for (const f of Held) fs.rmSync(f, { force: true });
});
process.on('SIGINT', () => process.exit(130));

function main_checkout() {
    try {
        return path.dirname(execFileSync('git', ['rev-parse', '--path-format=absolute', '--git-common-dir'], { cwd: ROOT, encoding: 'utf8' }).trim());
    } catch {
        return ROOT;
    }
}

function setup(args) {
    const out = path.resolve(option(args, '--out', path.join(ROOT, 'build/port/remasterqa')));
    const exe = path.resolve(option(args, '--exe', path.join(ROOT, 'build/port', process.platform === 'win32' ? 'windows-clang/crashbash.exe' : 'linux-clang/crashbash')));
    const main = main_checkout(), env = { ...process.env, CRASHBASH_DESKTOP: process.env.CRASHBASH_TEST_DESKTOP ?? 'hidden', CRASHBASH_REMASTER_WAIT: '1' };
    const data = [path.join(ROOT, 'build/port/windows-clang/data/CRASHBSH.DAT'), path.join(main, 'build/port/windows-clang/data/CRASHBSH.DAT'),
        path.join(ROOT, 'build/disc/files/CRASHBSH/CRASHBSH.DAT'), path.join(main, 'build/disc/files/CRASHBSH/CRASHBSH.DAT')].find(f => fs.existsSync(f));

    if (!fs.existsSync(exe)) {
        throw new Error(`no build at ${exe}: cmake --preset windows-clang && cmake --build --preset windows-clang (docs/PORT.md, Building), or --exe FILE`);
    }
    if (!args.includes('--shared-cache') && process.env.CRASHBASH_USER_FOLDER == null) {
        /* this checkout's own user folder: the player's choice of Nitro-Fueled's folders, and nothing else of theirs */
        const user = path.join(out, 'user'), theirs = path.join(process.env.APPDATA ?? path.join(os.homedir(), '.local/share'), 'CrashBash/CrashBash/remaster/nitro/folders.txt');
        const ours = path.join(user, 'remaster/nitro/folders.txt');

        if (!fs.existsSync(ours)) {
            const kept = path.join(path.dirname(path.dirname(theirs)), 'prepared');

            if (!fs.existsSync(theirs)) {
                throw new Error(`no ${theirs}: choose Nitro-Fueled's folders in the launcher once (REMASTER), or --shared-cache`);
            }
            fs.mkdirSync(path.dirname(ours), { recursive: true });
            /* and a copy of the models the player's build has kept ready: this build's own if its reader is the same, and if not it
               makes its own again in their place, which it mustn't do to the player's */
            if (fs.existsSync(kept) && !fs.existsSync(path.join(user, 'remaster/prepared'))) {
                console.error(`copying the prepared models to ${path.join(user, 'remaster/prepared')} (once)`);
                fs.cpSync(kept, path.join(user, 'remaster/prepared'), { recursive: true });
            }
            fs.copyFileSync(theirs, ours);
        }
        env.CRASHBASH_USER_FOLDER = user;
    }
    return { out, exe, env, data };
}

function run_game(set, args, log, extra) {
    return new Promise(done => {
        const fd = fs.openSync(log, 'w');
        const child = spawn(set.exe, [...(set.data ? ['--data', set.data] : []), ...args], { cwd: ROOT, stdio: ['ignore', fd, fd], env: { ...set.env, ...extra } });
        const timer = setTimeout(() => child.kill(), 300000);

        child.on('exit', code => {
            clearTimeout(timer);
            fs.closeSync(fd);
            done(code);
        });
        child.on('error', () => {
            clearTimeout(timer);
            fs.closeSync(fd);
            done(-1);
        });
    });
}

/* One look of a scene (the remaster's or the game's own): its pictures, 64 a run */
async function capture(set, scene, remaster, opts) {
    const dir = path.join(set.out, 'cap', scene.name + (opts.tag ?? '') + (remaster ? '_r' : '_g'));
    const first = opts.first ?? scene.first;

    fs.rmSync(dir, { recursive: true, force: true });
    fs.mkdirSync(dir, { recursive: true });
    for (let from = first; from < first + opts.frames * opts.every; from += PER_RUN * opts.every) {
        const count = Math.min(PER_RUN, (first + opts.frames * opts.every - from) / opts.every), shots = [];
        const args = [...scene.args, ...(scene.heroes || opts.heroes ? ['--heroes', ...(opts.heroes ?? scene.heroes).split(' ')] : []), ...(remaster ? ['--remaster'] : []),
            '--skip-intro', '--skip-loading', '--frames', '' + (from + count * opts.every + 4), '--fps', '' + opts.fps, '--vsync', '0', '--antialias', '8', '--upscale', '4',
            '--widescreen', '--window', '1720', '720', ...(opts.render ? ['--render', ...opts.render] : [])];
        let code = -1, got = 0;

        for (let i = 0; i < count; i++) shots.push('--shot', '' + (from + i * opts.every), path.join(dir, String(from + i * opts.every).padStart(5, '0') + '.png'));
        /* (a first run makes this checkout's prepared models, which the test run's watchdog can stop: what's made is kept, so again) */
        for (let tries = 0; tries < 4 && !(code === 0 && got >= count); tries++) {
            const slot = await take_slot();

            Held.add(slot);
            /* (the remaster's wind, water and fire flicker by the pictures drawn, not the clock: a shot takes a third of a second) */
            code = await run_game(set, [...args, ...shots], path.join(dir, `run-${from}.log`), { CRASHBASH_GFX_CLOCK: process.env.CRASHBASH_GFX_CLOCK ?? '' + opts.fps,
                ...(opts.where && remaster ? { CRASHBASH_REMASTER_WHERE: path.join(dir, `where-${from}.txt`), CRASHBASH_REMASTER_POSELOG: path.join(dir, `pose-${from}.txt`) } : {}) });
            fs.rmSync(slot, { force: true });
            Held.delete(slot);
            got = shots.filter((s, i) => i % 3 === 2 && fs.existsSync(s)).length;
        }
        if (!(code === 0 && got >= count)) {
            return `${scene.name}${remaster ? '' : " (the game's own)"}: exit ${code}, ${got} of ${count} pictures (${path.join(dir, `run-${from}.log`)})`;
        }
    }
    return null;
}

/* ---- heroes, followed ---- */

/* 32 of the game's frames, four apart: 4.3 seconds, each picture a frame of the game's own */
const FOLLOW = { fps: 30, every: 8, frames: 32, tag: '_follow', where: true };

/* Where each hero was on the picture, by vblank (remaster.c's CRASHBASH_REMASTER_WHERE) */
function read_where(dir) {
    const by = new Map();

    for (const f of fs.existsSync(dir) ? fs.readdirSync(dir).filter(f => /^where-\d+\.txt$/.test(f)) : []) {
        for (const line of fs.readFileSync(path.join(dir, f), 'utf8').split('\n')) {
            const [vblank, hero, , x, y, h] = line.trim().split(/\s+/).map(Number);

            if (Number.isFinite(h) && h > 0) {
                if (!by.has(hero)) by.set(hero, []);
                by.get(hero).push({ vblank, x, y, h });
            }
        }
    }
    for (const list of by.values()) list.sort((a, b) => a.vblank - b.vblank);
    return by;
}

/* SCENE_heroes.png: every hero close up, eight moments of the time captured, the remaster's row over the game's own at the same
   moments (heroes in the order of their numbers). With a hero's number, SCENE_hero_N.png: every picture of that one. */
function follow_sheet(name, out, only) {
    const dir = path.join(out, 'cap', name + FOLLOW.tag), r = pictures_in(dir + '_r'), g = pictures_in(dir + '_g'), where = read_where(dir + '_r');
    const heroes = [...where.keys()].sort((a, b) => a - b).filter(h => only == null || h === only), S = 180, cols = 8;

    if (!r.length || !heroes.length) {
        return null;
    }
    const picks = only != null ? r.map((f, i) => i) : Array.from({ length: cols }, (v, i) => Math.floor(i * r.length / cols));
    const rows = Math.ceil(picks.length / cols), tall = (g.length ? 2 : 1) * (S + 2) + 6;
    const sheet = blank(cols * (S + 2), heroes.length * rows * tall, 20, 20, 20), file = path.join(out, 'out', name + (only != null ? `_hero_${only}.png` : '_heroes.png'));

    picks.forEach((k, i) => {
        const vblank = parseInt(path.basename(r[k]), 10), ours = read_png(r[k]), theirs = k < g.length ? read_png(g[k]) : null;

        heroes.forEach((hero, n) => {
            const at = where.get(hero).filter(w => w.vblank <= vblank).pop();

            /* (not drawn then: its place in the sheet stays empty) */
            if (at != null && vblank - at.vblank <= 8) {
                const half = Math.round(Math.max(56, Math.min(ours.h / 2, at.h * ours.h * 1.3)));
                const x = Math.round(at.x * ours.w - half), y = Math.round(at.y * ours.h - half);
                const cx = (i % cols) * (S + 2), cy = (n * rows + Math.floor(i / cols)) * tall;

                paste(sheet, part(ours, x, y, 2 * half, 2 * half, S, S), cx, cy);
                if (theirs != null) paste(sheet, part(theirs, x, y, 2 * half, 2 * half, S, S), cx, cy + S + 2);
            }
        });
    });
    fs.mkdirSync(path.join(out, 'out'), { recursive: true });
    write_png(file, sheet);
    return { file, heroes };
}

async function pool(items, jobs, each) {
    let next = 0;

    await Promise.all(Array.from({ length: Math.min(jobs, items.length) }, async () => {
        while (next < items.length) await each(items[next++]);
    }));
}

function chosen(args) {
    const all = scenes(), flags = new Set(['--exe', '--fps', '--first', '--frames', '--every', '--heroes', '--jobs', '--out', '--from', '--count', '--scale']);
    const words = [];

    for (let i = 1; i < args.length; i++) {
        if (args[i] === '--render') i += 2;
        else if (flags.has(args[i])) i++;
        else if (!args[i].startsWith('--')) words.push(args[i]);
    }
    if (args.includes('--all')) {
        return all;
    }
    const picked = all.filter(s => words.some(w => s.name === w || s.name.replace(/^\d+_/, '') === w));

    return picked.length ? picked : all.filter(s => words.some(w => s.name.includes(w)));
}

function baseline() {
    const file = path.join(ROOT, 'port/tests/remasterqa-baseline.json');

    return fs.existsSync(file) ? JSON.parse(fs.readFileSync(file, 'utf8')) : {};
}

async function main() {
    const args = process.argv.slice(2), what = args[0];

    if (what === 'list') {
        for (const s of scenes()) console.log(s.name);
        return 0;
    }
    if (!['check', 'capture', 'score', 'strip', 'follow', 'baseline'].includes(what)) {
        console.log(fs.readFileSync(fileURLToPath(import.meta.url), 'utf8').split('\n').slice(1, 47).join('\n').replace(/^(\/\*| \*)( |$)/gm, '').replace(/ \*\/$/, ''));
        return 2;
    }
    const out = path.resolve(option(args, '--out', path.join(ROOT, 'build/port/remasterqa')));

    if (what === 'baseline') {
        /* (into what's there: a session that scored three scenes changes three lines, and two sessions' changes merge) */
        const all = baseline(), order = scenes().map(s => s.name);
        let changed = 0;

        for (const f of fs.existsSync(path.join(out, 'out')) ? fs.readdirSync(path.join(out, 'out')).filter(f => f.endsWith('.json')).sort() : []) {
            const res = JSON.parse(fs.readFileSync(path.join(out, 'out', f), 'utf8'));

            if (res.scene != null && res.remaster != null && res.game != null) {
                const line = { remaster: res.remaster, game: res.game, fails: res.fails.length };

                changed += JSON.stringify(all[res.scene]) !== JSON.stringify(line) ? 1 : 0;
                all[res.scene] = line;
            }
        }
        const names = Object.keys(all).sort((a, b) => (order.indexOf(a) < 0 ? 1e9 : order.indexOf(a)) - (order.indexOf(b) < 0 ? 1e9 : order.indexOf(b)) || a.localeCompare(b));

        fs.writeFileSync(path.join(ROOT, 'port/tests/remasterqa-baseline.json'), '{\n' + names.map(n => ` ${JSON.stringify(n)}: ${JSON.stringify(all[n])}`).join(',\n') + '\n}\n');
        console.log(`${names.length} scenes in the baseline, ${changed} changed`);
        return 0;
    }
    if (what === 'strip') {
        const [name, x, y, w, h] = args.slice(1, 6), scene = scenes().find(s => s.name === name || s.name.replace(/^\d+_/, '') === name);
        const scale = parseFloat(option(args, '--scale', '2')), count = parseInt(option(args, '--count', '16'), 10);
        const looks = ['_r', '_g'].map(t => pictures_in(path.join(out, 'cap', (scene?.name ?? name) + t))).filter(l => l.length);

        if (!looks.length || [x, y, w, h].some(v => !/^\d+$/.test(v ?? ''))) {
            console.error('strip SCENE X Y W H: a captured scene and a part of its picture');
            return 2;
        }
        const from = Math.max(0, looks[0].findIndex(f => parseInt(path.basename(f), 10) >= parseInt(option(args, '--from', '0'), 10)));
        const cw = Math.round(w * scale), ch = Math.round(h * scale), cols = Math.min(8, count), rows = Math.ceil(count / cols);
        const sheet = blank(cols * (cw + 2), rows * looks.length * (ch + 2), 40, 0, 40);

        for (let i = 0; i < count; i++) {
            looks.forEach((files, l) => {
                if (from + i < files.length) {
                    paste(sheet, part(read_png(files[from + i]), +x, +y, +w, +h, cw, ch), (i % cols) * (cw + 2), (Math.floor(i / cols) * looks.length + l) * (ch + 2));
                }
            });
        }
        fs.mkdirSync(path.join(out, 'out'), { recursive: true });
        write_png(path.join(out, 'out', `${scene?.name ?? name}_strip_${x}_${y}.png`), sheet);
        console.log(path.join(out, 'out', `${scene?.name ?? name}_strip_${x}_${y}.png`) + `: ${count} vblanks from ${path.basename(looks[0][from])}, the remaster's row over the game's`);
        return 0;
    }
    const list = chosen(args);

    if (!list.length) {
        console.error('no such scene: node port/tests/remasterqa.mjs list');
        return 2;
    }
    let failed = 0;
    const trouble = [];

    if (what === 'follow') {
        const only = option(args, '--hero', null), first = option(args, '--first', null);

        if (!args.includes('--kept')) {
            const set = setup(args), render = args.indexOf('--render');
            const opts = { ...FOLLOW, heroes: option(args, '--heroes', null), first: first != null ? parseInt(first, 10) : undefined, render: render >= 0 ? args.slice(render + 1, render + 3) : null };

            await pool(list, parseInt(option(args, '--jobs', '3'), 10), async scene => {
                const bad = await capture(set, scene, true, opts) ?? (args.includes('--no-game') ? null : await capture(set, scene, false, opts));

                if (bad) trouble.push(bad);
            });
            for (const t of trouble) console.error('capture: ' + t);
        }
        for (const scene of list) {
            const made = follow_sheet(scene.name, out, only != null ? parseInt(only, 10) : null);

            console.log(made ? `${made.file}: heroes ${made.heroes.join(' ')}, the remaster's row over the game's` : `     ${scene.name}: no hero's drawn in it`);
        }
        return trouble.length ? 1 : 0;
    }
    if (what !== 'score') {
        const set = setup(args), render = args.indexOf('--render');
        const opts = { every: Math.max(1, parseInt(option(args, '--every', '1'), 10)), fps: parseInt(option(args, '--fps', '60'), 10), frames: parseInt(option(args, '--frames', '' + PER_RUN), 10), heroes: option(args, '--heroes', undefined),
            first: option(args, '--first', null) != null ? parseInt(option(args, '--first'), 10) : undefined, render: render >= 0 ? args.slice(render + 1, render + 3) : null };

        await pool(list, parseInt(option(args, '--jobs', '3'), 10), async scene => {
            const from = Date.now();
            const bad = await capture(set, scene, true, opts) ?? (args.includes('--no-game') ? null : await capture(set, scene, false, opts));

            if (bad) trouble.push(bad);
            console.error(`${scene.name}: ${bad ? 'FAILED' : 'captured'}, ${Math.round((Date.now() - from) / 1000)} s`);
        });
        for (const t of trouble) console.error('capture: ' + t);
        if (trouble.length && !args.includes('--keep-going')) {
            return 1;
        }
    }
    if (what !== 'capture') {
        const was = baseline(), strict = args.includes('--strict');
        let known = 0;

        for (const scene of list) {
            const res = score_scene(scene.name, out);

            if (res == null) {
                console.log(`     ${scene.name}: no pictures`);
                continue;
            }
            failed += state_of(res, was[scene.name], strict).bad ? 1 : 0;
            known += res.fails.length && !state_of(res, was[scene.name], strict).bad ? 1 : 0;
            console.log(line_of(res, was[scene.name], strict));
        }
        console.log(`${failed} of ${list.length} fail${known ? `, ${known} more fail as the baseline has them (docs/REMASTER_QA.md)` : ''}; the sheets are in ${path.join(out, 'out')} (look at them: the numbers only say where)`);
    }
    return failed || trouble.length ? 1 : 0;
}

main().then(code => process.exit(code), e => {
    console.error(e.message);
    process.exit(2);
});
