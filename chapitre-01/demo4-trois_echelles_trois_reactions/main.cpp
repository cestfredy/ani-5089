#include "raylib.h"
#include <cstring>

const float YEUX = 1.60f;

float Facteur(const char* lettre) {
    if (std::strcmp(lettre, "A") == 0) {
        return 1.4f;
    }
    if (std::strcmp(lettre, "B") == 0) {
        return 0.7f;
    }
    return 1.0f;
}

void Boite(float x, float y, float z, float l, float h, float p, float f, Color c) {
    Vector3 centre = {(x + l / 2.0f) * f, (y + h / 2.0f) * f, (z + p / 2.0f) * f};
    DrawCube(centre, l * f, h * f, p * f, c);
    DrawCubeWires(centre, l * f, h * f, p * f, Fade(BLACK, 0.25f));
}

void Salle(float f) {
    Color mur = {214, 208, 196, 255};
    Boite(0.0f, -0.02f, 0.0f, 5.0f, 0.02f, 4.0f, f, Color{150, 120, 90, 255});
    Boite(0.0f, 0.0f, -0.10f, 0.5f, 2.7f, 0.10f, f, mur);
    Boite(1.4f, 0.0f, -0.10f, 3.6f, 2.7f, 0.10f, f, mur);
    Boite(0.5f, 2.0f, -0.10f, 0.9f, 0.7f, 0.10f, f, mur);
    Boite(0.0f, 0.0f, 4.0f, 1.9f, 2.7f, 0.10f, f, mur);
    Boite(3.1f, 0.0f, 4.0f, 1.9f, 2.7f, 0.10f, f, mur);
    Boite(1.9f, 0.0f, 4.0f, 1.2f, 0.9f, 0.10f, f, mur);
    Boite(1.9f, 2.1f, 4.0f, 1.2f, 0.6f, 0.10f, f, mur);
    Boite(1.9f, 0.9f, 4.03f, 1.2f, 1.2f, 0.04f, f, Color{170, 210, 235, 255});
    Boite(-0.10f, 0.0f, 0.0f, 0.10f, 2.7f, 4.0f, f, mur);
    Boite(5.0f, 0.0f, 0.0f, 0.10f, 2.7f, 4.0f, f, mur);
    Boite(0.0f, 2.7f, 0.0f, 5.0f, 0.05f, 4.0f, f, Color{235, 235, 230, 255});
    Color bois = {160, 110, 60, 255};
    Boite(1.7f, 0.76f, 1.6f, 1.6f, 0.04f, 0.8f, f, bois);
    Boite(1.75f, 0.0f, 1.65f, 0.05f, 0.76f, 0.05f, f, bois);
    Boite(3.20f, 0.0f, 1.65f, 0.05f, 0.76f, 0.05f, f, bois);
    Boite(1.75f, 0.0f, 2.30f, 0.05f, 0.76f, 0.05f, f, bois);
    Boite(3.20f, 0.0f, 2.30f, 0.05f, 0.76f, 0.05f, f, bois);
    Boite(2.3f, 0.80f, 1.85f, 0.40f, 0.25f, 0.30f, f, DARKGRAY);
}

int main(int argc, char** argv) {
    float f = Facteur(argc > 1 ? argv[1] : "C");
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1280, 720, "salle");
    SetTargetFPS(60);
    DisableCursor();

    Camera3D camera = {};
    camera.position = {0.95f * f, YEUX, 0.6f * f};
    camera.target = {2.5f * f, YEUX - 0.3f, 3.0f * f};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 70.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    const char* capture = argc > 2 ? argv[2] : nullptr;
    int image = 0;
    while (!WindowShouldClose()) {
        image += 1;
        if (capture == nullptr) {
            UpdateCamera(&camera, CAMERA_FIRST_PERSON);
        }
        camera.position.y = YEUX;
        BeginDrawing();
        ClearBackground(SKYBLUE);
        BeginMode3D(camera);
        Salle(f);
        EndMode3D();
        EndDrawing();
        if (capture != nullptr && image == 30) {
            TakeScreenshot(capture);
            break;
        }
    }
    CloseWindow();
    return 0;
}
