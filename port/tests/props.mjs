// Props for a test's hero pack (docs/HERO_PACKS.md, Props of its own): plain shapes made here, one GLB a kind, standing on y 0 and facing +z,
// each of a size of its own so the game's fitting is tested too. The dino's has a clip of its own (RUN), and the keg a texture.
import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';

const add = (a, b) => a.map((x, i) => x + b[i]);

function shape() {
    const pos = [], col = [], uv = [], idx = [], bone = [];
    const quad = (a, b, c, d, colour, node) => {
        const n = pos.length;

        pos.push(a, b, c, d);
        uv.push([0, 1], [1, 1], [1, 0], [0, 0]);
        for (let i = 0; i < 4; i++) {
            col.push(colour);
            bone.push(node);
        }
        idx.push(n, n + 1, n + 2, n, n + 2, n + 3);
    };

    return {
        pos, col, uv, idx, bone,
        /* a box from lo to hi */
        box(lo, hi, colour, node = 0) {
            const [x, y, z] = lo, [X, Y, Z] = hi;

            quad([x, y, Z], [X, y, Z], [X, Y, Z], [x, Y, Z], colour, node);
            quad([X, y, z], [x, y, z], [x, Y, z], [X, Y, z], colour, node);
            quad([X, y, Z], [X, y, z], [X, Y, z], [X, Y, Z], colour, node);
            quad([x, y, z], [x, y, Z], [x, Y, Z], [x, Y, z], colour, node);
            quad([x, Y, Z], [X, Y, Z], [X, Y, z], [x, Y, z], colour, node);
            quad([x, y, z], [X, y, z], [X, y, Z], [x, y, Z], colour, node);
        },
        /* a barrel along an axis (0 x, 1 y, 2 z) from at, long, its radii at its ends r0 and r1 */
        tube(at, axis, long, r0, r1, colour, node = 0, sides = 10) {
            const u = (axis + 1) % 3, v = (axis + 2) % 3;
            const ring = (t, r, a) => {
                const p = [0, 0, 0];

                p[axis] = t, p[u] = r * Math.cos(a), p[v] = r * Math.sin(a);
                return add(at, p);
            };

            for (let i = 0; i < sides; i++) {
                const a = (i / sides) * 2 * Math.PI, b = ((i + 1) / sides) * 2 * Math.PI;

                quad(ring(0, r0, a), ring(0, r0, b), ring(long, r1, b), ring(long, r1, a), colour, node);
                quad(ring(long, 0, a), ring(long, r1, a), ring(long, r1, b), ring(long, 0, b), colour, node);
                quad(ring(0, 0, a), ring(0, r0, b), ring(0, r0, a), ring(0, 0, b), colour, node);
            }
        },
    };
}

/* (zlib.crc32 is newer than the Linux container's Node) */
function crc32(bytes) {
    let c = ~0;

    for (const b of bytes) {
        c ^= b;
        for (let k = 0; k < 8; k++) {
            c = (c >>> 1) ^ (c & 1 ? 0xEDB88320 : 0);
        }
    }
    return ~c >>> 0;
}

function png(w, h, at) {
    const raw = Buffer.alloc((w * 3 + 1) * h);
    const chunk = (type, data) => {
        const b = Buffer.alloc(12 + data.length);

        b.writeUInt32BE(data.length, 0);
        b.write(type, 4);
        data.copy(b, 8);
        b.writeUInt32BE(crc32(b.subarray(4, 8 + data.length)), 8 + data.length);
        return b;
    };
    const head = Buffer.alloc(13);

    for (let y = 0; y < h; y++) {
        for (let x = 0; x < w; x++) {
            Buffer.from(at(x, y)).copy(raw, y * (w * 3 + 1) + 1 + x * 3);
        }
    }
    head.writeUInt32BE(w, 0);
    head.writeUInt32BE(h, 4);
    head[8] = 8, head[9] = 2;
    return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]);
}

/* A shape as a GLB: nodes its bones (each {at, parent}; the corners' `bone` which), clips [{name, node, time, turn}] turning them */
function glb(s, { nodes = [{ at: [0, 0, 0] }], clips = [], texture = null } = {}) {
    const views = [], accessors = [], parts = [];
    let bytes = 0;
    const view = (buf) => {
        const pad = Buffer.alloc((4 - (buf.length % 4)) % 4);

        views.push({ buffer: 0, byteOffset: bytes, byteLength: buf.length });
        parts.push(buf, pad);
        bytes += buf.length + pad.length;
        return views.length - 1;
    };
    const floats = (rows, type, more = {}) => {
        accessors.push({ bufferView: view(Buffer.from(new Float32Array(rows.flat()).buffer)), componentType: 5126, count: rows.length, type, ...more });
        return accessors.length - 1;
    };
    const lo = [0, 1, 2].map((i) => Math.min(...s.pos.map((p) => p[i]))), hi = [0, 1, 2].map((i) => Math.max(...s.pos.map((p) => p[i])));
    const attributes = {
        POSITION: floats(s.pos, 'VEC3', { min: lo, max: hi }), TEXCOORD_0: floats(s.uv, 'VEC2'), COLOR_0: floats(s.col, 'VEC3'),
        WEIGHTS_0: floats(s.pos.map(() => [1, 0, 0, 0]), 'VEC4'),
    };
    const json = { asset: { version: '2.0', generator: 'props.mjs' }, scene: 0 };

    accessors.push({ bufferView: view(Buffer.from(s.bone.flatMap((b) => [b, 0, 0, 0]))), componentType: 5121, count: s.pos.length, type: 'VEC4' });
    attributes.JOINTS_0 = accessors.length - 1;
    accessors.push({ bufferView: view(Buffer.from(new Uint16Array(s.idx).buffer)), componentType: 5123, count: s.idx.length, type: 'SCALAR' });
    json.meshes = [{ primitives: [{ attributes, indices: accessors.length - 1, material: 0 }] }];
    json.materials = [{ pbrMetallicRoughness: { metallicFactor: 0 } }];
    if (texture != null) {
        json.images = [{ bufferView: view(texture), mimeType: 'image/png' }];
        json.textures = [{ source: 0 }];
        json.materials[0].pbrMetallicRoughness.baseColorTexture = { index: 0 };
    }
    json.nodes = nodes.map((n, i) => {
        const kids = nodes.flatMap((k, j) => (k.parent === i ? [j] : []));

        return { name: `part${i}`, translation: n.at, ...(kids.length > 0 ? { children: kids } : {}) };
    });
    json.nodes.push({ name: 'prop', mesh: 0, skin: 0 });
    json.scenes = [{ nodes: [0, nodes.length] }];
    json.skins = [{
        joints: nodes.map((_, i) => i), skeleton: 0,
        inverseBindMatrices: floats(nodes.map((n) => {
            let at = n.at, p = n.parent;

            for (; p !== undefined; p = nodes[p].parent) {
                at = add(at, nodes[p].at);
            }
            return [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -at[0], -at[1], -at[2], 1];
        }), 'MAT4'),
    }];
    if (clips.length > 0) {
        json.animations = clips.map((c) => ({
            name: c.name,
            samplers: c.turns.map((t) => ({ input: floats(t.time.map((x) => [x]), 'SCALAR', { min: [t.time[0]], max: [t.time.at(-1)] }), output: floats(t.turn, 'VEC4') })),
            channels: c.turns.map((t, i) => ({ sampler: i, target: { node: t.node, path: 'rotation' } })),
        }));
    }
    json.buffers = [{ byteLength: bytes }];
    json.bufferViews = views;
    json.accessors = accessors;
    let text = JSON.stringify(json);
    text += ' '.repeat((4 - (Buffer.byteLength(text) % 4)) % 4);
    const head = Buffer.alloc(20), body = Buffer.alloc(8), t = Buffer.from(text);

    head.write('glTF'), head.writeUInt32LE(2, 4), head.writeUInt32LE(28 + t.length + bytes, 8), head.writeUInt32LE(t.length, 12), head.write('JSON', 16);
    body.writeUInt32LE(bytes, 0), body.write('BIN\0', 4);
    return Buffer.concat([head, t, body, ...parts]);
}

const PINK = [0.95, 0.25, 0.6], GREEN = [0.2, 0.85, 0.3], YELLOW = [1, 0.85, 0.15], CYAN = [0.2, 0.8, 0.95], DARK = [0.18, 0.18, 0.22], WHITE = [1, 1, 1];

function pogo() {
    const s = shape();

    s.tube([0, 0, 0], 1, 0.25, 0.03, 0.12, YELLOW);
    s.tube([0, 0.25, 0], 1, 1.35, 0.07, 0.07, PINK);
    s.box([-0.35, 0.3, -0.09], [0.35, 0.38, 0.09], GREEN);
    s.box([-0.4, 1.55, -0.05], [0.4, 1.65, 0.05], CYAN);
    return glb(s);
}

function car(wide, long) {
    const s = shape();

    s.box([-wide, 0.15, -long], [wide, 0.3, long], PINK);
    s.box([-wide, 0.3, -long], [-wide + 0.15, 0.6, long], PINK);
    s.box([wide - 0.15, 0.3, -long], [wide, 0.6, long], PINK);
    s.box([-wide, 0.3, long - 0.2], [wide, 0.6, long], YELLOW);
    s.box([-wide, 0.3, -long], [wide, 0.8, -long + 0.15], GREEN);
    for (const x of [-wide - 0.1, wide - 0.1]) {
        for (const z of [-long * 0.65, long * 0.65]) {
            s.tube([x, 0.2, z], 0, 0.2, 0.2, 0.2, DARK);
        }
    }
    return glb(s);
}

function fish() {
    const s = shape();

    s.tube([0, 1, -1], 2, 2.2, 0.5, 0.35, CYAN);
    s.tube([0, 1, 1.2], 2, 0.9, 0.35, 0.05, YELLOW);
    s.box([-0.7, 0.95, -2], [0.7, 1.05, -1], PINK);
    return glb(s);
}

function mallet() {
    const s = shape();

    s.tube([0, 0, 0], 1, 3, 0.12, 0.12, YELLOW);
    s.tube([0, 3.4, -0.9], 2, 1.8, 0.5, 0.5, PINK);
    return glb(s);
}

/* its legs parts of their own, swung by its clip RUN */
function dino() {
    const s = shape(), nodes = [{ at: [0, 0, 0] }], turns = [];

    s.box([-0.5, 0.8, -1], [0.5, 1.7, 1], GREEN);
    s.box([-0.3, 1.5, 0.8], [0.3, 2.7, 1.3], GREEN);
    s.box([-0.35, 2.3, 1], [0.35, 2.8, 2], PINK);
    s.tube([0, 1.3, -1], 2, -1.2, 0.35, 0.05, YELLOW);
    for (const [x, z] of [[-0.4, 0.7], [0.4, 0.7], [-0.4, -0.7], [0.4, -0.7]]) {
        const a = x * z > 0 ? 0.35 : -0.35;

        nodes.push({ at: [x, 0.9, z], parent: 0 });
        s.box([x - 0.18, 0, z - 0.2], [x + 0.18, 0.9, z + 0.2], CYAN, nodes.length - 1);
        turns.push({ node: nodes.length - 1, time: [0, 0.25, 0.5], turn: [a, -a, a].map((r) => [Math.sin(r), 0, 0, Math.cos(r)]) });
    }
    return glb(s, { nodes, clips: [{ name: 'RUN', turns }] });
}

function keg() {
    const s = shape();

    s.tube([0, 0, 0], 1, 1, 0.55, 0.55, WHITE, 0, 14);
    return glb(s, { texture: png(32, 32, (x, y) => ((x >> 3) + (y >> 3)) % 2 ? [240, 60, 150] : [250, 220, 40]) });
}

export const PROPS = { pogo, ball: () => car(1.3, 1.3), race: () => car(0.8, 1.4), splash: fish, mallet, dino, kegs: keg };

/* A mod made in `to` with a copy of pack `from`'s hero (heroes/ID) and all seven props; its hero.json changed by `change` */
export function pack_with_props(from, id, to, change = () => {}) {
    const folder = path.join(to, 'heroes', id);
    fs.mkdirSync(folder, { recursive: true });
    for (const f of fs.readdirSync(from)) {
        fs.copyFileSync(path.join(from, f), path.join(folder, f));
    }
    const at = path.join(folder, 'hero.json'), hero = JSON.parse(fs.readFileSync(at, 'utf8'));

    hero.id = id;
    change(hero);
    fs.writeFileSync(at, JSON.stringify(hero, null, 2));
    fs.writeFileSync(path.join(to, 'mod.json'), JSON.stringify({ name: 'Own props', author: 'Crash Bash PC', version: '1.0' }));
    for (const [kind, make] of Object.entries(PROPS)) {
        fs.writeFileSync(path.join(folder, `prop_${kind}.glb`), make());
    }
}
