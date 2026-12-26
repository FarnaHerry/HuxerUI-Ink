// Run with Node and ImageMagick 7 when changing the brush mark or app palette.
import { execFileSync } from 'node:child_process';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

process.chdir(fileURLToPath(new URL('../', import.meta.url)));
const mark = readFileSync('resources/images/circle.svg', 'utf8')
  .match(/<path [^>]+\/>/g).join('\n    ').replaceAll('#111111', '#202422');
const logo = (square) => `<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 64 64">
  <title>Ink Preview</title>
  <rect width="64" height="64" rx="${square ? 0 : 14}" fill="#faf7ef"/>
  <g transform="translate(4 4)">
    ${mark}
    <rect x="33" y="22" width="9" height="13" rx="1" fill="#ad3926"/>
  </g>
</svg>
`;
for (const file of ['linux/package/example_ink.svg', 'web/favicon.svg']) {
  writeFileSync('platform/' + file, logo(false));
}

const cache = new Map();
function png(size, square = false) {
  const key = size + '-' + square;
  if (!cache.has(key)) {
    cache.set(key, execFileSync('magick', [
      '-background', 'none', '-density', '384', 'svg:-', '-resize', size + 'x' + size,
      '-strip', '-depth', '8', square ? 'PNG24:-' : 'PNG32:-',
    ], { input: logo(square) }));
  }
  return cache.get(key);
}
const ios = 'platform/ios/App/Assets.xcassets/AppIcon.appiconset/';
for (const item of JSON.parse(readFileSync(ios + 'Contents.json')).images) {
  writeFileSync(ios + item.filename, png(parseFloat(item.size) * parseFloat(item.scale), true));
}
for (const [density, size] of Object.entries({mdpi:48, hdpi:72, xhdpi:96, xxhdpi:144, xxxhdpi:192})) {
  writeFileSync(`platform/android/app/src/main/res/mipmap-${density}/ic_launcher.png`, png(size));
}
writeFileSync('platform/web/apple-touch-icon.png', png(180, true));
const linux = 'resources/raw/icons/hicolor/128x128/apps/';
mkdirSync(linux, { recursive: true });
writeFileSync(linux + 'dev.farna.ink.preview.png', png(128));
execFileSync('magick', ['-background', 'none', '-density', '384', 'svg:-',
  '-define', 'icon:auto-resize=256,128,64,48,32,24,16', 'platform/windows/app.ico'], {input: logo(false)});

// Modern ICNS chunks store PNGs. Each big-endian length includes the chunk header.
function chunk(type, data) {
  const header = Buffer.alloc(8);
  header.write(type);
  header.writeUInt32BE(data.length + 8, 4);
  return Buffer.concat([header, data]);
}
const sizes = {icp4:16, icp5:32, icp6:64, ic07:128, ic08:256, ic09:512, ic10:1024,
               ic11:32, ic12:64, ic13:256, ic14:512};
const chunks = Object.entries(sizes).map(([id, size]) => chunk(id, png(size)));
writeFileSync('platform/macos/AppIcon.icns', chunk('icns', Buffer.concat(chunks)));
