#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846
#define MAX_RAIN 500

/* Window Dimensions */
int windowWidth = 800;
int windowHeight = 600;

/* Expanded Animation Timeline States tailored for a 60-Second Arc */
typedef enum {
    STAGE_INTRO,            /* 0.0s - 5.0s  | Rain falling on an empty bus stop */
    STAGE_CHAR1_ENTER,      /* 5.0s - 13.0s | Character 1 slowly walks in with a backpack */
    STAGE_CHAR2_ENTER,      /* 13.0s - 21.0s| Character 2 walks in with an umbrella */
    STAGE_SHARE_UMBRELLA,   /* 21.0s - 27.0s| Rain increases, Character 2 steps closer to share */
    STAGE_CHECK_CLOCK,      /* 27.0s - 34.0s| Cold pause: Character 1 anxiously checks watch */
    STAGE_HEADLIGHTS_GLOW,  /* 34.0s - 40.0s| Distant headlights cut through fog, lighting road */
    STAGE_BUS_ARRIVE,       /* 40.0s - 46.0s| Bus pulls up, idles, doors open smoothly */
    STAGE_BOARD_BUS,        /* 46.0s - 52.0s| Character 1 boards, turns, waves goodbye */
    STAGE_BUS_LEAVE,        /* 52.0s - 55.0s| Bus drives off into the dark city sky */
    STAGE_POST_DEPARTURE,   /* 55.0s - 59.0s| Character 2 stands alone looking out */
    STAGE_ZOOM_OUT,         /* 59.0s - 64.0s| Camera slowly pulls back */
    STAGE_FADE_BLACK        /* 64.0s - 67.0s| Smooth fade out to black before reset */
} SceneStage;

SceneStage currentStage = STAGE_INTRO;
float stageTime = 0.0f;   /* Time spent in current stage */
float globalTime = 0.0f;  /* Total elapsed time */

/* Camera / View Properties */
float cameraZoom = 1.0f;
float cameraX = 0.0f;
float cameraY = 0.0f;
float fadeAlpha = 0.0f;

/* Rain Particle System */
typedef struct {
    float x, y;
    float speed;
    float length;
} RainDrop;
RainDrop rainSystem[MAX_RAIN];
int activeRainDrops = 150; 

/* Cloud Positions */
float cloudOffset1 = -0.3f;
float cloudOffset2 = 0.4f;

/* Character Structure */
typedef struct {
    float x, y;
    float legAngle;
    float armAngle;
    float waveAngle;
    float headYOffset; /* For subtle idle breathing look */
    int isWalking;
    int isWaving;
    int isCheckingWatch;
    int hasUmbrella;
    int hasBackpack;
    float alpha;
} Character;

Character char1 = { -1.4f, -0.45f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0, 1, 1.0f };
Character char2 = { 1.4f, -0.45f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 1, 0, 1.0f };

/* Bus Properties */
float busX = -3.0f;
float busY = -0.35f;
int busDoorOpen = 0;
float ambientLightMod = 1.0f; 

/* Traffic Light State */
float trafficLightTimer = 0.0f;
int trafficLightState = 0; /* 0: Green, 1: Yellow, 2: Red */

/* Subtitle Engine Variables */
char currentLyric[128] = "";
float lyricAlpha = 0.0f;

/* Helper Math Functions */
float lerp(float start, float end, float alpha) {
    return start + alpha * (end - start);
}

/* Utility Circle Drawing Function */
void drawCircle(float cx, float cy, float r, int num_segments) {
    int i;
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (i = 0; i <= num_segments; i++) {
        float theta = 2.0f * PI * (float)i / (float)num_segments;
        glVertex2f(cx + r * cosf(theta), cy + r * sinf(theta));
    }
    glEnd();
}

/* Bitmap Text Helper Function */
void renderText(float x, float y, const char* text, float alpha) {
    glPushAttrib(GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glColor4f(0.85f, 0.85f, 0.95f, alpha); /* Soft, melancholic white tint */
    
    /* Center the text roughly by calculating length */
    int len = (int)strlen(text);
    glRasterPos2f(x - (len * 0.022f), y); 
    
    int i;
    for (i = 0; i < len; i++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, text[i]);
    }
    glPopAttrib();
}

/* Dynamic Lyrics Dynamic Timeline Linker */
void updateLyrics() {
    /* Transitions text context and handles soft crossfades based on Global Running Timeline */
    if (globalTime >= 0.0f && globalTime < 5.0f) {
        strcpy(currentLyric, "~ (Melancholic piano chords playing softly in the rain) ~");
        lyricAlpha = 1.0f;
    } else if (globalTime >= 5.0f && globalTime < 13.0f) {
        strcpy(currentLyric, "\"Under the fading neon light... I count the steps alone...\"");
        lyricAlpha = 1.0f;
    } else if (globalTime >= 13.0f && globalTime < 21.0f) {
        strcpy(currentLyric, "\"Two shadows cross paths under an endless stormy sky...\"");
        lyricAlpha = 1.0f;
    } else if (globalTime >= 21.0f && globalTime < 27.0f) {
        strcpy(currentLyric, "\"Cold drops keep falling, but you shield me from the wind...\"");
        lyricAlpha = 1.0f;
    } else if (globalTime >= 27.0f && globalTime < 34.0f) {
        strcpy(currentLyric, "\"Time slips away too fast, freezing inside this silence...\"");
        lyricAlpha = 1.0f;
    } else if (globalTime >= 34.0f && globalTime < 46.0f) {
        strcpy(currentLyric, "\"The distant lights approach to tear our worlds apart...\"");
        lyricAlpha = 1.0f;
    } else if (globalTime >= 46.0f && globalTime < 55.0f) {
        strcpy(currentLyric, "\"A lingering wave goodbye... left behind in the dark...\"");
        lyricAlpha = 1.0f;
    } else if (globalTime >= 55.0f && globalTime < 62.0f) {
        strcpy(currentLyric, "\"Now the street belongs to memory... and the echo of your smile...\"");
        lyricAlpha = 1.0f;
    } else {
        /* Smoothly fade textual overlays out into ultimate fader transitions */
        lyricAlpha = lerp(1.0f, 0.0f, (stageTime / 4.0f));
    }
}

/* Rain Simulation Logic */
void initRain() {
    int i;
    for (i = 0; i < MAX_RAIN; i++) {
        rainSystem[i].x = ((float)rand() / RAND_MAX) * 4.0f - 2.0f;
        rainSystem[i].y = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        rainSystem[i].speed = 0.035f + ((float)rand() / RAND_MAX) * 0.025f;
        rainSystem[i].length = 0.05f + ((float)rand() / RAND_MAX) * 0.04f;
    }
}

void drawRain() {
    int i;
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (i = 0; i < activeRainDrops; i++) {
        glColor4f(0.65f, 0.75f, 0.95f, 0.3f);
        glVertex2f(rainSystem[i].x, rainSystem[i].y);
        glVertex2f(rainSystem[i].x - 0.015f, rainSystem[i].y - rainSystem[i].length);
    }
    glEnd();
}

void updateRain() {
    int i;
    for (i = 0; i < activeRainDrops; i++) {
        rainSystem[i].y -= rainSystem[i].speed;
        rainSystem[i].x -= 0.003f; 
        
        if (rainSystem[i].y < -0.6f || rainSystem[i].x < -2.0f) {
            rainSystem[i].y = 1.0f;
            rainSystem[i].x = ((float)rand() / RAND_MAX) * 4.0f - 2.0f;
        }
    }
}

/* Ambient Environment Elements */
void drawClouds() {
    glEnable(GL_BLEND);
    glColor4f(0.08f, 0.08f, 0.12f, 0.4f);
    
    drawCircle(cloudOffset1, 0.7f, 0.25f, 16);
    drawCircle(cloudOffset1 + 0.15f, 0.72f, 0.2f, 16);
    drawCircle(cloudOffset1 - 0.15f, 0.68f, 0.18f, 16);

    drawCircle(cloudOffset2, 0.65f, 0.3f, 16);
    drawCircle(cloudOffset2 + 0.2f, 0.67f, 0.22f, 16);
    drawCircle(cloudOffset2 - 0.2f, 0.63f, 0.2f, 16);
}

void drawBuildings() {
    glBegin(GL_QUADS);
    glColor3f(0.03f, 0.03f, 0.06f);
    glVertex2f(-1.8f, -0.5f); glVertex2f(-1.3f, -0.5f); glVertex2f(-1.3f, 0.4f);  glVertex2f(-1.8f, 0.4f);
    
    glColor3f(0.05f, 0.05f, 0.08f);
    glVertex2f(-1.1f, -0.5f); glVertex2f(-0.5f, -0.5f); glVertex2f(-0.5f, 0.5f);  glVertex2f(-1.1f, 0.5f);

    glColor3f(0.02f, 0.02f, 0.05f);
    glVertex2f(-0.3f, -0.5f); glVertex2f(0.4f, -0.5f);  glVertex2f(0.4f, 0.35f);  glVertex2f(-0.3f, 0.35f);

    glColor3f(0.04f, 0.04f, 0.07f);
    glVertex2f(0.6f, -0.5f);  glVertex2f(1.2f, -0.5f);  glVertex2f(1.2f, 0.45f);  glVertex2f(0.6f, 0.45f);
    glEnd();

    glColor3f(0.18f, 0.18f, 0.08f);
    glBegin(GL_POINTS);
    glPointSize(1.5f);
    int i, j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 5; j++) {
            glVertex2f(-1.0f + i * 0.1f, 0.1f + j * 0.07f);
            glVertex2f(0.7f + i * 0.1f, 0.0f + j * 0.07f);
        }
    }
    glEnd();
}

void drawStreetLight(float x, float y) {
    glColor3f(0.12f, 0.12f, 0.14f);
    glLineWidth(4.0f);
    glBegin(GL_LINES);
    glVertex2f(x, y);         glVertex2f(x, y + 0.6f);
    glVertex2f(x, y + 0.6f);  glVertex2f(x - 0.15f, y + 0.6f);
    glEnd();

    glBegin(GL_QUADS);
    glVertex2f(x - 0.18f, y + 0.58f); glVertex2f(x - 0.12f, y + 0.58f);
    glVertex2f(x - 0.12f, y + 0.60f); glVertex2f(x - 0.18f, y + 0.60f);
    glEnd();

    glEnable(GL_BLEND);
    glBegin(GL_TRIANGLES);
    glColor4f(1.0f * ambientLightMod, 0.88f * ambientLightMod, 0.55f * ambientLightMod, 0.22f);
    glVertex2f(x - 0.15f, y + 0.58f);
    glColor4f(1.0f, 0.85f, 0.5f, 0.0f);
    glVertex2f(x - 0.45f, y - 0.1f);  glVertex2f(0.15f + x, y - 0.1f);
    glEnd();
    glDisable(GL_BLEND);
}

void drawBusStop() {
    glColor3f(0.18f, 0.18f, 0.2f);
    glLineWidth(5.0f);
    glBegin(GL_LINES);
    glVertex2f(-0.4f, -0.45f); glVertex2f(-0.4f, 0.05f);
    glVertex2f(0.4f, -0.45f);  glVertex2f(0.4f, 0.05f);
    glEnd();

    glColor4f(0.25f, 0.35f, 0.45f, 0.12f);
    glEnable(GL_BLEND);
    glBegin(GL_QUADS);
    glVertex2f(-0.4f, -0.45f); glVertex2f(0.4f, -0.45f);
    glVertex2f(0.4f, 0.05f);  glVertex2f(-0.4f, 0.05f);
    glEnd();

    glColor3f(0.08f, 0.08f, 0.1f);
    glBegin(GL_QUADS);
    glVertex2f(-0.5f, 0.03f);  glVertex2f(0.5f, 0.03f);
    glVertex2f(0.45f, 0.12f);  glVertex2f(-0.45f, 0.12f);
    glEnd();

    glColor3f(0.3f, 0.16f, 0.08f);
    glLineWidth(4.0f);
    glBegin(GL_LINES);
    glVertex2f(-0.25f, -0.25f); glVertex2f(0.25f, -0.25f);
    glEnd();
}

void drawTrafficLight() {
    glColor3f(0.08f, 0.08f, 0.08f);
    glRectf(1.6f, -0.1f, 1.68f, 0.2f);
    glLineWidth(2.5f);
    glBegin(GL_LINES);
    glVertex2f(1.64f, -0.1f); glVertex2f(1.64f, -0.45f);
    glEnd();

    glColor3f((trafficLightState == 2) ? 1.0f : 0.08f, 0.0f, 0.0f);
    drawCircle(1.64f, 0.14f, 0.03f, 10);
    glColor3f((trafficLightState == 1) ? 1.0f : 0.08f, (trafficLightState == 1) ? 0.85f : 0.08f, 0.0f);
    drawCircle(1.64f, 0.05f, 0.03f, 10);
    glColor3f(0.0f, (trafficLightState == 0) ? 1.0f : 0.08f, 0.0f);
    drawCircle(1.64f, -0.04f, 0.03f, 10);
}

/* Character Presentation Modules */
void drawStickman(Character p) {
    glEnable(GL_BLEND);
    glColor4f(1.0f, 1.0f, 1.0f, p.alpha);
    glLineWidth(2.5f);

    float headY = p.y + 0.22f + p.headYOffset;
    drawCircle(p.x, headY, 0.04f, 12);

    glBegin(GL_LINES);
    glVertex2f(p.x, headY - 0.04f);
    glVertex2f(p.x, p.y + 0.06f);

    glVertex2f(p.x, p.y + 0.06f);
    glVertex2f(p.x + sinf(p.legAngle) * 0.08f, p.y - 0.05f);
    glVertex2f(p.x, p.y + 0.06f);
    glVertex2f(p.x - sinf(p.legAngle) * 0.08f, p.y - 0.05f);

    glVertex2f(p.x, headY - 0.07f);
    if (p.isWaving) {
        glVertex2f(p.x - 0.04f, p.y + 0.23f + sinf(p.waveAngle) * 0.04f);
    } else if (p.isCheckingWatch) {
        glVertex2f(p.x + 0.04f, p.y + 0.16f);
        glVertex2f(p.x + 0.04f, p.y + 0.16f);
        glVertex2f(p.x + 0.01f, p.y + 0.19f);
    } else if (p.hasUmbrella) {
        glVertex2f(p.x - 0.05f, p.y + 0.22f);
    } else {
        glVertex2f(p.x + sinf(p.armAngle) * 0.07f, p.y + 0.08f);
    }

    glVertex2f(p.x, headY - 0.07f);
    if (p.isCheckingWatch) {
        glVertex2f(p.x - 0.03f, p.y + 0.09f); 
    } else {
        glVertex2f(p.x - sinf(p.armAngle) * 0.07f, p.y + 0.08f);
    }
    glEnd();

    if (p.hasBackpack) {
        glColor4f(0.35f, 0.35f, 0.45f, p.alpha);
        glRectf(p.x - 0.04f, p.y + 0.08f, p.x - 0.005f, p.y + 0.16f);
    }

    if (p.hasUmbrella) {
        glColor3f(0.65f, 0.65f, 0.65f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex2f(p.x - 0.05f, p.y + 0.12f);
        glVertex2f(p.x - 0.05f, p.y + 0.32f);
        glEnd();

        glColor4f(0.75f, 0.18f, 0.18f, p.alpha); 
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(p.x - 0.05f, p.y + 0.32f);
        int i;
        for (i = 0; i <= 10; i++) {
            float ang = PI * (float)i / 10.0f;
            glVertex2f(p.x - 0.05f + cosf(ang) * 0.18f, p.y + 0.32f + sinf(ang) * 0.07f);
        }
        glEnd();
    }
}

/* Bus Asset Module */
void drawBus() {
    glColor3f(0.12f, 0.22f, 0.4f);
    glRectf(busX, busY, busX + 1.4f, busY + 0.55f);

    glBegin(GL_TRIANGLES);
    glVertex2f(busX + 1.4f, busY);
    glVertex2f(busX + 1.52f, busY);
    glVertex2f(busX + 1.4f, busY + 0.4f);
    glEnd();
    glRectf(busX + 1.4f, busY, busX + 1.46f, busY + 0.4f);

    glColor4f(0.8f, 0.9f, 1.0f, 0.45f);
    glEnable(GL_BLEND);
    glRectf(busX + 0.1f, busY + 0.28f, busX + 0.35f, busY + 0.48f);
    glRectf(busX + 0.45f, busY + 0.28f, busX + 0.7f, busY + 0.48f);
    glRectf(busX + 0.8f, busY + 0.28f, busX + 1.05f, busY + 0.48f);
    
    glBegin(GL_QUADS);
    glVertex2f(busX + 1.15f, busY + 0.28f); glVertex2f(busX + 1.44f, busY + 0.28f);
    glVertex2f(busX + 1.38f, busY + 0.48f); glVertex2f(busX + 1.15f, busY + 0.48f);
    glEnd();
    glDisable(GL_BLEND);

    if (busDoorOpen) {
        glColor3f(0.05f, 0.08f, 0.15f);
        glRectf(busX + 1.12f, busY + 0.02f, busX + 1.28f, busY + 0.46f);
    } else {
        glColor3f(0.08f, 0.15f, 0.28f);
        glRectf(busX + 1.12f, busY + 0.02f, busX + 1.28f, busY + 0.46f);
    }

    glColor3f(0.04f, 0.04f, 0.04f);
    drawCircle(busX + 0.3f, busY, 0.09f, 16);
    drawCircle(busX + 1.1f, busY, 0.09f, 16);

    glEnable(GL_BLEND);
    glBegin(GL_TRIANGLES);
    if (currentStage == STAGE_HEADLIGHTS_GLOW) {
        glColor4f(1.0f, 0.95f, 0.7f, lerp(0.0f, 0.22f, stageTime / 6.0f));
    } else {
        glColor4f(1.0f, 0.95f, 0.7f, 0.38f);
    }
    glVertex2f(busX + 1.48f, busY + 0.12f);
    glColor4f(1.0f, 0.95f, 0.7f, 0.0f);
    glVertex2f(busX + 3.0f, busY - 0.25f);  glVertex2f(busX + 2.8f, busY + 0.65f);
    glEnd();
    glDisable(GL_BLEND);
}

/* Wet Road Reflection Calculation Pass */
void drawRoadReflection() {
    glEnable(GL_BLEND);
    glPushMatrix();
    glTranslatef(0.0f, -0.9f, 0.0f);
    glScalef(1.0f, -0.5f, 1.0f); 

    drawStreetLight(-0.6f, -0.45f);
    drawStreetLight(1.0f, -0.45f);
    
    if (currentStage >= STAGE_HEADLIGHTS_GLOW && currentStage <= STAGE_BUS_LEAVE) {
        drawBus();
    }
    if (char1.x > -2.0f && char1.x < 2.0f) drawStickman(char1);
    if (char2.x > -2.0f && char2.x < 2.0f) drawStickman(char2);

    glPopMatrix();

    glBegin(GL_QUADS);
    glColor4f(0.05f, 0.06f, 0.08f, 0.84f);
    glVertex2f(-2.0f, -0.45f); glVertex2f(2.0f, -0.45f);
    glColor4f(0.02f, 0.03f, 0.04f, 0.92f);
    glVertex2f(2.0f, -1.0f);  glVertex2f(-2.0f, -1.0f);
    glEnd();
}

void drawFog() {
    glEnable(GL_BLEND);
    glBegin(GL_QUADS);
    glColor4f(0.08f, 0.1f, 0.12f, 0.0f);
    glVertex2f(-2.0f, 0.2f);  glVertex2f(2.0f, 0.2f);
    glColor4f(0.1f, 0.12f, 0.16f, 0.24f);
    glVertex2f(2.0f, -0.45f); glVertex2f(-2.0f, -0.45f);
    glEnd();
}

/* Core Timeline Execution & Precise State Pacing Engine */
void animateCharacters() {
    float dt = 0.01667f;

    char1.headYOffset = sinf(globalTime * 2.5f) * 0.003f;
    char2.headYOffset = cosf(globalTime * 2.2f) * 0.003f;

    if (char1.isWalking) {
        char1.legAngle = sinf(globalTime * 8.5f) * 0.38f;
        char1.armAngle = cosf(globalTime * 8.5f) * 0.38f;
    } else {
        char1.legAngle = 0.0f; char1.armAngle = 0.0f;
    }

    if (char2.isWalking) {
        char2.legAngle = sinf(globalTime * 9.5f) * 0.38f;
        char2.armAngle = cosf(globalTime * 9.5f) * 0.38f;
    } else {
        char2.legAngle = 0.0f; char2.armAngle = 0.0f;
    }

    if (char1.isWaving) {
        char1.waveAngle += 0.14f;
    }

    switch (currentStage) {
        case STAGE_INTRO:
            if (stageTime > 5.0f) { 
                currentStage = STAGE_CHAR1_ENTER; stageTime = 0.0f;
                char1.isWalking = 1;
            }
            break;

        case STAGE_CHAR1_ENTER:
            if (char1.x < -0.15f) {
                char1.x += 0.0035f; 
            } else {
                char1.isWalking = 0;
                if (stageTime > 3.0f) { 
                    currentStage = STAGE_CHAR2_ENTER; stageTime = 0.0f;
                    char2.isWalking = 1;
                }
            }
            break;

        case STAGE_CHAR2_ENTER:
            if (char2.x > 0.3f) {
                char2.x -= 0.0032f; 
            } else {
                char2.isWalking = 0;
                if (stageTime > 2.0f) {
                    currentStage = STAGE_SHARE_UMBRELLA; stageTime = 0.0f;
                }
            }
            break;

        case STAGE_SHARE_UMBRELLA:
            if (activeRainDrops < MAX_RAIN - 50) activeRainDrops += 1;
            if (char2.x > -0.05f) {
                char2.isWalking = 1; char2.x -= 0.0025f;
            } else {
                char2.isWalking = 0;
                if (stageTime > 2.5f) {
                    currentStage = STAGE_CHECK_CLOCK; stageTime = 0.0f;
                    char1.isCheckingWatch = 1;
                }
            }
            break;

        case STAGE_CHECK_CLOCK:
            char1.x += sinf(globalTime * 35.0f) * 0.0012f; 
            if (stageTime > 7.0f) { 
                char1.isCheckingWatch = 0;
                currentStage = STAGE_HEADLIGHTS_GLOW; stageTime = 0.0f;
            }
            break;

        case STAGE_HEADLIGHTS_GLOW:
            busX = -3.0f + (stageTime * 0.06f); 
            ambientLightMod = 1.0f + (sinf(globalTime * 12.0f) * 0.04f) + (stageTime * 0.04f);
            if (stageTime > 6.0f) {
                currentStage = STAGE_BUS_ARRIVE; stageTime = 0.0f;
            }
            break;

        case STAGE_BUS_ARRIVE:
            ambientLightMod = 1.25f;
            if (busX < -0.9f) {
                busX += 0.012f;
            } else {
                busDoorOpen = 1;
                if (stageTime > 4.0f) { 
                    currentStage = STAGE_BOARD_BUS; stageTime = 0.0f;
                    char1.isWalking = 1;
                }
            }
            break;

        case STAGE_BOARD_BUS:
            if (char1.x < busX + 1.15f) {
                char1.x += 0.004f;
            } else {
                char1.isWalking = 0; char1.isWaving = 1;
                if (stageTime > 3.0f) {
                    char1.alpha = 0.0f; char1.isWaving = 0;
                    busDoorOpen = 0;
                    if (stageTime > 6.0f) { 
                        currentStage = STAGE_BUS_LEAVE; stageTime = 0.0f;
                    }
                }
            }
            break;

        case STAGE_BUS_LEAVE:
            busX += 0.012f;
            ambientLightMod = lerp(1.25f, 1.0f, stageTime / 3.0f);
            if (stageTime > 3.0f) {
                currentStage = STAGE_POST_DEPARTURE; stageTime = 0.0f;
            }
            break;

        case STAGE_POST_DEPARTURE:
            char2.y = -0.45f + sinf(globalTime * 2.0f) * 0.0015f; 
            if (stageTime > 4.0f) { 
                currentStage = STAGE_ZOOM_OUT; stageTime = 0.0f;
            }
            break;

        case STAGE_ZOOM_OUT:
            if (cameraZoom > 0.70f) {
                cameraZoom -= 0.001f; cameraY += 0.00025f;
            }
            if (stageTime > 5.0f) {
                currentStage = STAGE_FADE_BLACK; stageTime = 0.0f;
            }
            break;

        case STAGE_FADE_BLACK:
            if (fadeAlpha < 1.0f) {
                fadeAlpha += 0.006f; 
            } else {
                currentStage = STAGE_INTRO; stageTime = 0.0f; globalTime = 0.0f;
                cameraZoom = 1.0f; cameraX = 0.0f; cameraY = 0.0f; fadeAlpha = 0.0f;
                char1.x = -1.4f; char1.alpha = 1.0f; char1.isWaving = 0; char1.isCheckingWatch = 0;
                char2.x = 1.4f; char2.y = -0.45f;
                busX = -3.0f; busDoorOpen = 0; activeRainDrops = 150; ambientLightMod = 1.0f;
            }
            break;
    }
}

void animateBus() {
    if ((currentStage == STAGE_BUS_ARRIVE && busX >= -0.9f && !busDoorOpen) || currentStage == STAGE_BOARD_BUS) {
        busY = -0.35f + sinf(globalTime * 32.0f) * 0.002f; 
    } else {
        busY = -0.35f;
    }
}

/* Master Projection Matrix Pipeline */
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    /* Save projection modelview matrix for background scaling */
    glPushMatrix();
    glScalef(cameraZoom, cameraZoom, 1.0f);
    glTranslatef(cameraX, cameraY, 0.0f);

    /* Indigo Night Canvas Sky */
    glBegin(GL_QUADS);
    glColor3f(0.01f, 0.01f, 0.02f);
    glVertex2f(-2.2f, 1.2f);  glVertex2f(2.2f, 1.2f);
    glColor3f(0.03f, 0.03f, 0.06f);
    glVertex2f(2.2f, -0.45f); glVertex2f(-2.2f, -0.45f);
    glEnd();

    drawClouds();
    drawBuildings();
    drawTrafficLight();

    drawStreetLight(-0.6f, -0.45f);
    drawStreetLight(1.0f, -0.45f);

    drawRoadReflection();
    drawBusStop();

    if (currentStage >= STAGE_HEADLIGHTS_GLOW && currentStage <= STAGE_BUS_LEAVE) {
        drawBus();
    }
    
    if (char1.x > -1.9f && char1.x < 1.9f) drawStickman(char1);
    if (char2.x > -1.9f && char2.x < 1.9f) drawStickman(char2);

    drawFog();
    drawRain();

    glPopMatrix(); /* Pop scene matrices to keep subtitles statically locked on-screen */

    /* Render Timed Sad Ballad Subtitles at bottom center */
    renderText(0.0f, -0.8f, currentLyric, lyricAlpha);

    /* Blackout Fader Curtain System */
    if (fadeAlpha > 0.0f) {
        glEnable(GL_BLEND);
        glColor4f(0.0f, 0.0f, 0.0f, fadeAlpha);
        glRectf(-2.5f, -1.5f, 2.5f, 1.5f);
        glDisable(GL_BLEND);
    }

    glutSwapBuffers();
}

/* Hardware Counter Frame Step Clock Timer */
void timer(int value) {
    float dt = 0.01667f;
    stageTime += dt;
    globalTime += dt;

    cloudOffset1 += 0.0003f; if (cloudOffset1 > 2.2f) cloudOffset1 = -2.2f;
    cloudOffset2 += 0.00015f; if (cloudOffset2 > 2.2f) cloudOffset2 = -2.2f;

    trafficLightTimer += dt;
    if (trafficLightTimer > 5.0f) {
        trafficLightState = (trafficLightState + 1) % 3;
        trafficLightTimer = 0.0f;
    }

    updateRain();
    animateCharacters();
    animateBus();
    updateLyrics(); /* Keeps lyrics perfectly synced frame-by-frame */

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0); 
}

void init() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-2.0, 2.0, -1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    initRain();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(windowWidth, windowHeight);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("The Midnight Bus Stop - Music Subtitled Edition");

    init();

    glutDisplayFunc(display);
    glutTimerFunc(16, timer, 0);

    glutMainLoop();
    return 0;
}
