// The train: how it moves, and how it is drawn.
#pragma once

#include <vector>

class Train {
public:
    void start();                             // enter from the left, if not already on screen
    void update(float dt, bool signalIsRed);
    void draw() const;

    bool running() const { return active; }
    bool stopped() const { return active && speed == 0.0f; }

private:
    struct Puff { float x, y, age; };

    void drawEngine() const;
    void drawCoach(float x) const;
    void drawWheel(float x, float y, float r) const;
    void drawSmoke() const;

    bool active = false;
    float front = 0.0f;        // x of the engine's nose
    float speed = 0.0f;        // units per second
    float wheelAngle = 0.0f;   // radians
    float puffTimer = 0.0f;
    std::vector<Puff> smoke;
};
