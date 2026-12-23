const fs = require('fs');
const path = require('path');
const output = path.resolve(__dirname, '../../Content/Ward/CombatAudio');
const rate = 48000;
const tau = 2 * Math.PI;
function write(name, seconds, channels, synth) {
  const frames = Math.round(rate * seconds);
  const buffer = Buffer.alloc(44 + frames * channels * 2);
  buffer.write('RIFF'); buffer.writeUInt32LE(buffer.length - 8, 4);
  buffer.write('WAVEfmt ', 8); buffer.writeUInt32LE(16, 16);
  buffer.writeUInt16LE(1, 20); buffer.writeUInt16LE(channels, 22);
  buffer.writeUInt32LE(rate, 24); buffer.writeUInt32LE(rate * channels * 2, 28);
  buffer.writeUInt16LE(channels * 2, 32); buffer.writeUInt16LE(16, 34);
  buffer.write('data', 36); buffer.writeUInt32LE(buffer.length - 44, 40);
  for (let i = 0; i < frames; i++) for (let ch = 0; ch < channels; ch++) {
    const v = Math.max(-0.98, Math.min(0.98, synth(i / rate, ch)));
    buffer.writeInt16LE(Math.round(v * 32767), 44 + (i * channels + ch) * 2);
  }
  fs.writeFileSync(path.join(output, name + '.wav'), buffer);
}
const chords = [[38,45,50,53],[34,41,46,50],[31,38,43,46],[33,40,45,49]];
const hz = n => 440 * 2 ** ((n - 69) / 12);
function strings(t, root, ch) {
  const f = hz(root);
  const phase = tau * f * t + 0.22 * Math.sin(tau * 4.3 * t + ch);
  return 0.050 * Math.sin(phase) + 0.023 * Math.sin(phase * 2.003 + ch * 0.4)
    + 0.012 * Math.sin(phase * 3.006) + 0.008 * Math.sin(phase * 4.001);
}
write('MenuTheme', 48, 2, (t, ch) => {
  const phrase = Math.floor(t / 6), local = t % 6;
  const chord = chords[phrase % 4], next = chords[(phrase + 1) % 4];
  const blend = Math.max(0, (local - 5) / 1);
  const swell = 0.64 + 0.31 * Math.sin(Math.PI * local / 6);
  let v = 0;
  for (let i = 0; i < 4; i++) {
    v += swell * ((1 - blend) * strings(t, chord[i], ch) + blend * strings(t, next[i], ch));
  }
  const beat = t % 0.75;
  v += 0.17 * Math.exp(-beat * 9) * Math.sin(tau * (48 - beat * 17) * beat);
  const pace = t % 0.375;
  const notes = [62,65,69,73,69,65,60,57];
  const note = hz(notes[Math.floor(t / 0.375) % notes.length]);
  v += (0.027 + 0.036 * (0.5 - 0.5 * Math.cos(tau * t / 24))) *
    Math.exp(-pace * 4.2) * Math.sin(tau * note * pace + 0.22 * Math.sin(tau * note * 2.01 * pace));
  const bell = t % 3;
  v += 0.043 * Math.exp(-bell * 2.3) * (Math.sin(tau * hz(chord[3]+24)*bell) +
    0.42 * Math.sin(tau * hz(chord[3]+24)*2.76*bell));
  v += 0.065 * Math.sin(tau * hz(chord[0]-12) * t) * swell;
  const edge = Math.min(1, t * 2, (48 - t) * 2);
  return Math.tanh(v * 1.35) * edge;
});
write('MenuHover', 0.12, 1, t => 0.19 * Math.sin(tau*(470-900*t)*t) * Math.exp(-t*36)*Math.min(1,t*400));
write('MenuSelect', 0.26, 1, t => (0.15*Math.sin(tau*138*t)+0.10*Math.sin(tau*275*t)+0.045*Math.sin(tau*770*t))*Math.exp(-t*13)*Math.min(1,t*250));
