// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The microphone's sound as the hearing program takes it: 16 kHz, one channel,
 * 16 bits, a tenth of a second at a time. */
class Pcm extends AudioWorkletProcessor {
  constructor() { super(); this.step = sampleRate / 16000; this.at = 0; this.sum = 0; this.n = 0; this.out = []; }
  process([input]) {
    const from = input[0];
    if (!from) return true;
    for (const v of from) {               // the mean of the samples that fall in each new one
      this.sum += v; this.n++; this.at++;
      if (this.at >= this.step) { this.out.push(this.sum / this.n); this.sum = this.n = 0; this.at -= this.step; }
    }
    if (this.out.length >= 1600) {
      const pcm = new Int16Array(this.out.length);
      let loud = 0;
      this.out.forEach((v, i) => { loud += v * v; pcm[i] = Math.max(-1, Math.min(1, v)) * 32767; });
      this.port.postMessage({pcm: pcm.buffer, loud: Math.sqrt(loud / pcm.length)}, [pcm.buffer]);
      this.out = [];
    }
    return true;
  }
}
registerProcessor("pcm", Pcm);
