/* Builds a release of the PC port, ready to publish by hand: node port/package.mjs
 *
 * On Windows it's a zip, and needs TC in the environment for the toolchain (docs/PORT.md, Building). On Linux it's a .tar.gz, made in the
 * port's container: tools/dl node port/package.mjs. It holds the program, its README and the licences, and never the game's data. It checks
 * that: no sample of the game's archive may be in the program, nor this machine's paths. Android's is the APK, signed with the release key:
 * CRASH_BASH_ANDROID_KEY=FOLDER tools/da node port/package.mjs --android. It publishes nothing. */
import { execFileSync } from 'node:child_process';
import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const PORT = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.dirname(PORT);
const ANDROID = process.argv.includes('--android');
const LINUX = process.platform === 'linux';
const PRESET = LINUX ? 'linux-release' : 'windows-release';
const BUILD = path.join(ROOT, 'build/port', PRESET);
const OUT = path.join(ROOT, 'build/port/release');
const DATA = path.join(ROOT, 'build/disc/files/CRASHBSH/CRASHBSH.DAT');
const SAMPLES = 2000;
const SAMPLE_BYTES = 64;

/* Where SDL3 and zlib are, for their licences: the toolchain's on Windows, the container's on Linux (SDL3 built into its image) */
let env = process.env, sdl_dir, zlib_include;
if (LINUX) {
    sdl_dir = '/usr/local';
    zlib_include = '/usr/include';
} else {
    const toolchain = process.env.TC;
    if (!toolchain) {
        throw new Error('Set TC to the toolchain (docs/PORT.md, Building)');
    }
    env = { ...process.env, PATH: `${path.join(toolchain, 'bin')}${path.delimiter}${process.env.PATH}` };
    sdl_dir = path.join(toolchain, 'deps');
    zlib_include = path.join(toolchain, 'deps/include');
}
const run = (cmd, args, cwd = ROOT) => execFileSync(cmd, args, { cwd, env, stdio: ['ignore', 'pipe', 'inherit'] }).toString();

/* What a program may need that a player's machine has: on Windows its own DLLs, never one of the toolchain's (1.5.0 and 1.5.1's hero
   tool needed llvm-mingw's libc++.dll and libunwind.dll, there on this PC's PATH and on no player's: it wouldn't start, 2026-11-26); on
   Linux only what every glibc system has */
const LINUX_SYSTEM_LIBS = /^(libc|libm|libgcc_s|libpthread|libdl|librt|ld-linux-x86-64)\.so(\.\d+)*$/;
function check_imports(file, what) {
    if (LINUX) {
        const needed = [...run('objdump', ['-p', file]).matchAll(/^\s*NEEDED\s+(\S+)/gm)].map(m => m[1]);
        const extra = needed.filter(n => !LINUX_SYSTEM_LIBS.test(n));

        if (extra.length !== 0) {
            throw new Error(`${what} needs ${extra.join(', ')}, which a player's Linux mightn't have`);
        }
        console.log(`${what} needs ${needed.join(', ')}`);
        return;
    }
    const dlls = [...run('llvm-objdump', ['-p', file]).matchAll(/DLL Name: (\S+)/g)].map(m => m[1]);
    const toolchain = [path.join(process.env.TC, 'bin'), path.join(process.env.TC, 'deps/bin')];
    const extra = dlls.filter(d => /^lib/i.test(d) || /^SDL/i.test(d) || toolchain.some(dir => fs.existsSync(path.join(dir, d))));

    if (extra.length !== 0) {
        throw new Error(`${what} needs ${extra.join(', ')}, which only the toolchain has: link it in (-static)`);
    }
    console.log(`${what} needs only Windows' own DLLs (${dlls.length})`);
}

/* What a program mustn't hold: this machine's paths, or any of the game's archive but for its code */
function check_program(program, what) {
    const home = process.env.USERPROFILE ?? process.env.HOME ?? '';

    for (const text of [ROOT, ROOT.replaceAll('\\', '/'), home, home.replaceAll('\\', '/')]) {
        if (text !== '' && text !== '/' && program.includes(text)) {
            throw new Error(`${what} holds this machine's path: ${text}`);
        }
    }
    if (!fs.existsSync(DATA)) {
        console.log(`the game's archive isn't here, so ${what} wasn't checked for it`);
        return;
    }
    const data = fs.readFileSync(DATA);
    /* The code entries (ASSETS.md: 1E7, 2CC to 2D8 and 3DF) are the overlays, whose strings and tables are the decomp's own C and so in
       the program too: the samples are of everything else. Where each entry is comes from the port's copy of the game's table (its size
       a sum since the extra heroes' empty entries were added after the game's 992, which come after all of those). Each runs on to where
       the next entry starts: the rest of its last sector, and a sector after one of them that no entry lists, hold more of the same
       overlay's data, and matched the programs. */
    const table = fs.readFileSync(path.join(PORT, 'game/main/main.c'), 'utf8').match(/file DatIndex\[[^\]]*\] = \{([^}]*)\}/)[1];
    const words = table.replace(/\/\*.*?\*\//gs, '').match(/0x[0-9A-Fa-f]+|\d+/g).map(Number);
    const starts = [...new Set(Array.from({ length: words.length >> 1 }, (_, e) => words[e * 2] * 2048))].sort((a, b) => a - b);
    const next_start = at => starts.find(s => s > at) ?? data.length;
    const code = [0x1E7, ...Array.from({ length: 13 }, (_, i) => 0x2CC + i), 0x3DF]
        .map(e => [words[e * 2] * 2048, Math.max(words[e * 2] * 2048 + words[e * 2 + 1], next_start(words[e * 2] * 2048))]);
    /* Samples are taken inside the files the table lists, not the slack after them: the slack after a small file can hold leftovers of an
       overlay too (after 2D9, the Bash overlay's: 1.7.1's build failed on it once). And a sample that's only numbers counting at a
       steady step (1C 1D 1E 1F as u16s: a model's index list, and a table of the program's) is anyone's, not the game's. */
    const files = Array.from({ length: words.length >> 1 }, (_, e) => [words[e * 2] * 2048, words[e * 2] * 2048 + words[e * 2 + 1]])
        .filter(([from, to]) => to - from >= SAMPLE_BYTES && to <= data.length);
    const counting = b => [2, 4].some(w => {
        const v = i => (w === 2 ? b.readUInt16LE(i) : b.readUInt32LE(i));
        for (let i = 2 * w; i + w <= b.length; i += w) {
            if (v(i) - v(i - w) !== v(w) - v(0)) {
                return false;
            }
        }
        return true;
    });
    let found = 0;

    for (let i = 0; i < SAMPLES; i++) {
        let at;

        do {
            const [from, to] = files[crypto.randomInt(files.length)];

            at = from + crypto.randomInt(to - from - SAMPLE_BYTES + 1);
        } while (code.some(([from, to]) => at + SAMPLE_BYTES > from && at < to));
        const sample = data.subarray(at, at + SAMPLE_BYTES);

        if (new Set(sample).size > 8 && !counting(sample) && program.includes(sample)) {
            found++;
        }
    }
    if (found !== 0) {
        throw new Error(`${found} of ${SAMPLES} samples of the game's archive are in ${what}`);
    }
    console.log(`none of ${SAMPLES} samples of the game's archive, but for its code, are in ${what}`);
}

/* Android's (--android, in tools/da): the APK port/android/build.sh makes, which a release has signed with the release key (tools/da
   passes it from CRASH_BASH_ANDROID_KEY), each kind of processor's program checked as the others' are */
if (ANDROID) {
    if (!process.env.ANDROID_KEYSTORE) {
        throw new Error('An Android release is signed with the release key: CRASH_BASH_ANDROID_KEY=FOLDER tools/da node port/package.mjs --android (docs/PORT.md, Android)');
    }
    run('sh', ['port/android/build.sh']);
    const version = fs.readFileSync(path.join(PORT, 'CMakeLists.txt'), 'utf8').match(/project\(crash_bash_pc VERSION ([0-9.]+)/)[1];
    for (const abi of ['arm64-v8a', 'x86_64']) {
        check_program(fs.readFileSync(path.join(ROOT, 'build/port/android', abi, 'libmain.so')), `libmain.so for ${abi}`);
    }
    const apk = path.join(OUT, `crash-bash-port-${version}-android.apk`);
    fs.mkdirSync(OUT, { recursive: true });
    fs.copyFileSync(path.join(ROOT, 'build/port/android/crashbash.apk'), apk);
    const signer = run(path.join(process.env.ANDROID_BUILD_TOOLS, 'apksigner'), ['verify', '--print-certs', apk]);
    console.log(`signed by: ${signer.split('\n').find(l => /certificate SHA-256 digest/.test(l))?.split(': ').at(-1) ?? 'nothing?'}`);
    const sha = crypto.createHash('sha256').update(fs.readFileSync(apk)).digest('hex');
    fs.writeFileSync(`${apk}.sha256`, `${sha}  ${path.basename(apk)}\n`);
    console.log(`${path.relative(ROOT, apk)}: ${fs.statSync(apk).size} bytes, sha256 ${sha}`);
    process.exit(0);
}

run('cmake', ['--preset', PRESET, ...(LINUX ? [] : [`-DCMAKE_PREFIX_PATH=${sdl_dir}`])], PORT);
run('cmake', ['--build', '--preset', PRESET], PORT);
/* the hero tool (herotool/, docs/HERO_PACKS.md), in its own folder beside the program: the launcher's HERO TOOL starts it */
/* its release presets, as the game's: no debug information, which held this PC's paths and the user's name in 1.5.0 and 1.5.1's tool */
const TOOL = path.join(ROOT, 'herotool'), TOOL_PRESET = LINUX ? 'linux-release' : 'windows-release';
const TOOL_BUILD = path.join(ROOT, 'build/herotool', TOOL_PRESET);
run('cmake', ['--preset', TOOL_PRESET, ...(LINUX ? [] : [`-DCMAKE_PREFIX_PATH=${sdl_dir}`])], TOOL);
run('cmake', ['--build', '--preset', TOOL_PRESET], TOOL);

const program_name = LINUX ? 'crashbash' : 'crashbash.exe';
const exe = path.join(BUILD, program_name);
const version = run(exe, ['--version']).trim().split(' ').at(-1);
const name = `crash-bash-port-${version}-${LINUX ? 'linux' : 'windows'}-x64`;
const dir = path.join(OUT, name);
const eol = text => text.replace(/\r?\n/g, LINUX ? '\n' : '\r\n');

/* What the README says that's the system's own. The oldest glibc it runs on is the newest one any of its imports asks for. */
const glibc = LINUX ? run('objdump', ['-T', exe]).match(/GLIBC_[0-9.]+/g).map(v => v.slice(6))
    .sort((a, b) => a.localeCompare(b, 'en', { numeric: true })).at(-1) : null;
const SYSTEM = LINUX ? {
    SYSTEM: 'Linux',
    PROGRAM: 'crashbash',
    TOOL: 'herotool',
    RUN: './crashbash',
    NEEDS: `It needs 64-bit Linux with glibc ${glibc} or newer and a graphics card with Vulkan.\n` +
        'Asking for the disc image takes a file chooser: a desktop portal, or zenity.',
    SAVES: 'They\'re kept in ~/.local/share/CrashBash/CrashBash, or in\n$XDG_DATA_HOME/CrashBash/CrashBash if that\'s set.\n' +
        'SETTINGS has a DATA page to keep them beside the program instead, in its saves and\nsettings folders, or in any folder you pick.',
} : {
    SYSTEM: 'Windows',
    PROGRAM: 'crashbash.exe',
    TOOL: 'herotool.exe',
    RUN: 'crashbash.exe',
    NEEDS: 'It needs 64-bit Windows 10 or 11 and a graphics card with Direct3D 12. Windows\nmay warn about an unrecognised program, as this one isn\'t signed.',
    SAVES: 'They\'re kept in %APPDATA%\\CrashBash\\CrashBash.\n' +
        'SETTINGS has a DATA page to keep them beside the program instead, in its saves and\nsettings folders, or in any folder you pick.',
};

fs.rmSync(dir, { recursive: true, force: true });
fs.mkdirSync(dir, { recursive: true });
fs.copyFileSync(exe, path.join(dir, program_name));
fs.chmodSync(path.join(dir, program_name), 0o755);
/* the hero tool in a folder of its own, with its heroes (the user's word, 2026-11-24: "the hero tool ... moved into its own folder with
   the bobby"): the launcher's HERO TOOL looks there, and the tool run on its own finds the game one folder up */
const tool_name = LINUX ? 'herotool' : 'herotool.exe';
fs.mkdirSync(path.join(dir, 'herotool'));
fs.copyFileSync(path.join(TOOL_BUILD, tool_name), path.join(dir, 'herotool', tool_name));
fs.chmodSync(path.join(dir, 'herotool', tool_name), 0o755);
/* the launcher's words: English, the file a translation's made from, and every translation there is (docs/TRANSLATING.md) */
fs.mkdirSync(path.join(dir, 'lang'));
for (const file of fs.readdirSync(path.join(PORT, 'assets/lang')).filter(f => f.endsWith('.txt'))) {
    fs.writeFileSync(path.join(dir, 'lang', file), eol(fs.readFileSync(path.join(PORT, 'assets/lang', file), 'utf8')));
}
let readme = fs.readFileSync(path.join(PORT, 'release/README.txt'), 'utf8').replaceAll('@VERSION@', version);
for (const [key, text] of Object.entries(SYSTEM)) {
    readme = readme.replaceAll(`@${key}@`, text);
}
if (/@[A-Z]+@/.test(readme)) {
    throw new Error(`The README has a part with nothing for it: ${readme.match(/@[A-Z]+@/)[0]}`);
}
fs.writeFileSync(path.join(dir, 'README.txt'), eol(readme));
const sdl = fs.readFileSync(path.join(sdl_dir, 'share/licenses/SDL3/LICENSE.txt'), 'utf8');
/* zlib's licence is the notice at the top of its header */
const zlib_h = fs.readFileSync(path.join(zlib_include, 'zlib.h'), 'utf8');
const zlib = zlib_h.slice(zlib_h.indexOf('Copyright'), zlib_h.indexOf('The data format')).replace(/^ {2}/gm, '').trim();
const rule = '\n-------------------------------------------------------------------------------\n\n';
/* the two that open the router's port for online play, fetched as the build's set up (CMakeLists.txt) */
const miniupnpc = fs.readFileSync(path.join(BUILD, '_deps/miniupnp-src/LICENSE'), 'utf8').trim();
const natpmp = fs.readFileSync(path.join(BUILD, '_deps/libnatpmp-src/LICENSE'), 'utf8').trim();
/* Recomp Achievements' library (platform/achievements.c), with the rcheevos and cJSON it carries: its licence asks for its notice to go
   with it, and theirs are MIT */
const achievements_dir = path.join(BUILD, '_deps/recompachievements-src');
const achievements = fs.readFileSync(path.join(achievements_dir, 'LICENSE'), 'utf8').trim();
const rcheevos = fs.readFileSync(path.join(achievements_dir, 'sdk/third_party/rcheevos/LICENSE'), 'utf8').trim();
const cjson = fs.readFileSync(path.join(achievements_dir, 'sdk/third_party/cjson/LICENSE'), 'utf8').trim();
/* the button prompts' pictures, Kenney's, built into the program (assets/prompts/) */
/* hero packs' glTF reader, in the program and the tool, and the tool's window */
const cgltf = fs.readFileSync(path.join(BUILD, '_deps/cgltf-src/LICENSE'), 'utf8').trim();
const imgui = fs.readFileSync(path.join(TOOL_BUILD, '_deps/imgui-src/LICENSE.txt'), 'utf8').trim();
/* the hero tool's font, Fredoka (herotool/CMakeLists.txt fetches it with its licence, the SIL Open Font License) */
const fredoka = fs.readFileSync(path.join(TOOL_BUILD, 'font/Fredoka-OFL.txt'), 'utf8').replace(/\r/g, '').trim();
/* the launcher's fonts, Lilita One and Inter (CMakeLists.txt fetches them with their licences, the SIL Open Font License) */
const lilita = fs.readFileSync(path.join(BUILD, 'fonts/LilitaOne-OFL.txt'), 'utf8').replace(/\r/g, '').trim();
const inter = fs.readFileSync(path.join(BUILD, 'fonts/Inter-OFL.txt'), 'utf8').replace(/\r/g, '').trim();
const kenney = fs.readFileSync(path.join(PORT, 'assets/prompts/License.txt'), 'utf8').replace(/\r/g, '').replace(/^\t+/gm, '').trim();
fs.writeFileSync(path.join(dir, 'LICENSE.txt'), eol(`${fs.readFileSync(path.join(ROOT, 'LICENSE'), 'utf8')}${rule}This program includes SDL3, under this licence:\n\n${sdl}${rule}This program includes zlib, under this licence:\n\n${zlib}\n${rule}This program includes miniupnpc, under this licence:\n\n${miniupnpc}\n${rule}This program includes libnatpmp, under this licence:\n\n${natpmp}\n${rule}This program includes Recomp Achievements, RecompLauncher's achievements library, under this licence:\n\n${achievements}\n${rule}Recomp Achievements includes rcheevos, under this licence:\n\n${rcheevos}\n${rule}Recomp Achievements includes cJSON, under this licence:\n\n${cjson}\n${rule}This program includes Kenney's Input Prompts, the pictures of its button prompts, under this licence:\n\n${kenney}\n${rule}This program and the hero tool include cgltf, under this licence:\n\n${cgltf}\n${rule}This program and the hero tool include Dear ImGui, under this licence:\n\n${imgui}\n${rule}This program includes the Lilita One font, under this licence:\n\n${lilita}\n${rule}This program includes the Inter font, under this licence:\n\n${inter}\n${rule}The hero tool includes the Fredoka font, under this licence:\n\n${fredoka}\n`));
/* RecompLauncher's file, beside the program at the top of the download (docs/PORT.md, RecompLauncher): how it sets the game up from the
   player's disc, starts it and shows its settings. It has to read as JSON. */
const launcher_json = fs.readFileSync(path.join(PORT, 'release/recomplauncher.json'), 'utf8');
JSON.parse(launcher_json);
fs.writeFileSync(path.join(dir, 'recomplauncher.json'), launcher_json);
/* where mods go, so it's there to drop them in: empty, as Bobby goes in the game only by the tool's Add to game (the user's word,
   2026-11-24: "remove bobby from the mods folder so that someone would have to go into the tool to add him to the game") */
fs.mkdirSync(path.join(dir, 'mods'));
/* Bobby, the hero packs' example (docs/HERO_PACKS.md), as the hero tool's own (heroes/ beside it, its heroes' source, where its Save
   keeps them): him alone, nothing of a machine's own heroes */
fs.cpSync(path.join(PORT, 'mods/bobby'), path.join(dir, 'herotool/heroes/bobby'), { recursive: true });
fs.writeFileSync(path.join(dir, 'mods', 'README.txt'), eol('Put mods here, as their zips. They show up on the Mods page, under Settings in\nthe menu the game opens with.\n'));

check_program(fs.readFileSync(exe), 'the program');
check_imports(path.join(dir, program_name), 'the program');
check_program(fs.readFileSync(path.join(dir, 'herotool', tool_name)), 'the hero tool');
check_imports(path.join(dir, 'herotool', tool_name), 'the hero tool');
for (const file of fs.readdirSync(dir)) {
    if (/\.(dat|bin|cue|iso)$/i.test(file)) {
        throw new Error(`${file} is in the package`);
    }
}

/* A zip of the files on Windows; on Linux a .tar.gz of their folder, the program in it still a program */
const archive = path.join(OUT, `${name}${LINUX ? '.tar.gz' : '.zip'}`);
fs.rmSync(archive, { force: true });
if (LINUX) {
    run('tar', ['--sort=name', '--owner=0', '--group=0', '--numeric-owner', '-czf', archive, '-C', OUT, name]);
} else {
    /* Windows' own tar (bsdtar, in every Windows 10 and 11), which writes a zip's paths with /, as zips are meant to have them:
       PowerShell's Compress-Archive wrote mods\README.txt, which some unzippers take as one file of that name */
    run(path.join(process.env.SystemRoot ?? 'C:\\Windows', 'System32', 'tar.exe'), ['-a', '-c', '-f', archive, '-C', dir, ...fs.readdirSync(dir).sort()]);
}
const sha = crypto.createHash('sha256').update(fs.readFileSync(archive)).digest('hex');
fs.writeFileSync(`${archive}.sha256`, `${sha}  ${path.basename(archive)}\n`);
if (LINUX) {
    console.log(`needs glibc ${glibc}`);
}
console.log(`${path.relative(ROOT, archive)}: ${fs.statSync(archive).size} bytes, sha256 ${sha}`);
