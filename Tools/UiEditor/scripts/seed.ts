import fs from 'node:fs';
import path from 'node:path';
import { parseTif } from '../src/tif/tif.ts';

const repo = path.resolve(import.meta.dirname, '../../..');
const game = process.env.GAME_DIR ?? path.join(repo, 'Game');
const tif = fs.readFileSync(path.join(game, 'TClientCmd.tif'));
parseTif(new Uint8Array(tif));
const header = fs.readFileSync(path.join(repo, 'Client/History Files/TClientID.h'), 'latin1');
const names = header.match(/^\s*#define\s+(?:ID_FRAME_|ID_CTRLINST_)\w+\s+\(?\s*(?:0x[\da-fA-F]+|\d+)\)?/gm);
if (!names?.length) throw new Error('No UI names in TClientID.h');

const seed = path.resolve(import.meta.dirname, '../seed');
fs.mkdirSync(seed, { recursive: true });
fs.writeFileSync(path.join(seed, 'TClientCmd.tif'), tif);
fs.writeFileSync(path.join(seed, 'ids.txt'), names.join('\n'));
console.log(`Prepared ${names.length} UI names and ${tif.length} bytes of UI data`);
