// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2027 bgfraser (kidfm)
// The PLAY page's firmware (build/emu/kidfm-emu.wasm) through the page's own adapter (web/kidfm/emu-worklet.js),
// driven as tests/emu_native.c drives the host build: the screen and the sound must come out the same, to the
// sample and the pixel. Then the adapter itself: the player at another rate, the messages, the screen's size.
//   node tests/emu_test.mjs build/emu/kidfm-emu.wasm build/host/emu_native
import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { Firmware, Player, SCREEN, LIGHTS } from "../web/kidfm/emu-worklet.js";

const [wasmPath, nativePath] = process.argv.slice(2);
let bad = 0;
const ok = (c, what) => { console.log(`emu wasm: ${what.padEnd(79)} ${c ? "ok" : "FAIL"}`); bad += !c; };

const module = new WebAssembly.Module(readFileSync(wasmPath));
const fw = new Firmware(module);
const B = { FX: 0, SCL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11, OCTDN: 12, OCTUP: 13 };
const E = { SELECT: 0, K1: 3 };
let asum = 2166136261;
const run = (passes) => {
  for (let n = passes * 22; n > 0; n--) {
    const o = fw.block();
    for (let i = 0; i < o.length; i++) asum = Math.imul(asum ^ Math.trunc(o[i] * 32768), 16777619) >>> 0;
  }
};
const button = (i, d) => fw.input({ t: "b", i, d });
const key = (i, d) => fw.input({ t: "k", i, d });
const turn = (i, n) => fw.input({ t: "e", i, n });
const tapB = (b) => { button(b, 1); run(3); button(b, 0); run(3); };
const holdB = (b, passes) => { button(b, 1); run(passes); button(b, 0); run(3); };
const tapK = (k, passes) => { key(k, 1); run(passes); key(k, 0); run(4); };
const menu = () => { button(B.OCTDN, 1); button(B.OCTUP, 1); button(B.HOME, 1); run(200); fw.input({ t: "rel" }); run(4); };

// (the same steps as tests/emu_native.c main, in its order)
run(10); run(80); run(20);
key(7, 1); run(4);
ok(fw.lights()[14 + 7] === 3, "a key held: its light");
run(20); key(7, 0); run(10);
tapB(B.REC); tapK(0, 12); tapK(4, 12); tapK(7, 12); tapK(4, 12); tapB(B.REC); run(10);
tapB(B.SAVE); holdB(B.SCL, 90); tapB(B.PLAY); run(30); holdB(B.REC, 90); tapB(B.SCL); run(10);
holdB(B.REC, 90); holdB(B.REC, 90); tapB(B.HOME);
turn(E.K1, 2); run(4);
menu();
for (let i = 0; i < 8; i++) { turn(E.SELECT, 1); run(2); }
turn(E.K1, 1); run(2); tapB(B.HOME);
menu();
for (let i = 0; i < 8; i++) { turn(E.SELECT, 1); run(2); }
turn(E.K1, -1); run(2); tapB(B.HOME);
tapB(B.GLO); run(10); tapB(B.PLAY); run(120);

let ssum = 2166136261;
for (const px of fw.screen()) ssum = Math.imul(ssum ^ px, 16777619) >>> 0;
const hex = (v) => v.toString(16).padStart(8, "0");
const mine = `screen ${hex(ssum)} sound ${hex(asum)} after ${fw.passes()} passes`;
const native = execFileSync(nativePath, { encoding: "utf8" });
const theirs = (native.match(/^emu: (screen .*)$/m) || [])[1];
ok(/^emu: PASS$/m.test(native), "the host build's own checks pass");
ok(mine === theirs, `WASM == host: ${mine}`);
if (mine !== theirs) console.log(`  host: ${theirs}`);

ok(fw.rate === 44100 && fw.frames === 32, "44.1 kHz in blocks of 32");
ok(fw.screen().length === SCREEN && fw.lights().length === LIGHTS, "the screen 240 x 240, 41 lights");
ok(new Set(fw.screen()).size > 4, "the screen shows something");
{
  const same = new Player(fw, 44100), l = new Float32Array(128), r = new Float32Array(128);
  let peak = 0;
  key(7, 1);
  for (let n = 0; n < 200; n++) { same.render(l, r); for (const v of l) peak = Math.max(peak, Math.abs(v)); }
  key(7, 0);
  ok(peak > 0.01 && peak <= 1, "the player at 44.1 kHz: a key sounds, within full scale");
  const before = fw.passes(), other = new Player(fw, 48000);
  for (let n = 0; n < 375; n++) other.render(l, r);                  // one second at 48 kHz
  const passes = fw.passes() - before;
  ok(Math.abs(passes - 44100 / 704) <= 1, `the player at 48 kHz: one second of sound is one second of firmware (${passes} passes)`);
  ok(l.every((v) => Number.isFinite(v) && Math.abs(v) <= 1), "and stays within full scale");
}
{
  let threw = false;
  try { fw.input({ t: "b", i: 99, d: 1 }); fw.input({ t: "k", i: 99, d: 1 }); fw.input({ t: "e", i: 99, n: 1 }); fw.input({ t: "e", i: 0, n: 999 }); fw.input({ t: "?" }); run(2); }
  catch { threw = true; }
  ok(!threw, "messages out of range: ignored");
}
console.log(bad ? "emu wasm: FAIL" : "emu wasm: PASS");
process.exit(bad ? 1 : 0);
