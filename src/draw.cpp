#include "draw.h"

#include <cmath>

static float nightAmount = 0.0f;

Color mix(Color a, Color b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

void setNight(float amount) { nightAmount = amount; }
float night() { return nightAmount; }

void paint(Color c, float alpha) {
    // Moonlight: everything gets darker, blue the least.
    const Color dark = {c.r * 0.30f, c.g * 0.34f, c.b * 0.46f};
    glow(mix(c, dark, nightAmount), alpha);
}

void glow(Color c, float alpha) { glColor4f(c.r, c.g, c.b, alpha); }

void rect(float x1, float y1, float x2, float y2) { glRectf(x1, y1, x2, y2); }

void polygon(std::initializer_list<Point> points) {
    glBegin(GL_POLYGON);
    for (const Point& p : points) glVertex2f(p.x, p.y);
    glEnd();
}

void ellipse(float cx, float cy, float rx, float ry) {
    const int segments = 48;
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; ++i) {
        const float a = 2.0f * PI * i / segments;
        glVertex2f(cx + rx * std::cos(a), cy + ry * std::sin(a));
    }
    glEnd();
}

void line(float x1, float y1, float x2, float y2, float thickness) {
    // Drawn as a quad so that the thickness scales with the window.
    const float dx = x2 - x1, dy = y2 - y1;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len == 0.0f) return;
    const float nx = -dy / len * thickness / 2, ny = dx / len * thickness / 2;
    polygon({{x1 + nx, y1 + ny}, {x2 + nx, y2 + ny}, {x2 - nx, y2 - ny}, {x1 - nx, y1 - ny}});
}

void textCentered(const char* text, float cx, float y, float height) {
    float width = 0.0f;
    for (const char* c = text; *c; ++c) width += glutStrokeWidth(GLUT_STROKE_ROMAN, *c);

    const float scale = height / 100.0f;  // capitals are about 100 units tall
    glPushMatrix();
    glTranslatef(cx - width * scale / 2, y, 0);
    glScalef(scale, scale, 1);
    for (const char* c = text; *c; ++c) glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    glPopMatrix();
}
