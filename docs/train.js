// WebGL port of the C++ program in ../src, for playing in a browser.
// It uses the same coordinates, colours and train physics.
'use strict';

const WORLD_W = 1100, WORLD_H = 550, PI = Math.PI;

// ---------------------------------------------------------------- draw.cpp

const canvas = document.getElementById('scene');
const gl = canvas.getContext('webgl', { alpha: false, antialias: true });

let vertices = [];            // x, y, r, g, b, a for each corner of each triangle
let color = [1, 1, 1, 1];
let originX = 0;
let night = 0;                // 0 = full day, 1 = full night

const lerp = (a, b, t) => a + (b - a) * t;
const mix = (a, b, t) => a.map((v, i) => lerp(v, b[i], t));

function glow(c, alpha = 1) { color = [c[0], c[1], c[2], alpha]; }  // never darkened
function paint(c, alpha = 1) {                                      // affected by day/night
  glow(mix(c, [c[0] * 0.30, c[1] * 0.34, c[2] * 0.46], night), alpha);
}

function vertex(x, y, c = color) { vertices.push(x + originX, y, c[0], c[1], c[2], c[3]); }

function polygon(points) {    // a fan around the first point
  for (let i = 1; i + 1 < points.length; i++)
    for (const p of [points[0], points[i], points[i + 1]]) vertex(p[0], p[1]);
}

function rect(x1, y1, x2, y2) { polygon([[x1, y1], [x2, y1], [x2, y2], [x1, y2]]); }

function ellipse(cx, cy, rx, ry) {
  const points = [];
  for (let i = 0; i < 48; i++) {
    const a = 2 * PI * i / 48;
    points.push([cx + rx * Math.cos(a), cy + ry * Math.sin(a)]);
  }
  polygon(points);
}

function line(x1, y1, x2, y2, thickness) {
  const len = Math.hypot(x2 - x1, y2 - y1);
  if (len === 0) return;
  const nx = -(y2 - y1) / len * thickness / 2, ny = (x2 - x1) / len * thickness / 2;
  polygon([[x1 + nx, y1 + ny], [x2 + nx, y2 + ny], [x2 - nx, y2 - ny], [x1 - nx, y1 - ny]]);
}

// GLUT's stroke font isn't available here, so these are the letters the sign needs.
// Each letter is a list of strokes on a grid 4 wide and 6 tall.
const LETTERS = {
  A: [[0, 0, 2, 6, 4, 0], [0.8, 2.2, 3.2, 2.2]],
  I: [[2, 0, 2, 6]],
  L: [[0.4, 6, 0.4, 0, 3.8, 0]],
  N: [[0.2, 0, 0.2, 6, 3.8, 0, 3.8, 6]],
  O: [[1.3, 0, 0, 1.6, 0, 4.4, 1.3, 6, 2.7, 6, 4, 4.4, 4, 1.6, 2.7, 0, 1.3, 0]],
  R: [[0.3, 0, 0.3, 6, 2.8, 6, 3.7, 5.2, 3.7, 3.8, 2.8, 3, 0.3, 3], [2.2, 3, 3.8, 0]],
  S: [[3.8, 5, 2.8, 6, 1.2, 6, 0.2, 5, 0.2, 4, 1, 3.2, 3, 2.8, 3.8, 2, 3.8, 1, 2.8, 0, 1.2, 0, 0.2, 1]],
  T: [[0, 6, 4, 6], [2, 6, 2, 0]],
  W: [[0, 6, 1, 0, 2, 5, 3, 0, 4, 6]],
  Y: [[0, 6, 2, 3, 4, 6], [2, 3, 2, 0]],
};

function textCentered(text, cx, y, height) {
  const s = height / 6, advance = 5.4 * s;
  let x = cx - (text.length * advance - 1.4 * s) / 2;
  for (const letter of text) {
    for (const p of LETTERS[letter] || [])
      for (let i = 0; i + 3 < p.length; i += 2)
        line(x + p[i] * s, y + p[i + 1] * s, x + p[i + 2] * s, y + p[i + 3] * s, 1.7);
    x += advance;
  }
}

// --------------------------------------------------------------- scene.cpp

const HORIZON = 298, PLATFORM_TOP = 195, PLATFORM_EDGE = 125;
const WALL = [0.65, 0.20, 0.16], ROOF = [0.53, 0.36, 0.14], CREAM = [0.83, 0.82, 0.73];

function drawSky(time) {
  const top = [...mix([0.05, 0.68, 0.88], [0.01, 0.01, 0.06], night), 1];
  const bottom = [...mix([0.66, 0.92, 0.97], [0.08, 0.11, 0.25], night), 1];
  for (const [x, y, c] of [[0, HORIZON, bottom], [WORLD_W, HORIZON, bottom], [WORLD_W, WORLD_H, top],
                           [0, HORIZON, bottom], [WORLD_W, WORLD_H, top], [0, WORLD_H, top]])
    vertex(x, y, c);

  if (night > 0) {
    for (let i = 0; i < 70; i++) {
      const r = 0.9 + (i % 3) * 0.5;
      glow([1, 1, 1], night * (0.65 + 0.35 * Math.sin(time * 2 + i * 1.7)));
      ellipse((i * 197.3 + 31) % WORLD_W, 400 + (i * 83.7) % 145, r, r);
    }
  }
}

function drawSunAndMoon() {
  const sunY = 489 - 260 * night, moonY = 229 + 260 * night;
  glow([1, 0.90, 0.40], 0.25); ellipse(100, sunY, 46, 46);
  glow([1, 0.82, 0.20]); ellipse(100, sunY, 34, 34);
  glow([0.95, 0.95, 0.90], night); ellipse(100, moonY, 32, 32);
  glow([0.80, 0.80, 0.77], night);
  ellipse(90, moonY + 9, 7, 6);
  ellipse(111, moonY - 4, 5, 5);
  ellipse(95, moonY - 14, 4, 3);
}

function drawMountain(cx, peak, half, c, snow) {
  const base = HORIZON - 5, h = peak - base;
  paint(c);
  polygon([[cx - half, base], [cx, peak], [cx + half, base]]);
  paint(mix(c, [0.10, 0.12, 0.20], 0.28));
  polygon([[cx, peak], [cx + half, base], [cx + half * 0.18, base]]);
  if (!snow) return;
  paint([0.97, 0.98, 1]);
  polygon([[0, 0], [-0.30, 0.30], [-0.17, 0.22], [-0.08, 0.36], [0.02, 0.23],
           [0.12, 0.35], [0.19, 0.24], [0.30, 0.30]].map(([x, d]) => [cx + half * x, peak - h * d]));
}

function drawMountains() {
  const far = [0.55, 0.65, 0.78], near = [0.38, 0.48, 0.56];
  drawMountain(40, 425, 190, far, true);
  drawMountain(330, 450, 230, far, true);
  drawMountain(700, 455, 230, far, true);
  drawMountain(1010, 440, 220, far, true);
  drawMountain(185, 400, 170, near, true);
  drawMountain(520, 385, 180, near, false);
  drawMountain(890, 395, 170, near, true);
  drawMountain(1110, 375, 140, near, false);
}

function drawCloud(x, y, s) {
  paint([1, 1, 1]);
  ellipse(x - 50 * s, y, 24 * s, 17 * s);
  ellipse(x - 22 * s, y + 8 * s, 30 * s, 21 * s);
  ellipse(x + 14 * s, y + 10 * s, 32 * s, 22 * s);
  ellipse(x + 48 * s, y, 26 * s, 17 * s);
  ellipse(x, y - 7 * s, 44 * s, 17 * s);
}

function drawClouds(time) {
  const span = WORLD_W + 240;
  drawCloud((490 + time * 9) % span - 120, 488, 1);
  drawCloud((715 + time * 9) % span - 120, 478, 1.15);
  drawCloud((1100 + time * 6) % span - 120, 505, 0.75);
}

function drawPine(x, base, h) {
  paint([0.36, 0.22, 0.13]);
  rect(x - h * 0.05, base, x + h * 0.05, base + h * 0.2);
  for (let i = 0; i < 3; i++) {
    const y = base + h * (0.15 + 0.24 * i), w = h * (0.30 - 0.07 * i);
    paint([0.06 + 0.02 * i, 0.34 + 0.04 * i, 0.18 + 0.01 * i]);
    polygon([[x - w, y], [x, y + h * 0.38], [x + w, y]]);
  }
}

function drawForest() {
  paint([0.16, 0.70, 0.18]); rect(0, PLATFORM_TOP, WORLD_W, HORIZON);
  paint([0.22, 0.76, 0.24]);
  ellipse(170, HORIZON - 8, 260, 24);
  ellipse(960, HORIZON - 8, 240, 20);
  for (let i = 0; i < 26; i++) drawPine(12 + i * 43.5, 282 + (i * 7) % 11, 46 + (i * 17) % 27);
}

function drawFence(x1, x2) {
  paint([0.60, 0.24, 0.17]);
  rect(x1, 209, x2, 216);
  rect(x1, 231, x2, 238);
  for (let x = x1 + 5; x + 10 <= x2; x += 48)
    polygon([[x, PLATFORM_TOP], [x + 10, PLATFORM_TOP], [x + 10, 242], [x + 5, 251], [x, 242]]);
}

function drawRoundTree(x) {
  paint([0.45, 0.27, 0.14]); rect(x - 7, 145, x + 7, 185);
  paint([0.09, 0.37, 0.10]);
  ellipse(x - 27, 192, 25, 21);
  ellipse(x + 27, 192, 25, 21);
  ellipse(x, 192, 30, 22);
  ellipse(x, 216, 36, 28);
  ellipse(x, 242, 23, 21);
  paint([0.15, 0.48, 0.15]);
  ellipse(x - 9, 236, 11, 9);
  ellipse(x - 21, 208, 12, 9);
  ellipse(x + 15, 202, 13, 9);
}

function drawBench(x) {
  paint([1, 0.49, 0.13]);
  rect(x + 10, 149, x + 25, 164);
  rect(x + 70, 149, x + 85, 164);
  paint([0.20, 0.20, 0.22]);
  rect(x, 164, x + 95, 169);
}

function drawStationWindow(x) {
  glow(mix([0.11, 0.54, 0.77], [1, 0.80, 0.36], night)); rect(x, 235, x + 100, 294);
  paint([0.08, 0.10, 0.14]);
  rect(x + 49, 235, x + 51, 294);
  rect(x, 263, x + 100, 265);
}

function drawBuilding() {
  paint(ROOF);
  polygon([[350, 274], [400, 274], [400, 312]]);
  polygon([[947, 274], [997, 274], [947, 312]]);
  paint(WALL); rect(400, PLATFORM_TOP, 947, 353);
  paint(ROOF); polygon([[352, 353], [995, 353], [898, 392], [450, 392]]);
  paint(CREAM);
  for (const x of [424, 598, 772])
    polygon([[x, PLATFORM_TOP], [x + 150, PLATFORM_TOP], [x + 150, 313], [x + 126, 332], [x + 24, 332], [x, 313]]);
  drawStationWindow(449);
  drawStationWindow(797);

  paint([0.29, 0.29, 0.30]); rect(623, PLATFORM_TOP, 723, 294);
  paint([0.18, 0.18, 0.19]); rect(672, PLATFORM_TOP, 674, 294);
  paint([0.85, 0.72, 0.30]);
  ellipse(664, 242, 3, 3);
  ellipse(682, 242, 3, 3);

  paint([0.45, 0.32, 0.30]);
  rect(578, 392, 588, 402);
  rect(768, 392, 778, 402);
  paint([0.38, 0.22, 0.20]);
  polygon([[558, 399], [798, 399], [798, 424], [780, 431], [576, 431], [558, 424]]);
  glow([1, 1, 1]);
  textCentered('RAILWAY STATION', 678, 408, 13);
}

function drawLamp(cx, cy, c, lit) {
  if (lit) {
    glow(c, 0.25 + 0.15 * night); ellipse(cx, cy, 27, 25);
    glow(c);
  } else {
    paint(mix(c, [0.05, 0.05, 0.05], 0.80));
  }
  ellipse(cx, cy, 16, 14);
}

function drawSignal(red) {
  paint([0.35, 0.36, 0.40]);
  rect(1057, PLATFORM_EDGE, 1067, 294);
  rect(1046, PLATFORM_EDGE, 1078, PLATFORM_EDGE + 7);
  paint([0.62, 0.62, 0.64]); rect(1038, 294, 1086, 372);
  drawLamp(1062, 352, [1, 0.16, 0.10], red);
  drawLamp(1062, 314, [0.15, 0.90, 0.25], !red);
}

function drawPlatformAndTrack() {
  paint([0.50, 0.55, 0.70]); rect(0, PLATFORM_EDGE, WORLD_W, PLATFORM_TOP);
  paint([1, 1, 1]); rect(0, 117, WORLD_W, PLATFORM_EDGE);
  paint(WALL); rect(0, 79, WORLD_W, 117);
  paint([0.13, 0.12, 0.12]); rect(0, 0, WORLD_W, 79);
  paint([0.57, 0.55, 0.35]);
  for (let x = 10; x < WORLD_W; x += 70) rect(x, 14, x + 50, 62);
  paint([0.62, 0.64, 0.68]);
  rect(0, 7, WORLD_W, 12);
  rect(0, 54, WORLD_W, 59);
}

function drawScene(time, red) {
  drawSky(time);
  drawSunAndMoon();
  drawMountains();
  drawClouds(time);
  drawForest();
  drawFence(0, 400);
  drawFence(947, WORLD_W);
  drawPlatformAndTrack();
  drawBuilding();
  for (const x of [58, 307, 1010]) drawRoundTree(x);
  for (const x of [130, 380, 828]) drawBench(x);
  drawSignal(red);
}

// --------------------------------------------------------------- train.cpp

const MAX_SPEED = 210, ACCELERATION = 60, BRAKING = 70, HARD_BRAKING = 160;
const STOP_X = 1025;          // the nose stops here, just before the signal
const ENGINE_LENGTH = 450, COACH_LENGTH = 400, COACH_GAP = 24, COACHES = 3;
const TRAIN_LENGTH = ENGINE_LENGTH + COACHES * (COACH_LENGTH + COACH_GAP);
const WHEEL_R = 36, RAIL_Y = 12, PUFF_LIFE = 3;
const BROWN = [0.28, 0.17, 0.15], BLACK = [0.05, 0.05, 0.05], GREEN = [0.21, 0.37, 0.23];

const train = { active: false, front: 0, speed: 0, wheelAngle: 0, puffTimer: 0, smoke: [] };

function startTrain() {
  if (train.active) return;
  train.active = true;
  train.front = 0;
  train.speed = MAX_SPEED;
}

function updateTrain(dt, red) {
  for (const p of train.smoke) { p.age += dt; p.y += 34 * dt; p.x -= 12 * dt; }
  train.smoke = train.smoke.filter(p => p.age <= PUFF_LIFE);
  if (!train.active) return;

  let speed = Math.min(MAX_SPEED, train.speed + ACCELERATION * dt);

  // On red, follow the braking curve v = sqrt(2 a d) to the stopping point.
  // A train that is already too close to stop carries on past the signal.
  const distance = STOP_X - train.front;
  if (red && distance >= 0 && speed * speed <= 2 * HARD_BRAKING * distance + 400) {
    const limit = Math.sqrt(2 * BRAKING * distance);
    if (speed > limit) speed = Math.max(limit, speed - (HARD_BRAKING + ACCELERATION) * dt);
    speed = distance < 0.5 ? 0 : Math.min(Math.max(speed, 4), distance / dt);
  }
  train.speed = speed;
  train.front += speed * dt;
  train.wheelAngle -= speed * dt / WHEEL_R;

  train.puffTimer -= dt * (0.35 + speed / MAX_SPEED);
  if (train.puffTimer <= 0) {
    train.smoke.push({ x: train.front - 122, y: 240, age: 0 });
    train.puffTimer = 0.28;
  }
  if (train.front - TRAIN_LENGTH > WORLD_W) train.active = false;
}

function paintWindow() { glow(mix([0.95, 0.98, 1], [1, 0.86, 0.48], night)); }

function drawWheel(x, y, r) {
  paint(BLACK); ellipse(x, y, r, r);
  paint([0.42, 0.20, 0.17]); ellipse(x, y, r * 0.86, r * 0.86);
  paint([0.62, 0.36, 0.28]);
  for (let i = 0; i < 4; i++) {
    const a = train.wheelAngle * WHEEL_R / r + i * PI / 4;
    const dx = Math.cos(a) * r * 0.82, dy = Math.sin(a) * r * 0.82;
    line(x - dx, y - dy, x + dx, y + dy, 3);
  }
  paint(BLACK); ellipse(x, y, r * 0.22, r * 0.22);
}

function drawEngine() {
  originX = train.front;      // the nose is at x = 0, the rest is behind it

  if (night > 0) {            // headlight beam
    vertex(-38, 158, [1, 0.95, 0.65, 0.45 * night]);
    vertex(330, 215, [1, 0.95, 0.65, 0]);
    vertex(330, 40, [1, 0.95, 0.65, 0]);
  }

  paint([0.11, 0.54, 0.77]); polygon([[-450, 48], [0, 48], [-50, 104], [-450, 104]]);
  paint([1, 0.49, 0.13]); rect(-245, 104, -52, 180);
  paint(BLACK);
  for (const x of [-232, -212, -70]) rect(x, 104, x + 9, 180);
  polygon([[-52, 180], [-24, 180], [-52, 164]]);

  paint([0.10, 0.50, 0.88]); rect(-146, 180, -98, 218);
  paint(BROWN); rect(-157, 218, -87, 236);
  glow([1, 0.90, 0.25]); ellipse(-46, 152, 8, 13);

  paint([1, 0.31, 0.11]); rect(-450, 104, -245, 262);
  paintWindow(); rect(-433, 146, -262, 250);
  paint(BROWN); rect(-462, 262, -235, 280);

  const uniform = [0.16, 0.24, 0.45];
  glow(uniform); polygon([[-365, 146], [-305, 146], [-313, 184], [-357, 184]]);
  glow([0.85, 0.62, 0.46]); ellipse(-335, 202, 17, 19);
  glow(uniform); rect(-353, 209, -311, 223);

  drawWheel(-385, RAIL_Y + WHEEL_R, WHEEL_R);
  drawWheel(-300, RAIL_Y + WHEEL_R, WHEEL_R);
  drawWheel(-190, RAIL_Y + 28, 28);
  drawWheel(-110, RAIL_Y + 28, 28);

  const rx = Math.cos(train.wheelAngle) * 18, ry = Math.sin(train.wheelAngle) * 18;
  paint([0.75, 0.76, 0.80]);
  line(-385 + rx, RAIL_Y + WHEEL_R + ry, -300 + rx, RAIL_Y + WHEEL_R + ry, 7);
  originX = 0;
}

function drawCoach(x) {
  originX = x;
  paint(BLACK); rect(COACH_LENGTH, 58, COACH_LENGTH + COACH_GAP, 68);
  paint(GREEN); rect(0, 48, COACH_LENGTH, 238);
  paint([0.80, 0.70, 0.35]); rect(0, 122, COACH_LENGTH, 128);
  paint(BROWN); rect(-9, 238, COACH_LENGTH + 9, 250);
  for (const w of [16, 144, 272]) {
    paintWindow(); rect(w, 142, w + 112, 226);
    paint(GREEN); rect(w + 53, 142, w + 59, 226);
  }
  drawWheel(75, RAIL_Y + WHEEL_R, WHEEL_R);
  drawWheel(COACH_LENGTH - 75, RAIL_Y + WHEEL_R, WHEEL_R);
  originX = 0;
}

function drawTrain() {
  for (const p of train.smoke) {
    const t = p.age / PUFF_LIFE, r = 9 + 24 * t;
    paint([0.93, 0.93, 0.95], 0.6 * (1 - t));
    ellipse(p.x, p.y, r, r * 0.85);
  }
  if (!train.active) return;
  for (let i = 0; i < COACHES; i++)
    drawCoach(train.front - ENGINE_LENGTH - COACH_GAP - i * (COACH_LENGTH + COACH_GAP) - COACH_LENGTH);
  drawEngine();
}

// ---------------------------------------------------------------- main.cpp

let signalIsRed = false, nightWanted = false, sceneTime = 0, lastTick = null;

const commands = {
  t: startTrain,
  r: () => { signalIsRed = true; },
  g: () => { signalIsRed = false; },
  d: () => { nightWanted = false; },
  n: () => { nightWanted = true; },
};
const buttons = {};
for (const b of document.querySelectorAll('button[data-key]')) {
  buttons[b.dataset.key] = b;
  b.addEventListener('click', () => { commands[b.dataset.key](); showState(); });
}
addEventListener('keydown', e => {
  if (e.ctrlKey || e.metaKey || e.altKey) return;  // leave browser shortcuts alone
  const command = commands[e.key.toLowerCase()];
  if (command) { command(); showState(); }
});

function showState() {
  buttons.r.setAttribute('aria-pressed', signalIsRed);
  buttons.g.setAttribute('aria-pressed', !signalIsRed);
  buttons.d.setAttribute('aria-pressed', !nightWanted);
  buttons.n.setAttribute('aria-pressed', nightWanted);
}

function setupWebGL() {
  const compile = (type, source) => {
    const shader = gl.createShader(type);
    gl.shaderSource(shader, source);
    gl.compileShader(shader);
    return shader;
  };
  const program = gl.createProgram();
  gl.attachShader(program, compile(gl.VERTEX_SHADER, `
    attribute vec2 position;
    attribute vec4 color;
    varying vec4 vColor;
    void main() {
      vColor = color;
      gl_Position = vec4(position / vec2(${WORLD_W / 2}.0, ${WORLD_H / 2}.0) - 1.0, 0.0, 1.0);
    }`));
  gl.attachShader(program, compile(gl.FRAGMENT_SHADER, `
    precision mediump float;
    varying vec4 vColor;
    void main() { gl_FragColor = vColor; }`));
  gl.linkProgram(program);
  gl.useProgram(program);

  gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
  const position = gl.getAttribLocation(program, 'position');
  const colorAt = gl.getAttribLocation(program, 'color');
  gl.enableVertexAttribArray(position);
  gl.enableVertexAttribArray(colorAt);
  gl.vertexAttribPointer(position, 2, gl.FLOAT, false, 24, 0);
  gl.vertexAttribPointer(colorAt, 4, gl.FLOAT, false, 24, 8);
  gl.enable(gl.BLEND);
  gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
}

function step(dt) {
  sceneTime += dt;
  night = nightWanted ? Math.min(1, night + dt / 1.5) : Math.max(0, night - dt / 1.5);
  updateTrain(dt, signalIsRed);
}

function render() {
  const w = Math.round(canvas.clientWidth * Math.min(devicePixelRatio, 2));
  if (canvas.width !== w) { canvas.width = w; canvas.height = Math.round(w / 2); }
  gl.viewport(0, 0, canvas.width, canvas.height);
  vertices = [];
  drawScene(sceneTime, signalIsRed);
  drawTrain();
  gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(vertices), gl.STREAM_DRAW);
  gl.drawArrays(gl.TRIANGLES, 0, vertices.length / 6);
}

function frame(now) {
  requestAnimationFrame(frame);
  // Cap the step so that the train doesn't jump after the tab was hidden.
  if (lastTick !== null) step(Math.min((now - lastTick) / 1000, 0.1));
  lastTick = now;
  render();
}

showState();
if (gl) {
  setupWebGL();
  canvas.addEventListener('webglcontextlost', e => e.preventDefault());
  canvas.addEventListener('webglcontextrestored', setupWebGL);
  if (!matchMedia('(prefers-reduced-motion: reduce)').matches) startTrain();
  requestAnimationFrame(frame);
} else {
  document.getElementById('note').textContent = 'This page needs WebGL, which this browser has turned off or does not support.';
  for (const b of Object.values(buttons)) b.disabled = true;
}
