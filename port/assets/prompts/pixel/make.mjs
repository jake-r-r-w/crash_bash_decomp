#!/usr/bin/env node
/* Makes the pixel prompts' patches (the .bps files beside this; docs/PORT.md, Button prompts): CRASHARKI's pictures of a controller's
 * buttons in the game's own look. Each is the game's own picture of a button with other colours and another letter, so what's kept
 * here is a patch from the game's picture to theirs (port/mods/bps.mjs), and the repo has none of the game's pixels: the game makes each
 * picture from its own font as it runs (platform/prompts.c), and a patch's checksum says whether that's the picture it was made for.
 *
 *   crashbash --data CRASHBSH.DAT --skip-intro --dump-prompts GAME    the font's own pictures, as PNGs in the folder GAME
 *   node port/assets/prompts/pixel/make.mjs GAME ART                  ART: the folder of CRASHARKI's PNGs, as sent
 *
 * A picture is laid in the top left of the font's, as they're drawn (a face button's 30 x 15 in its 32 x 16, a shoulder's 36 x 13
 * in its 64 x 16, the d-pad's 60 x 30 in its 64 x 32), and a patch is of the pictures' bytes: red, green, blue, alpha. */
import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';
import { fileURLToPath } from 'node:url';
import { bps_make } from '../../../mods/bps.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));

/* the patch's name, the font's picture it's made from, and CRASHARKI's picture */
const PICTURES = [
    ['a', 'cross', 'ButtonA'], ['b', 'cross', 'ButtonB'], ['x', 'cross', 'ButtonX'], ['y', 'cross', 'ButtonY'],
    ['a_white', 'cross', 'ButtonA_White'], ['b_white', 'cross', 'ButtonB_White'], ['x_white', 'cross', 'ButtonX_White'],
    ['y_white', 'cross', 'ButtonY_White'],
    ['l', 'l1', 'ButtonL'], ['lb', 'l1', 'ButtonLB'], ['r', 'r1', 'ButtonR'], ['rb', 'r1', 'ButtonRB'],
    /* the d-pads: a dark cross with white arrows and a light one with dark arrows are the two shown (prompts.c); the rest are kept */
    ['dpad_dark', 'dpad', 'ButtonDPadAltBlackWhite'], ['dpad_light', 'dpad', 'ButtonDPadAltWhiteBlack'],
    ['dpad_dark_plain', 'dpad', 'ButtonDPadAltBlack'], ['dpad_light_plain', 'dpad', 'ButtonDPadAltWhite'],
    ['dpad_dark_blank', 'dpad', 'ButtonDPadBlankBlack'], ['dpad_light_blank', 'dpad', 'ButtonDPadBlankWhite'],
    ['dpad_light_four', 'dpad', 'ButtonDPadWhite'],
];

/* a PNG's pixels as red, green, blue, alpha: 8 bits a channel, not interlaced, which these all are */
function png(file) {
    const b = fs.readFileSync(file);
    const idat = [];
    let head = null;

    for (let p = 8; p < b.length;) {
        const n = b.readUInt32BE(p), type = b.toString('latin1', p + 4, p + 8);

        if (type === 'IHDR') {
            head = b.subarray(p + 8, p + 8 + n);
        } else if (type === 'IDAT') {
            idat.push(b.subarray(p + 8, p + 8 + n));
        }
        p += 12 + n;
    }
    const w = head.readUInt32BE(0), h = head.readUInt32BE(4);

    if (head[8] !== 8 || head[9] !== 6 || head[12] !== 0) {
        throw new Error(`${file}: not 8-bit RGBA`);
    }
    const raw = zlib.inflateSync(Buffer.concat(idat)), row = w * 4, px = Buffer.alloc(row * h);

    for (let y = 0; y < h; y++) {
        const filter = raw[y * (row + 1)];

        for (let x = 0; x < row; x++) {
            const left = x >= 4 ? px[y * row + x - 4] : 0, up = y > 0 ? px[(y - 1) * row + x] : 0, corner = x >= 4 && y > 0 ? px[(y - 1) * row + x - 4] : 0;
            let v = raw[y * (row + 1) + 1 + x];

            if (filter === 1) {
                v += left;
            } else if (filter === 2) {
                v += up;
            } else if (filter === 3) {
                v += (left + up) >> 1;
            } else if (filter === 4) {
                const p = left + up - corner, a = Math.abs(p - left), u = Math.abs(p - up), c = Math.abs(p - corner);

                v += a <= u && a <= c ? left : u <= c ? up : corner;
            }
            px[y * row + x] = v & 255;
        }
    }
    return { w, h, px };
}

const [game, art] = process.argv.slice(2);

if (art == null) {
    console.log('node port/assets/prompts/pixel/make.mjs GAME ART   (GAME: the folder crashbash --dump-prompts wrote; ART: CRASHARKI's PNGs)');
    process.exit(2);
}
for (const [name, from, theirs] of PICTURES) {
    const source = png(path.join(game, `${from}.png`)), picture = png(path.join(art, `CrashBash-${theirs}.png`));
    const target = Buffer.alloc(source.px.length);
    let soft = 0;

    if (picture.w > source.w || picture.h > source.h) {
        throw new Error(`${theirs} is bigger than the font's ${from}`);
    }
    for (let y = 0; y < picture.h; y++) {
        for (let x = 0; x < picture.w; x++) {
            const p = (y * picture.w + x) * 4, t = (y * source.w + x) * 4, alpha = picture.px[p + 3];

            /* the font's pictures are clear or solid, so these are: nothing of a clear pixel is kept */
            soft += alpha !== 0 && alpha !== 255;
            if (alpha >= 128) {
                picture.px.copy(target, t, p, p + 3);
                target[t + 3] = 255;
            }
        }
    }
    const { patch, own } = bps_make(source.px, target);

    fs.writeFileSync(path.join(HERE, `${name}.bps`), patch);
    console.log(`${name}.bps: ${theirs} from the font's ${from}, ${patch.length} bytes, ${own} of them the new picture's${soft ? `, ${soft} half-clear pixels made clear or solid` : ''}`);
}
