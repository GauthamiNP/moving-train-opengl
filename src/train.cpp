#include "train.h"

#include <algorithm>
#include <cmath>

#include "draw.h"

namespace {
constexpr float MAX_SPEED = 210.0f;
constexpr float ACCELERATION = 60.0f;
constexpr float BRAKING = 70.0f;
constexpr float HARD_BRAKING = 160.0f;
constexpr float STOP_X = 1025.0f;       // the nose stops here, just before the signal

constexpr float ENGINE_LENGTH = 450.0f;
constexpr float COACH_LENGTH = 400.0f;
constexpr float COACH_GAP = 24.0f;
constexpr int COACHES = 3;
constexpr float TRAIN_LENGTH = ENGINE_LENGTH + COACHES * (COACH_LENGTH + COACH_GAP);

constexpr float WHEEL_R = 36.0f;
constexpr float RAIL_Y = 12.0f;
constexpr float CHIMNEY_X = -122.0f;    // measured back from the nose
constexpr float PUFF_LIFE = 3.0f;

const Color ORANGE = {1.00f, 0.49f, 0.13f};
const Color CAB = {1.00f, 0.31f, 0.11f};
const Color BLUE = {0.11f, 0.54f, 0.77f};
const Color GREEN = {0.21f, 0.37f, 0.23f};
const Color BROWN = {0.28f, 0.17f, 0.15f};
const Color BLACK = {0.05f, 0.05f, 0.05f};

// Windows are white by day and warmly lit by night.
void paintWindow() { glow(mix({0.95f, 0.98f, 1.0f}, {1.0f, 0.86f, 0.48f}, night())); }
}  // namespace

void Train::start() {
    if (active) return;
    active = true;
    front = 0.0f;
    speed = MAX_SPEED;
}

void Train::update(float dt, bool signalIsRed) {
    for (Puff& p : smoke) {
        p.age += dt;
        p.y += 34.0f * dt;
        p.x -= 12.0f * dt;
    }
    smoke.erase(std::remove_if(smoke.begin(), smoke.end(),
                               [](const Puff& p) { return p.age > PUFF_LIFE; }),
                smoke.end());
    if (!active) return;

    speed = std::min(MAX_SPEED, speed + ACCELERATION * dt);

    // On red, follow the braking curve v = sqrt(2 a d) to the stopping point.
    // A train that is already too close to stop carries on past the signal.
    const float distance = STOP_X - front;
    const bool canStop = distance >= 0.0f && speed * speed <= 2 * HARD_BRAKING * distance + 400.0f;
    if (signalIsRed && canStop) {
        const float limit = std::sqrt(2 * BRAKING * distance);
        if (speed > limit) speed = std::max(limit, speed - (HARD_BRAKING + ACCELERATION) * dt);
        if (distance < 0.5f) speed = 0.0f;
        else speed = std::min(std::max(speed, 4.0f), distance / dt);
    }

    front += speed * dt;
    wheelAngle -= speed * dt / WHEEL_R;

    // Puffs come faster as the train speeds up, and slowly when it waits.
    puffTimer -= dt * (0.35f + speed / MAX_SPEED);
    if (puffTimer <= 0.0f) {
        smoke.push_back({front + CHIMNEY_X, 240.0f, 0.0f});
        puffTimer = 0.28f;
    }

    if (front - TRAIN_LENGTH > WORLD_W) active = false;
}

void Train::draw() const {
    drawSmoke();
    if (!active) return;

    for (int i = 0; i < COACHES; ++i)
        drawCoach(front - ENGINE_LENGTH - COACH_GAP - i * (COACH_LENGTH + COACH_GAP) - COACH_LENGTH);
    drawEngine();
}

void Train::drawSmoke() const {
    for (const Puff& p : smoke) {
        const float t = p.age / PUFF_LIFE;
        const float r = 9.0f + 24.0f * t;
        paint({0.93f, 0.93f, 0.95f}, 0.6f * (1.0f - t));
        ellipse(p.x, p.y, r, r * 0.85f);
    }
}

void Train::drawWheel(float x, float y, float r) const {
    paint(BLACK);
    ellipse(x, y, r, r);
    paint({0.42f, 0.20f, 0.17f});
    ellipse(x, y, r * 0.86f, r * 0.86f);
    paint({0.62f, 0.36f, 0.28f});
    for (int i = 0; i < 4; ++i) {
        const float a = wheelAngle * WHEEL_R / r + i * PI / 4;
        const float dx = std::cos(a) * r * 0.82f, dy = std::sin(a) * r * 0.82f;
        line(x - dx, y - dy, x + dx, y + dy, 3.0f);
    }
    paint(BLACK);
    ellipse(x, y, r * 0.22f, r * 0.22f);
}

void Train::drawEngine() const {
    glPushMatrix();
    glTranslatef(front, 0, 0);  // the nose is at x = 0, the rest is behind it

    // Headlight beam, only visible in the dark
    if (night() > 0.0f) {
        glBegin(GL_TRIANGLES);
        glow({1.0f, 0.95f, 0.65f}, 0.45f * night());
        glVertex2f(-38, 158);
        glow({1.0f, 0.95f, 0.65f}, 0.0f);
        glVertex2f(330, 215);
        glVertex2f(330, 40);
        glEnd();
    }

    // Chassis with the cowcatcher in front
    paint(BLUE);
    polygon({{-450, 48}, {0, 48}, {-50, 104}, {-450, 104}});

    // Boiler
    paint(ORANGE);
    rect(-245, 104, -52, 180);
    paint(BLACK);
    for (float x : {-232.0f, -212.0f, -70.0f}) rect(x, 104, x + 9, 180);
    polygon({{-52, 180}, {-24, 180}, {-52, 164}});

    // Chimney
    paint({0.10f, 0.50f, 0.88f});
    rect(-146, 180, -98, 218);
    paint(BROWN);
    rect(-157, 218, -87, 236);

    // Headlight
    glow({1.0f, 0.90f, 0.25f});
    ellipse(-46, 152, 8, 13);

    // Cab
    paint(CAB);
    rect(-450, 104, -245, 262);
    paintWindow();
    rect(-433, 146, -262, 250);
    paint(BROWN);
    rect(-462, 262, -235, 280);

    // Driver, who sits in the lit cab and so stays visible at night
    glow({0.16f, 0.24f, 0.45f});
    polygon({{-365, 146}, {-305, 146}, {-313, 184}, {-357, 184}});
    glow({0.85f, 0.62f, 0.46f});
    ellipse(-335, 202, 17, 19);
    glow({0.16f, 0.24f, 0.45f});
    rect(-353, 209, -311, 223);

    drawWheel(-385, RAIL_Y + WHEEL_R, WHEEL_R);
    drawWheel(-300, RAIL_Y + WHEEL_R, WHEEL_R);
    drawWheel(-190, RAIL_Y + 28, 28);
    drawWheel(-110, RAIL_Y + 28, 28);

    // Coupling rod, turning with the two big wheels
    const float rx = std::cos(wheelAngle) * 18, ry = std::sin(wheelAngle) * 18;
    paint({0.75f, 0.76f, 0.80f});
    line(-385 + rx, RAIL_Y + WHEEL_R + ry, -300 + rx, RAIL_Y + WHEEL_R + ry, 7);

    glPopMatrix();
}

void Train::drawCoach(float x) const {
    glPushMatrix();
    glTranslatef(x, 0, 0);

    paint(BLACK);
    rect(COACH_LENGTH, 58, COACH_LENGTH + COACH_GAP, 68);  // coupling to the vehicle ahead

    paint(GREEN);
    rect(0, 48, COACH_LENGTH, 238);
    paint({0.80f, 0.70f, 0.35f});
    rect(0, 122, COACH_LENGTH, 128);
    paint(BROWN);
    rect(-9, 238, COACH_LENGTH + 9, 250);

    for (float w : {16.0f, 144.0f, 272.0f}) {
        paintWindow();
        rect(w, 142, w + 112, 226);
        paint(GREEN);
        rect(w + 53, 142, w + 59, 226);
    }

    drawWheel(75, RAIL_Y + WHEEL_R, WHEEL_R);
    drawWheel(COACH_LENGTH - 75, RAIL_Y + WHEEL_R, WHEEL_R);
    glPopMatrix();
}
