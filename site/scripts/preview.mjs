import { copyFile, mkdir } from 'node:fs/promises';
import { resolve } from 'node:path';

// Stage only the application payload. Never publish the CMake cache or object files.
const build = resolve('../build/web');
const output = resolve('public/preview');
await mkdir(output, {recursive: true});
for (const suffix of ['html', 'js', 'wasm', 'data', 'favicon.svg', 'apple-touch-icon.png']) {
  const name = 'example_ink.' + suffix;
  await copyFile(resolve(build, name), resolve(output, suffix === 'html' ? 'index.html' : name));
}
