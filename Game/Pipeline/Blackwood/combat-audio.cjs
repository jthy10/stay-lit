// Creates 48 kHz mono combat one-shots from the already licensed recordings.
// Each rifle shot is isolated from the original five-shot recording; voices
// retain distinct excerpts and weapon tails use filtered reflections of the shot.
const fs = require('node:fs');
const path = require('node:path');
const source = path.join(__dirname, 'Audio');
const destination = path.join(__dirname, '../../Content/Ward/CombatAudio');
fs.mkdirSync(destination, { recursive: true });
const rate = 48000;

function readWav(name) {
    const buffer = fs.readFileSync(path.join(source, name + '.wav'));
    let fmt, pcm;
    for (let offset = 12; offset + 8 <= buffer.length;) {
        const length = buffer.readUInt32LE(offset + 4);
        const tag = buffer.toString('ascii', offset, offset + 4);
        if (offset + 8 + length > buffer.length) throw Error('Truncated recording ' + name);
        if (tag === 'fmt ') fmt = buffer.subarray(offset + 8, offset + 8 + length);
        if (tag === 'data') pcm = buffer.subarray(offset + 8, offset + 8 + length);
        if (fmt && pcm) break;
        offset += 8 + length + (length % 2);
    }
    if (!fmt || !pcm || fmt.readUInt16LE(0) !== 1) throw Error('Unsupported recording ' + name);
    const channels = fmt.readUInt16LE(2), inputRate = fmt.readUInt32LE(4), bits = fmt.readUInt16LE(14);
    if (![16,24,32].includes(bits)) throw Error('Unsupported PCM depth ' + bits);
    const bytes = bits / 8, frames = Math.floor(pcm.length / (channels * bytes));
    const mono = new Float32Array(frames);
    for (let frame = 0; frame < frames; frame++) {
        let sum = 0;
        for (let channel = 0; channel < channels; channel++) sum += pcm.readIntLE((frame * channels + channel) * bytes, bytes) / (2 ** (bits - 1));
        mono[frame] = sum / channels;
    }
    const output = new Float32Array(Math.floor(frames * rate / inputRate));
    for (let i = 0; i < output.length; i++) {
        const index = i * inputRate / rate, low = Math.floor(index), mix = index - low;
        output[i] = mono[low] * (1 - mix) + mono[Math.min(low + 1, frames - 1)] * mix;
    }
    return output;
}

function transients(samples) {
    const block = 96, levels = [];
    for (let index = 0; index < samples.length; index += block) {
        let peak = 0;
        for (let i = index; i < Math.min(samples.length, index + block); i++) peak = Math.max(peak, Math.abs(samples[i]));
        levels.push(peak);
    }
    const threshold = Math.max(.012, Math.max(...levels) * .22);
    const peaks = [];
    let last = -1000;
    for (let i = 1; i < levels.length - 1; i++) {
        if (levels[i] >= threshold && levels[i] >= levels[i - 1] && levels[i] >= levels[i + 1] && i - last > 95) {
            peaks.push(i * block); last = i;
        }
    }
    return peaks.length ? peaks : [0];
}

function write(name, samples, seconds, gain = .9) {
    const count = Math.min(samples.length, Math.round(seconds * rate));
    let peak = 0;
    for (let i = 0; i < count; i++) peak = Math.max(peak, Math.abs(samples[i]));
    const normalize = Math.min(10, gain / Math.max(.015, peak));
    const buffer = Buffer.alloc(44 + count * 2);
    buffer.write('RIFF', 0); buffer.writeUInt32LE(buffer.length - 8, 4);
    buffer.write('WAVEfmt ', 8); buffer.writeUInt32LE(16, 16); buffer.writeUInt16LE(1, 20);
    buffer.writeUInt16LE(1, 22); buffer.writeUInt32LE(rate, 24); buffer.writeUInt32LE(rate * 2, 28);
    buffer.writeUInt16LE(2, 32); buffer.writeUInt16LE(16, 34); buffer.write('data', 36); buffer.writeUInt32LE(count * 2, 40);
    for (let i = 0; i < count; i++) {
        const fade = Math.min(1, (i + 1) / 96, (count - i) / 2400);
        buffer.writeInt16LE(Math.round(Math.max(-1, Math.min(1, samples[i] * normalize * fade)) * 32767), 44 + i * 2);
    }
    fs.writeFileSync(path.join(destination, name + '.wav'), buffer);
    console.log(name, (count / rate).toFixed(2) + 's', 'peak', peak.toFixed(3));
}

for (const [weapon, length, body] of [['Pistol', .54, .32], ['Shotgun', .93, .61], ['Rifle', .46, .42]]) {
    const recording = readWav(weapon), peaks = transients(recording);
    // Preserve the first direct crack, and for rifle use different original shots.
    for (let variant = 0; variant < 3; variant++) {
        const shot = weapon === 'Rifle' ? peaks[Math.min(variant, peaks.length - 1)] : peaks[0];
        const end = weapon === 'Rifle' && peaks.includes(shot) && peaks.indexOf(shot) + 1 < peaks.length ? peaks[peaks.indexOf(shot) + 1] - 480 : recording.length;
        const start = Math.max(0, shot - 650);
        const original = recording.subarray(start, Math.min(end, start + Math.floor(rate * (weapon === 'Rifle' ? .20 : .36))));
        const count = Math.round(length * rate), mix = new Float32Array(count), direct = new Float32Array(count);
        let bass = 0, dc = 0;
        for (let i = 0; i < direct.length; i++) {
            const input = i < original.length ? original[i] : 0;
            dc += .004 * (input - dc); const high = input - dc;
            bass += .041 * (high - bass);
            const edge = i < original.length ? Math.min(1, (original.length - i) / 500) : 0;
            direct[i] = (high + bass * body) * edge;
        }
        // Short woodland reflections and a darker falling tail are derived from the recording.
        const reflections = [[.047 + variant * .005,.15],[.091 + variant * .007,.095],[.163 + variant * .013,.062],[.247 + variant * .009,.033]];
        let damped = 0;
        for (let i = 0; i < count; i++) {
            damped += .29 * (direct[i] - damped);
            mix[i] += direct[i] * .96 + damped * .04;
            for (const [delay, level] of reflections) {
                const previous = i - Math.round(delay * rate);
                if (previous >= 0) mix[i] += direct[previous] * level;
            }
        }
        write('Shot' + weapon + variant, mix, length, .92);
    }
}

for (const type of ['Groan','Attack']) {
    for (let sourceIndex = 0; sourceIndex < 2; sourceIndex++) {
        const recording = readWav('Zombie' + type + sourceIndex);
        const duration = type === 'Groan' ? 2.2 : 1.45;
        let strongest = 0, segment = 0;
        for (let i = 0; i < recording.length; i += rate / 4) {
            let energy = 0;
            for (let j = i; j < Math.min(recording.length, i + rate / 4); j++) energy += recording[j] ** 2;
            if (energy > strongest) { strongest = energy; segment = i; }
        }
        const from = Math.max(0, segment - rate * (type === 'Groan' ? .4 : .15));
        for (let variant = 0; variant < 2; variant++) {
            const start = Math.min(Math.max(0, recording.length - rate * duration), Math.round(from + variant * rate * .35));
            const excerpt = recording.slice(start, start + Math.round(duration * rate));
            let low = 0;
            for (let i = 0; i < excerpt.length; i++) {
                low += (variant ? .05 : .11) * (excerpt[i] - low);
                excerpt[i] = excerpt[i] * .85 + low * (variant ? .28 : .10);
            }
            write('Zombie' + type + (sourceIndex * 2 + variant), excerpt, duration, .77);
        }
    }
}
