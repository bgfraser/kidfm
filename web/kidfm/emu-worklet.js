// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2027 bgfraser (kidfm)
// kidfm's PLAY page: the audio thread owns the firmware (build/emu/kidfm-emu.wasm, firmware/host/emu.c). Buttons,
// keys and knobs come in as messages; the sound goes out here, and the screen and the lights go back as messages.
// No MIDI, no USB and no storage: nothing here can reach an FM-1 or the computer's files.

export const SCREEN = 240 * 240;
export const LIGHTS = 41;                       // 14 buttons by label, then the 27 keys

// The firmware in one WebAssembly instance. The C library's few system calls (it prints on a failed check and
// nothing else) are answered here: a write is dropped, everything else says no.
export class Firmware {
  constructor(module) {
    const wasi = {};
    for (const imp of WebAssembly.Module.imports(module)) {
      if (imp.module !== "wasi_snapshot_preview1" || imp.kind !== "function")
        throw new Error(`unexpected import ${imp.module}.${imp.name}`);
      wasi[imp.name] = () => 52;                // (ENOSYS)
    }
    wasi.fd_write = (fd, iov, n, written) => {
      const v = new DataView(this.w.memory.buffer);
      let total = 0;
      for (let i = 0; i < n; i++) total += v.getUint32(iov + i * 8 + 4, true);
      v.setUint32(written, total, true);
      return 0;
    };
    wasi.environ_sizes_get = (count, size) => {
      const v = new DataView(this.w.memory.buffer);
      v.setUint32(count, 0, true); v.setUint32(size, 0, true);
      return 0;
    };
    wasi.environ_get = () => 0;
    this.w = new WebAssembly.Instance(module, { wasi_snapshot_preview1: wasi }).exports;
    this.w._initialize?.();
    this.w.emu_init();
    this.rate = this.w.emu_rate();
    this.frames = this.w.emu_frames();
  }
  block() { return new Float32Array(this.w.memory.buffer, this.w.emu_block(), this.frames * 2); }
  screen() { return new Uint16Array(this.w.memory.buffer, this.w.emu_screen(), SCREEN); }
  lights() { return new Uint8Array(this.w.memory.buffer, this.w.emu_leds(), LIGHTS); }
  passes() { return this.w.emu_passes_run(); }
  input(m) {
    if (m.t === "b") this.w.emu_button(m.i, m.d ? 1 : 0);
    else if (m.t === "k") this.w.emu_key(m.i, m.d ? 1 : 0);
    else if (m.t === "e") this.w.emu_turn(m.i, m.n);
    else if (m.t === "rel") this.w.emu_release_all();
  }
}

// The firmware's 44.1 kHz at the rate the browser plays at: as it is when they match, else between two samples.
export class Player {
  constructor(fw, outRate) {
    this.fw = fw;
    this.step = fw.rate / outRate;
    this.buf = null; this.pos = 0; this.frac = 0;
    this.l0 = 0; this.r0 = 0; this.l1 = 0; this.r1 = 0;
  }
  next() {
    if (!this.buf || this.pos >= this.fw.frames) { this.buf = this.fw.block(); this.pos = 0; }
    this.l0 = this.l1; this.r0 = this.r1;
    this.l1 = this.buf[this.pos * 2]; this.r1 = this.buf[this.pos * 2 + 1];
    this.pos++;
  }
  render(left, right) {
    for (let i = 0; i < left.length; i++) {
      if (this.step === 1) {
        this.next();
        left[i] = this.l1; right[i] = this.r1;
      } else {
        this.frac += this.step;
        while (this.frac >= 1) { this.next(); this.frac -= 1; }
        left[i] = this.l0 + (this.l1 - this.l0) * this.frac;
        right[i] = this.r0 + (this.r1 - this.r0) * this.frac;
      }
    }
  }
}

// (the guard lets tests/emu_test.mjs load this file in Node, where there is no audio)
if (typeof registerProcessor === "function") {
  class KidfmProcessor extends AudioWorkletProcessor {
    constructor(options) {
      super();
      this.fw = new Firmware(options.processorOptions.module);
      this.player = new Player(this.fw, sampleRate);
      this.shown = -1;
      this.lit = "";
      this.since = 0;
      this.port.onmessage = ({ data }) => {
        try { this.fw.input(data); } catch (e) { this.port.postMessage({ error: String(e.message || e) }); }
      };
    }
    process(_inputs, outputs) {
      const out = outputs[0];
      try {
        this.player.render(out[0], out[1] || out[0]);
      } catch (e) {
        this.port.postMessage({ error: String(e.message || e) });
        return false;
      }
      this.since += out[0].length;
      if (this.since >= sampleRate / 30 && this.fw.passes() !== this.shown) {   // the screen, 30 times a second at most
        this.since = 0;
        this.shown = this.fw.passes();
        const screen = this.fw.screen().slice(), lights = this.fw.lights().slice();
        this.port.postMessage({ screen, lights }, [screen.buffer, lights.buffer]);
      }
      return true;
    }
  }
  registerProcessor("kidfm-emu", KidfmProcessor);
}
