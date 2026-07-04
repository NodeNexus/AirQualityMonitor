// AirQualityMonitor.ino: index 100 is the cleanest air seen since the start.
import { approach } from '../kit.js';
const SAMPLE_MS = 2000, WARMUP_MS = 60000, MIN_GAS_MV = 50;

export default {
  speed: 20,
  note: 'Time runs 20 times faster here, so the one-minute warm-up takes three seconds.',
  controls: [
    { type: 'range', id: 'people', label: 'People in the room', min: 0, max: 8, value: 1 },
    { type: 'switch', id: 'window', label: 'Window open', value: true },
    { type: 'range', id: 'warmth', label: 'Room temperature', min: 10, max: 40, step: 0.5, value: 25, unit: '°C' },
    { type: 'switch', id: 'gasSensor', label: 'Gas sensor connected', value: true },
  ],
  create: () => ({ air: 0, temperature: NaN, humidity: NaN, gasMv: 0, gasIndex: NaN, baselineMv: 0, nextSample: 0, now: 0 }),
  step(s, c, dt, now) {
    s.now = now;
    // The room: people add gas and moisture, an open window takes them away.
    s.air = approach(s.air, c.people * (c.window ? 0.06 : 0.42), c.window ? 1 / 120 : 1 / 400, dt);
    if (now < s.nextSample) return;
    s.nextSample = now + SAMPLE_MS;
    const wobble = Math.sin(now / 9000) * 3;
    s.temperature = c.warmth + c.people * 0.15 + Math.sin(now / 21000) * 0.1;
    s.humidity = 48 + s.air * 6 + wobble / 3;
    s.gasMv = c.gasSensor ? Math.round(420 * (1 + s.air) + wobble) : 4;
    if (now < WARMUP_MS || s.gasMv < MIN_GAS_MV) { s.gasIndex = NaN; return; }
    if (s.baselineMv === 0 || s.gasMv < s.baselineMv) s.baselineMv = s.gasMv;
    else s.baselineMv += (s.gasMv - s.baselineMv) * 0.00005;
    s.gasIndex = 100 * s.gasMv / s.baselineMv;
  },
  get: {
    '/api/state': (s) => ({ temperature: s.temperature, humidity: s.humidity, gasMv: s.gasMv, gasIndex: s.gasIndex, label: label(s) }),
  },
};

function label(s) {
  if (Number.isNaN(s.gasIndex)) return s.now < WARMUP_MS ? 'Warming up, about a minute' : 'The gas sensor is not responding';
  if (s.gasIndex < 130) return 'Clean';
  return s.gasIndex < 200 ? 'Getting stuffy' : 'Poor. Open a window';
}
