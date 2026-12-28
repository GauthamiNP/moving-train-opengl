// Small 2D drawing helpers on top of fixed-function OpenGL.
#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <initializer_list>

// The scene is laid out in these units, whatever the window size is.
constexpr float WORLD_W = 1100.0f;
constexpr float WORLD_H = 550.0f;
constexpr float PI = 3.14159265f;

struct Color { float r, g, b; };
struct Point { float x, y; };

Color mix(Color a, Color b, float t);

// 0 = full day, 1 = full night. paint() darkens colours to match.
void setNight(float amount);
float night();

void paint(Color c, float alpha = 1.0f);  // affected by day/night
void glow(Color c, float alpha = 1.0f);   // gives off light, so never darkened

void rect(float x1, float y1, float x2, float y2);
void polygon(std::initializer_list<Point> points);  // must be convex
void ellipse(float cx, float cy, float rx, float ry);
void line(float x1, float y1, float x2, float y2, float thickness);
void textCentered(const char* text, float cx, float y, float height);
