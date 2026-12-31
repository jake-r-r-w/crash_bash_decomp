// A pretend releases page on this PC for playtest.mjs update (platform/update.c, --update-from): GitHub's answer about the latest release and
// its download, made here, whole or wrong in one way.
import crypto from 'node:crypto';
import http from 'node:http';
import zlib from 'node:zlib';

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

/* files ([name, bytes, a program]) as a zip, stored, as the Windows download's; or as a .tar.gz of a folder, as the Linux one's */
export function pack(files, windows) {
    const parts = [], list = [];
    let at = 0;

    if (!windows) {
        for (const [name, bytes, program] of files) {
            const h = Buffer.alloc(512);

            h.write(`game/${name}`, 0);
            h.write(program ? '0000755\0' : '0000644\0', 100);
            h.write(`${bytes.length.toString(8).padStart(11, '0')}\0`, 124);
            h.write('        ', 148);
            h.write('0', 156);
            h.write('ustar\u000000', 257);
            h.write(`${h.reduce((a, b) => a + b, 0).toString(8).padStart(6, '0')}\0 `, 148);
            parts.push(h, bytes, Buffer.alloc((512 - (bytes.length % 512)) % 512));
        }
        return zlib.gzipSync(Buffer.concat([...parts, Buffer.alloc(1024)]), { level: 1 });
    }
    for (const [name, bytes] of files) {
        const n = Buffer.from(name), local = Buffer.alloc(30), entry = Buffer.alloc(46), crc = crc32(bytes);

        local.writeUInt32LE(0x04034B50, 0), local.writeUInt16LE(20, 4), local.writeUInt32LE(crc, 14);
        local.writeUInt32LE(bytes.length, 18), local.writeUInt32LE(bytes.length, 22), local.writeUInt16LE(n.length, 26);
        entry.writeUInt32LE(0x02014B50, 0), entry.writeUInt16LE(20, 4), entry.writeUInt16LE(20, 6), entry.writeUInt32LE(crc, 16);
        entry.writeUInt32LE(bytes.length, 20), entry.writeUInt32LE(bytes.length, 24), entry.writeUInt16LE(n.length, 28), entry.writeUInt32LE(at, 42);
        parts.push(local, n, bytes);
        list.push(entry, n);
        at += 30 + n.length + bytes.length;
    }
    const central = Buffer.concat(list), end = Buffer.alloc(22);

    end.writeUInt32LE(0x06054B50, 0), end.writeUInt16LE(files.length, 8), end.writeUInt16LE(files.length, 10);
    end.writeUInt32LE(central.length, 12), end.writeUInt32LE(at, 16);
    return Buffer.concat([...parts, central, end]);
}

/* The server: its address and a stop. wrong: 'hash' (another file's), 'short' (the download cut off), 'nohash' (none said) */
export async function serve(version, archive, windows, wrong = '') {
    const other = windows ? 'linux-x64.tar.gz' : 'windows-x64.zip', own = windows ? 'windows-x64.zip' : 'linux-x64.tar.gz';
    const sha = b => `sha256:${crypto.createHash('sha256').update(b).digest('hex')}`;
    const file = (kind, b) => ({
        url: 'x', name: `crash-bash-port-${version}-${kind}`, uploader: { login: 'someone' }, size: b.length,
        ...(wrong === 'nohash' && kind === own ? {} : { digest: wrong === 'hash' && kind === own ? sha(Buffer.from('x')) : sha(b) }),
        browser_download_url: `x/crash-bash-port-${version}-${kind}`,
    });
    const answer = JSON.stringify({ tag_name: `v${version}`, name: `Crash Bash Port ${version}`,
        assets: [file('android.apk', Buffer.from('a')), file(own, archive), file(other, Buffer.from('b'))], body: 'notes with "name": and "digest": in them' });
    const asked = [];
    const server = http.createServer((q, r) => {
        asked.push(q.url);
        if (q.url === '/latest') {
            r.end(answer);
        } else if (q.url === `/crash-bash-port-${version}-${own}`) {
            r.setHeader('Content-Length', archive.length);
            if (wrong === 'short') {
                r.write(archive.subarray(0, archive.length >> 1), () => r.destroy());
            } else {
                r.end(archive);
            }
        } else {
            r.statusCode = 404;
            r.end();
        }
    });

    await new Promise(done => server.listen(0, '127.0.0.1', done));
    return { url: `http://127.0.0.1:${server.address().port}`, asked, stop: () => new Promise(done => { server.closeAllConnections?.(); server.close(done); }) };
}
