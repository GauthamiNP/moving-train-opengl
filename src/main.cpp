// Moving Train - a 2D computer graphics mini project in C++ and OpenGL (GLUT).

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "draw.h"
#include "scene.h"
#include "train.h"

namespace {
constexpr int FRAME_MS = 16;
constexpr float NIGHTFALL_SECONDS = 1.5f;
constexpr int RECORD_FPS = 20;

Train train;
bool signalIsRed = false;
bool nightWanted = false;
float sceneTime = 0.0f;
int lastTick = 0;

std::string recordDir;  // set by --record
int recordFrame = 0;

void handleCommand(int key) {
    switch (key) {
        case 't': case 'T': train.start(); break;
        case 'r': case 'R': signalIsRed = true; break;
        case 'g': case 'G': signalIsRed = false; break;
        case 'd': case 'D': nightWanted = false; break;
        case 'n': case 'N': nightWanted = true; break;
        case 'q': case 'Q': case 27: std::exit(0);
    }
}

void onKey(unsigned char key, int, int) { handleCommand(key); }

void step(float dt) {
    sceneTime += dt;
    const float change = dt / NIGHTFALL_SECONDS;
    setNight(nightWanted ? std::min(1.0f, night() + change) : std::max(0.0f, night() - change));
    train.update(dt, signalIsRed);
}

void saveFrame() {
    const int w = glutGet(GLUT_WINDOW_WIDTH), h = glutGet(GLUT_WINDOW_HEIGHT);
    std::vector<unsigned char> pixels(static_cast<size_t>(w) * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    char name[32];
    std::snprintf(name, sizeof name, "/frame_%04d.ppm", recordFrame);
    std::FILE* file = std::fopen((recordDir + name).c_str(), "wb");
    if (!file) {
        std::perror((recordDir + name).c_str());
        std::exit(1);
    }
    std::fprintf(file, "P6\n%d %d\n255\n", w, h);
    for (int y = h - 1; y >= 0; --y)  // OpenGL rows start at the bottom
        std::fwrite(&pixels[static_cast<size_t>(y) * w * 3], 1, static_cast<size_t>(w) * 3, file);
    std::fclose(file);
}

void onDisplay() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    drawBackground(sceneTime);
    drawStation(signalIsRed);
    train.draw();
    if (!recordDir.empty()) saveFrame();
    glutSwapBuffers();
}

void onTimer(int) {
    glutTimerFunc(FRAME_MS, onTimer, 0);
    const int now = glutGet(GLUT_ELAPSED_TIME);
    // Cap the step so that the train doesn't jump after the window was frozen.
    step(std::min((now - lastTick) / 1000.0f, 0.1f));
    lastTick = now;
    glutPostRedisplay();
}

// Plays a fixed demo and saves every frame, for making the README images.
void onRecordTimer(int) {
    struct Cue { float at; char key; };
    static const Cue cues[] = {{0.5f, 't'}, {2.0f, 'r'}, {9.0f, 'n'}, {11.5f, 'g'}, {21.0f, 'd'}};
    static size_t next = 0;

    if (sceneTime > 23.0f) std::exit(0);
    while (next < sizeof cues / sizeof *cues && sceneTime >= cues[next].at)
        handleCommand(cues[next++].key);
    step(1.0f / RECORD_FPS);
    onDisplay();
    ++recordFrame;
    glutTimerFunc(1, onRecordTimer, 0);
}

void onReshape(int w, int h) {
    // Keep the scene's 2:1 shape, with bars around it if the window differs.
    h = std::max(h, 1);
    const float scale = std::min(w / WORLD_W, h / WORLD_H);
    const int vw = static_cast<int>(WORLD_W * scale), vh = static_cast<int>(WORLD_H * scale);
    glViewport((w - vw) / 2, (h - vh) / 2, vw, vh);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WORLD_W, 0, WORLD_H);
    glMatrixMode(GL_MODELVIEW);
}

void createMenu() {
    glutCreateMenu(handleCommand);
    glutAddMenuEntry("Train arrives (T)", 't');
    glutAddMenuEntry("Red signal (R)", 'r');
    glutAddMenuEntry("Green signal (G)", 'g');
    glutAddMenuEntry("Day (D)", 'd');
    glutAddMenuEntry("Night (N)", 'n');
    glutAddMenuEntry("Quit (Q)", 'q');
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}
}  // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    if (argc == 3 && std::string(argv[1]) == "--record") {
        recordDir = argv[2];
    } else if (argc != 1) {
        std::fprintf(stderr, "Usage: %s [--record DIRECTORY]\n", argv[0]);
        return 1;
    }

    std::puts("ARRIVAL AND DEPARTURE OF A TRAIN\n"
              "  T  train arrives\n"
              "  R  red signal, the train stops at the station\n"
              "  G  green signal, the train departs\n"
              "  D  day\n"
              "  N  night\n"
              "  Q  quit (or Esc)\n"
              "Right-click the window for a menu.");

    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_MULTISAMPLE);
    glutInitWindowSize(static_cast<int>(WORLD_W), static_cast<int>(WORLD_H));
    glutCreateWindow("Moving Train");

    glClearColor(0, 0, 0, 1);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.5f);

    glutDisplayFunc(onDisplay);
    glutReshapeFunc(onReshape);
    glutKeyboardFunc(onKey);
    createMenu();

    lastTick = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(FRAME_MS, recordDir.empty() ? onTimer : onRecordTimer, 0);
    glutMainLoop();
}
