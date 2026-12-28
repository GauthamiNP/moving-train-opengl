#include "scene.h"

#include <cmath>

#include "draw.h"

namespace {
constexpr float HORIZON = 298.0f;
constexpr float PLATFORM_TOP = 195.0f;
constexpr float PLATFORM_EDGE = 125.0f;

const Color WALL = {0.65f, 0.20f, 0.16f};
const Color ROOF = {0.53f, 0.36f, 0.14f};
const Color CREAM = {0.83f, 0.82f, 0.73f};

void drawSky(float time) {
    const Color top = mix({0.05f, 0.68f, 0.88f}, {0.01f, 0.01f, 0.06f}, night());
    const Color bottom = mix({0.66f, 0.92f, 0.97f}, {0.08f, 0.11f, 0.25f}, night());
    glBegin(GL_QUADS);
    glow(bottom);
    glVertex2f(0, HORIZON);
    glVertex2f(WORLD_W, HORIZON);
    glow(top);
    glVertex2f(WORLD_W, WORLD_H);
    glVertex2f(0, WORLD_H);
    glEnd();

    // Stars, scattered by a fixed formula and twinkling out of step
    if (night() > 0.0f) {
        for (int i = 0; i < 70; ++i) {
            const float x = std::fmod(i * 197.3f + 31.0f, WORLD_W);
            const float y = 400.0f + std::fmod(i * 83.7f, 145.0f);
            const float twinkle = 0.65f + 0.35f * std::sin(time * 2.0f + i * 1.7f);
            const float r = 0.9f + (i % 3) * 0.5f;
            glow({1, 1, 1}, night() * twinkle);
            ellipse(x, y, r, r);
        }
    }
}

void drawSunAndMoon() {
    // The sun sinks behind the mountains as the moon rises, and the reverse.
    const float sunY = 489.0f - 260.0f * night();
    glow({1.0f, 0.90f, 0.40f}, 0.25f);
    ellipse(100, sunY, 46, 46);
    glow({1.0f, 0.82f, 0.20f});
    ellipse(100, sunY, 34, 34);

    const float moonY = 229.0f + 260.0f * night();
    glow({0.95f, 0.95f, 0.90f}, night());
    ellipse(100, moonY, 32, 32);
    glow({0.80f, 0.80f, 0.77f}, night());
    ellipse(90, moonY + 9, 7, 6);
    ellipse(111, moonY - 4, 5, 5);
    ellipse(95, moonY - 14, 4, 3);
}

// A mountain with a shaded right side and a jagged snowcap.
void drawMountain(float cx, float peak, float halfWidth, Color c, bool snow) {
    const float base = HORIZON - 5;
    const float h = peak - base;
    paint(c);
    polygon({{cx - halfWidth, base}, {cx, peak}, {cx + halfWidth, base}});
    paint(mix(c, {0.10f, 0.12f, 0.20f}, 0.28f));
    polygon({{cx, peak}, {cx + halfWidth, base}, {cx + halfWidth * 0.18f, base}});
    if (!snow) return;

    // Points on the slopes, t of the way down from the peak
    const auto slope = [&](float t, float side) {
        return Point{cx + side * halfWidth * t, peak - h * t};
    };
    const Point l = slope(0.30f, -1), r = slope(0.30f, 1);
    const Point top = {cx, peak};
    paint({0.97f, 0.98f, 1.0f});
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(top.x, top.y);
    glVertex2f(l.x, l.y);
    glVertex2f(cx - halfWidth * 0.17f, peak - h * 0.22f);
    glVertex2f(cx - halfWidth * 0.08f, peak - h * 0.36f);
    glVertex2f(cx + halfWidth * 0.02f, peak - h * 0.23f);
    glVertex2f(cx + halfWidth * 0.12f, peak - h * 0.35f);
    glVertex2f(cx + halfWidth * 0.19f, peak - h * 0.24f);
    glVertex2f(r.x, r.y);
    glEnd();
}

void drawMountains() {
    const Color far = {0.55f, 0.65f, 0.78f};
    drawMountain(40, 425, 190, far, true);
    drawMountain(330, 450, 230, far, true);
    drawMountain(700, 455, 230, far, true);
    drawMountain(1010, 440, 220, far, true);

    const Color near = {0.38f, 0.48f, 0.56f};
    drawMountain(185, 400, 170, near, true);
    drawMountain(520, 385, 180, near, false);
    drawMountain(890, 395, 170, near, true);
    drawMountain(1110, 375, 140, near, false);
}

void drawCloud(float x, float y, float s) {
    paint({1, 1, 1});
    ellipse(x - 50 * s, y, 24 * s, 17 * s);
    ellipse(x - 22 * s, y + 8 * s, 30 * s, 21 * s);
    ellipse(x + 14 * s, y + 10 * s, 32 * s, 22 * s);
    ellipse(x + 48 * s, y, 26 * s, 17 * s);
    ellipse(x, y - 7 * s, 44 * s, 17 * s);
}

void drawClouds(float time) {
    const float span = WORLD_W + 240.0f;  // wrap once fully off screen
    drawCloud(std::fmod(490.0f + time * 9.0f, span) - 120.0f, 488, 1.0f);
    drawCloud(std::fmod(715.0f + time * 9.0f, span) - 120.0f, 478, 1.15f);
    drawCloud(std::fmod(1100.0f + time * 6.0f, span) - 120.0f, 505, 0.75f);
}

void drawPine(float x, float base, float h) {
    paint({0.36f, 0.22f, 0.13f});
    rect(x - h * 0.05f, base, x + h * 0.05f, base + h * 0.2f);
    for (int i = 0; i < 3; ++i) {
        const float y = base + h * (0.15f + 0.24f * i);
        const float w = h * (0.30f - 0.07f * i);
        paint({0.06f + 0.02f * i, 0.34f + 0.04f * i, 0.18f + 0.01f * i});
        polygon({{x - w, y}, {x, y + h * 0.38f}, {x + w, y}});
    }
}

void drawForest() {
    paint({0.16f, 0.70f, 0.18f});
    rect(0, PLATFORM_TOP, WORLD_W, HORIZON);
    paint({0.22f, 0.76f, 0.24f});
    ellipse(170, HORIZON - 8, 260, 24);
    ellipse(960, HORIZON - 8, 240, 20);

    for (int i = 0; i < 26; ++i) {
        const float x = 12.0f + i * 43.5f;
        drawPine(x, 282.0f + (i * 7) % 11, 46.0f + (i * 17) % 27);
    }
}

void drawFence(float x1, float x2) {
    paint({0.60f, 0.24f, 0.17f});
    rect(x1, 209, x2, 216);
    rect(x1, 231, x2, 238);
    for (float x = x1 + 5; x + 10 <= x2; x += 48)
        polygon({{x, PLATFORM_TOP}, {x + 10, PLATFORM_TOP}, {x + 10, 242}, {x + 5, 251}, {x, 242}});
}

void drawRoundTree(float x) {
    paint({0.45f, 0.27f, 0.14f});
    rect(x - 7, 145, x + 7, 185);
    paint({0.09f, 0.37f, 0.10f});
    ellipse(x - 27, 192, 25, 21);
    ellipse(x + 27, 192, 25, 21);
    ellipse(x, 192, 30, 22);
    ellipse(x, 216, 36, 28);
    ellipse(x, 242, 23, 21);
    paint({0.15f, 0.48f, 0.15f});
    ellipse(x - 9, 236, 11, 9);
    ellipse(x - 21, 208, 12, 9);
    ellipse(x + 15, 202, 13, 9);
}

void drawBench(float x) {
    paint({1.0f, 0.49f, 0.13f});
    rect(x + 10, 149, x + 25, 164);
    rect(x + 70, 149, x + 85, 164);
    paint({0.20f, 0.20f, 0.22f});
    rect(x, 164, x + 95, 169);
}

void drawArch(float x) {
    paint(CREAM);
    polygon({{x, PLATFORM_TOP}, {x + 150, PLATFORM_TOP}, {x + 150, 313},
             {x + 126, 332}, {x + 24, 332}, {x, 313}});
}

void drawStationWindow(float x) {
    glow(mix({0.11f, 0.54f, 0.77f}, {1.0f, 0.80f, 0.36f}, night()));
    rect(x, 235, x + 100, 294);
    paint({0.08f, 0.10f, 0.14f});
    rect(x + 49, 235, x + 51, 294);
    rect(x, 263, x + 100, 265);
}

void drawBuilding() {
    paint(ROOF);
    polygon({{350, 274}, {400, 274}, {400, 312}});
    polygon({{947, 274}, {997, 274}, {947, 312}});
    paint(WALL);
    rect(400, PLATFORM_TOP, 947, 353);
    paint(ROOF);
    polygon({{352, 353}, {995, 353}, {898, 392}, {450, 392}});

    for (float x : {424.0f, 598.0f, 772.0f}) drawArch(x);
    drawStationWindow(449);
    drawStationWindow(797);

    paint({0.29f, 0.29f, 0.30f});
    rect(623, PLATFORM_TOP, 723, 294);
    paint({0.18f, 0.18f, 0.19f});
    rect(672, PLATFORM_TOP, 674, 294);
    paint({0.85f, 0.72f, 0.30f});
    ellipse(664, 242, 3, 3);
    ellipse(682, 242, 3, 3);

    // Name board
    paint({0.45f, 0.32f, 0.30f});
    rect(578, 392, 588, 402);
    rect(768, 392, 778, 402);
    paint({0.38f, 0.22f, 0.20f});
    polygon({{558, 399}, {798, 399}, {798, 424}, {780, 431}, {576, 431}, {558, 424}});
    glow({1, 1, 1});
    textCentered("RAILWAY STATION", 678, 407, 14);
}

void drawLamp(float cx, float cy, Color c, bool lit) {
    if (lit) {
        glow(c, 0.25f + 0.15f * night());
        ellipse(cx, cy, 27, 25);
        glow(c);
    } else {
        paint(mix(c, {0.05f, 0.05f, 0.05f}, 0.80f));
    }
    ellipse(cx, cy, 16, 14);
}

void drawSignal(bool red) {
    paint({0.35f, 0.36f, 0.40f});
    rect(1057, PLATFORM_EDGE, 1067, 274);
    rect(1046, PLATFORM_EDGE, 1078, PLATFORM_EDGE + 7);
    paint({0.62f, 0.62f, 0.64f});
    rect(1038, 294, 1086, 372);
    drawLamp(1062, 352, {1.0f, 0.16f, 0.10f}, red);
    drawLamp(1062, 314, {0.15f, 0.90f, 0.25f}, !red);
    paint({0.35f, 0.36f, 0.40f});
    rect(1057, 274, 1067, 294);
}

void drawPlatformAndTrack() {
    paint({0.50f, 0.55f, 0.70f});
    rect(0, PLATFORM_EDGE, WORLD_W, PLATFORM_TOP);
    paint({1, 1, 1});
    rect(0, 117, WORLD_W, PLATFORM_EDGE);
    paint(WALL);
    rect(0, 79, WORLD_W, 117);

    // Track bed, sleepers, rails
    paint({0.13f, 0.12f, 0.12f});
    rect(0, 0, WORLD_W, 79);
    paint({0.57f, 0.55f, 0.35f});
    for (float x = 10; x < WORLD_W; x += 70) rect(x, 14, x + 50, 62);
    paint({0.62f, 0.64f, 0.68f});
    rect(0, 7, WORLD_W, 12);
    rect(0, 54, WORLD_W, 59);
}
}  // namespace

void drawBackground(float time) {
    drawSky(time);
    drawSunAndMoon();
    drawMountains();
    drawClouds(time);
    drawForest();
}

void drawStation(bool signalIsRed) {
    drawFence(0, 400);
    drawFence(947, WORLD_W);
    drawPlatformAndTrack();
    drawBuilding();
    for (float x : {58.0f, 307.0f, 1010.0f}) drawRoundTree(x);
    for (float x : {130.0f, 380.0f, 828.0f}) drawBench(x);
    drawSignal(signalIsRed);
}
