#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ============================================================
// CONSTANTS & CONFIGURATION
// ============================================================
#define WINDOW_W 1400
#define WINDOW_H 800
#define MAX_PARTICLES 3000
#define MAX_BUILDINGS 25
#define MAX_TREES 30
#define MAX_LIGHTNING 80
#define MAX_VEHICLES 40
#define PI 3.14159265358979f

// ============================================================
// 5 SEGMENTS (Extended Timings)
// ============================================================
typedef enum {
    PHASE_IDLE = 0,
    PHASE_VOLCANO_RUMBLE,
    PHASE_DRONE_APPROACH,
    PHASE_DRONE_HOVER,
    PHASE_PROBE_DROP,
    PHASE_PROBE_FALL,
    PHASE_ERUPTION,
    PHASE_LAVA_FLOOD,
    PHASE_ASH_FALL,
    PHASE_AFTERMATH,
    PHASE_3D_VIEW,
    PHASE_COUNT
} AnimPhase;

typedef struct {
    char segmentTitle[64];
    char concepts[8][64];
    int conceptCount;
    float r, g, b;
} SegmentInfo;

SegmentInfo segments[5] = {
    {
        "SEGMENT 1: VOLCANO AWAKENS",
        {
            "Gradient Shading (Sky)",
            "DDA Algorithm (Base Grid)",
            "Bresenham Line (Antennas)",
            "Midpoint Circle (Sun)",
            "Alpha Blending (Smoke)"
        }, 5, 0.9f, 0.4f, 0.1f
    },
    {
        "SEGMENT 2: DRONE APPROACH",
        {
            "Translation (Drone Flight)",
            "Rotation (Drone Rotors)",
            "Scaling (Perspective)",
            "Traffic System (Idle)"
        }, 4, 0.2f, 0.8f, 1.0f
    },
    {
        "SEGMENT 3: PROBE DROP",
        {
            "Cohen-Sutherland Clipping",
            "Gravity Simulation",
            "Lerp Transitions",
            "Particle: Propellant"
        }, 4, 1.0f, 0.8f, 0.2f
    },
    {
        "SEGMENT 4: ERUPTION & PANIC",
        {
            "Particle: Magma & Fire",
            "Polygon Expansion (Lava)",
            "Shearing (Building Collapse)",
            "Vehicle Escape AI & Collision"
        }, 4, 1.0f, 0.2f, 0.1f
    },
    {
        "SEGMENT 5: 3D AFTERMATH",
        {
            "Perspective Projection",
            "gluLookAt Camera",
            "Emissive Lighting (Lava)",
            "GL_FOG (Volcanic Ash)",
            "Specular Materials"
        }, 5, 0.8f, 0.3f, 0.1f
    }
};

// ============================================================
// STRUCTURES
// ============================================================
typedef struct {
    float x, y, z, vx, vy, vz;
    float life, maxLife, size, r, g, b, a;
    int active, type;
} Particle;

typedef struct {
    float x, y, width, height, r, g, b;
    int destroyed;
    float destroyTime, shearAmount, collapseY;
    int visible;
} Building;

typedef struct {
    float x, y, vx, speed;
    float r, g, b;
    int active, escaping;
} Vehicle;

typedef struct {
    float x1, y1, x2, y2, brightness;
    int active;
} LightningSegment;

// ============================================================
// GLOBAL STATE
// ============================================================
AnimPhase currentPhase = PHASE_IDLE;
float phaseTime = 0.0f, totalTime = 0.0f, segmentTime = 0.0f, dt = 0.016f;

float droneX = -200.0f, droneY = 600.0f, droneScale = 1.0f, rotorAngle = 0.0f;
int droneVisible = 0;

float probeX = 0.0f, probeY = 0.0f, probeVY = 0.0f;
int probeVisible = 0;

float craterX = WINDOW_W / 2.0f, craterY = 380.0f;
float lavaFloodProgress = 0.0f;
float screenShake = 0.0f;
float groundLevel = 100.0f;

Particle particles[MAX_PARTICLES];
int particleHead = 0;

Building buildings[MAX_BUILDINGS];
int buildingCount = 0;

Vehicle vehicles[MAX_VEHICLES];

LightningSegment lightning[MAX_LIGHTNING];
int lightningCount = 0;

float clipLeft = 0.0f, clipRight = 1400.0f, clipBottom = 0.0f, clipTop = 800.0f;
float cameraAngle3D = 0.0f;
int show3D = 0;
float segmentBannerTime = 0.0f;
int scanlineEnabled = 1;

void generateLightning(float x1, float y1, float x2, float y2, int depth, float disp);

// ============================================================
// MATH & UTILS
// ============================================================
float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
float lerpf(float a, float b, float t) { return a + (b - a) * clampf(t, 0, 1); }
float smoothstep(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0, 1);
    return t * t * (3.0f - 2.0f * t);
}
float randf() { return (float)rand() / (float)RAND_MAX; }
float randRange(float lo, float hi) { return lo + randf() * (hi - lo); }

int getCurrentSegment() {
    if (currentPhase <= PHASE_VOLCANO_RUMBLE) return 0;
    if (currentPhase <= PHASE_DRONE_HOVER)    return 1;
    if (currentPhase <= PHASE_PROBE_FALL)     return 2;
    if (currentPhase <= PHASE_LAVA_FLOOD)     return 3;
    return 4;
}

// ============================================================
// ALGORITHMS (DDA, Bresenham, Midpoint, Cohen-Sutherland)
// ============================================================
void drawLineDDA(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1, dy = y2 - y1;
    int steps = (int)(fabsf(dx) > fabsf(dy) ? fabsf(dx) : fabsf(dy));
    if (steps == 0) { glBegin(GL_POINTS); glVertex2f(x1, y1); glEnd(); return; }
    float xi = dx / steps, yi = dy / steps, x = x1, y = y1;
    glBegin(GL_POINTS);
    for (int i = 0; i <= steps; i++, x += xi, y += yi) glVertex2f(x, y);
    glEnd();
}

void drawLineBresenham(int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1), dy = abs(y2 - y1);
    int sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1, err = dx - dy;
    glBegin(GL_POINTS);
    while (1) {
        glVertex2i(x1, y1);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx) { err += dx; y1 += sy; }
    }
    glEnd();
}

void drawCircleMidpoint(int cx, int cy, int r) {
    int x = 0, y = r, d = 1 - r;
    glBegin(GL_LINES);
    while (x <= y) {
        // Draw horizontal lines between the symmetric points to fill the circle
        glVertex2i(cx - x, cy + y); glVertex2i(cx + x, cy + y);
        glVertex2i(cx - x, cy - y); glVertex2i(cx + x, cy - y);
        glVertex2i(cx - y, cy + x); glVertex2i(cx + y, cy + x);
        glVertex2i(cx - y, cy - x); glVertex2i(cx + y, cy - x);
        x++; if (d < 0) d += 2 * x + 1; else { y--; d += 2 * (x - y) + 1; }
    }
    glEnd();
}

#define CS_INSIDE 0
#define CS_LEFT 1
#define CS_RIGHT 2
#define CS_BOTTOM 4
#define CS_TOP 8
int computeOutCode(float x, float y) {
    int c = CS_INSIDE;
    if (x < clipLeft) c |= CS_LEFT; else if (x > clipRight) c |= CS_RIGHT;
    if (y < clipBottom) c |= CS_BOTTOM; else if (y > clipTop) c |= CS_TOP;
    return c;
}
int cohenSutherlandClip(float *x1, float *y1, float *x2, float *y2) {
    int c1 = computeOutCode(*x1, *y1), c2 = computeOutCode(*x2, *y2), accept = 0;
    while (1) {
        if (!(c1 | c2)) { accept = 1; break; } else if (c1 & c2) break;
        float x, y; int co = c1 ? c1 : c2;
        if (co & CS_TOP) { x = *x1 + (*x2 - *x1) * (clipTop - *y1) / (*y2 - *y1); y = clipTop; }
        else if (co & CS_BOTTOM) { x = *x1 + (*x2 - *x1) * (clipBottom - *y1) / (*y2 - *y1); y = clipBottom; }
        else if (co & CS_RIGHT) { y = *y1 + (*y2 - *y1) * (clipRight - *x1) / (*x2 - *x1); x = clipRight; }
        else { y = *y1 + (*y2 - *y1) * (clipLeft - *x1) / (*x2 - *x1); x = clipLeft; }
        if (co == c1) { *x1 = x; *y1 = y; c1 = computeOutCode(*x1, *y1); }
        else { *x2 = x; *y2 = y; c2 = computeOutCode(*x2, *y2); }
    }
    return accept;
}

void applyShearing(float shx, float shy) {
    float m[16] = {1, shy, 0, 0,  shx, 1, 0, 0,  0, 0, 1, 0,  0, 0, 0, 1};
    glMultMatrixf(m);
}

// ============================================================
// PARTICLE SYSTEM
// ============================================================
void spawnParticle(float x, float y, float vx, float vy, float life, float size, float r, float g, float b, float a, int type) {
    Particle *p = &particles[particleHead % MAX_PARTICLES];
    particleHead++;
    p->x = x; p->y = y; p->vx = vx; p->vy = vy;
    p->life = life; p->maxLife = life; p->size = size;
    p->r = r; p->g = g; p->b = b; p->a = a;
    p->active = 1; p->type = type;
}

void updateParticles() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &particles[i];
        if (!p->active) continue;
        p->life -= dt;
        if (p->life <= 0) { p->active = 0; continue; }
        float lr = p->life / p->maxLife;

        switch (p->type) {
            case 1: // Volcanic Smoke
                p->vy += 30 * dt; p->vx += sinf(totalTime + p->y * 0.01f) * 15 * dt;
                p->size += 15 * dt; p->a = lr * 0.5f;
                p->r = lerpf(0.1f, p->r, lr); p->g = lerpf(0.1f, p->g, lr); p->b = lerpf(0.1f, p->b, lr);
                break;
            case 2: // Magma Splash / Fire
                p->vy -= 300 * dt; // gravity
                p->r = lerpf(0.5f, 1.0f, lr); p->g = lerpf(0.0f, 0.6f, lr); p->b = 0.0f;
                if(p->y < groundLevel) { p->vy *= -0.3f; p->y = groundLevel; }
                break;
            case 3: // Falling Ash
                p->vy -= 50 * dt; p->vx += sinf(totalTime * 2 + p->y * 0.05f) * 30 * dt;
                p->a = lr;
                if(p->y < groundLevel - 30) p->active = 0;
                break;
            case 4: // Drone Thruster
                p->vy -= 50 * dt; p->vx *= 0.95f; p->size = lerpf(0.5f, p->size, lr); p->a = lr;
                break;
        }
        p->x += p->vx * dt; p->y += p->vy * dt;
    }
}

void renderParticles() {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &particles[i];
        if (!p->active) continue;
        glColor4f(p->r, p->g, p->b, p->a);
        float s = p->size;
        glBegin(GL_QUADS);
        glVertex2f(p->x - s, p->y - s); glVertex2f(p->x + s, p->y - s);
        glVertex2f(p->x + s, p->y + s); glVertex2f(p->x - s, p->y + s);
        glEnd();
    }
    glDisable(GL_BLEND);
}

// ============================================================
// SCENERY INITIALIZATION (City & Traffic)
// ============================================================
void initCity() {
    buildingCount = MAX_BUILDINGS;
    for (int i = 0; i < buildingCount; i++) {
        // Place buildings leaving center clear for volcano
        if(i % 2 == 0) buildings[i].x = 50.0f + (i/2) * 50.0f;
        else           buildings[i].x = 850.0f + (i/2) * 50.0f;

        buildings[i].width = 30.0f + randf() * 20.0f;
        buildings[i].height = 60.0f + randf() * 100.0f;
        buildings[i].y = groundLevel;
        buildings[i].r = 0.2f + randf() * 0.1f;
        buildings[i].g = 0.2f + randf() * 0.1f;
        buildings[i].b = 0.2f + randf() * 0.1f;
        buildings[i].destroyed = 0;
        buildings[i].shearAmount = 0;
        buildings[i].collapseY = 0;
    }
}

void initVehicles() {
    for(int i=0; i<MAX_VEHICLES; i++) {
        vehicles[i].x = randf() * WINDOW_W;
        vehicles[i].y = groundLevel - 20 - (randf() * 10); // Placed on the road
        vehicles[i].speed = 40.0f + randf() * 40.0f;
        vehicles[i].vx = (randf() > 0.5f ? 1 : -1) * vehicles[i].speed;
        vehicles[i].r = 0.3f + randf() * 0.7f;
        vehicles[i].g = 0.3f + randf() * 0.7f;
        vehicles[i].b = 0.3f + randf() * 0.7f;
        vehicles[i].active = 1;
        vehicles[i].escaping = 0;
    }
}

// ============================================================
// VEHICLE LOGIC
// ============================================================
void updateVehicles() {
    for(int i=0; i<MAX_VEHICLES; i++) {
        if(!vehicles[i].active) continue;

        if(!vehicles[i].escaping) {
            // Normal traffic wrap-around
            if(vehicles[i].x > WINDOW_W + 50) vehicles[i].x = -50;
            if(vehicles[i].x < -50) vehicles[i].x = WINDOW_W + 50;
        } else {
            // Panic Escaping AI
            float dir = (vehicles[i].x < craterX) ? -1.0f : 1.0f;
            vehicles[i].vx = dir * (vehicles[i].speed + 350.0f); // Massive speed boost away from center
        }

        vehicles[i].x += vehicles[i].vx * dt;

        // Lava Collision Detection
        if (currentPhase == PHASE_LAVA_FLOOD) {
            float floodBaseL = (craterX - 80) - (lavaFloodProgress * 500.0f);
            float floodBaseR = (craterX + 80) + (lavaFloodProgress * 500.0f);
            if(vehicles[i].x > floodBaseL && vehicles[i].x < floodBaseR) {
                vehicles[i].active = 0; // Destroy vehicle
                // Spawn fire burst
                for(int p=0; p<15; p++) {
                    spawnParticle(vehicles[i].x, vehicles[i].y + 10, randRange(-60,60), randRange(80,200), 2, 8, 1.0f, 0.4f, 0.0f, 1.0f, 2);
                }
            }
        }
    }
}

void drawVehicles() {
    for(int i=0; i<MAX_VEHICLES; i++) {
        if(!vehicles[i].active) continue;

        // Car Body
        glColor3f(vehicles[i].r, vehicles[i].g, vehicles[i].b);
        glBegin(GL_QUADS);
        glVertex2f(vehicles[i].x - 12, vehicles[i].y);
        glVertex2f(vehicles[i].x + 12, vehicles[i].y);
        glVertex2f(vehicles[i].x + 12, vehicles[i].y + 6);
        glVertex2f(vehicles[i].x - 12, vehicles[i].y + 6);

        // Car Roof
        glVertex2f(vehicles[i].x - 6, vehicles[i].y + 6);
        glVertex2f(vehicles[i].x + 6, vehicles[i].y + 6);
        glVertex2f(vehicles[i].x + 4, vehicles[i].y + 12);
        glVertex2f(vehicles[i].x - 4, vehicles[i].y + 12);
        glEnd();

        // Wheels
        glColor3f(0.05f, 0.05f, 0.05f);
        drawCircleMidpoint((int)(vehicles[i].x - 7), (int)vehicles[i].y, 3);
        drawCircleMidpoint((int)(vehicles[i].x + 7), (int)vehicles[i].y, 3);
    }
}

// ============================================================
// 2D RENDERING
// ============================================================
void drawSky() {
    float topR = 0.1f, topG = 0.2f, topB = 0.3f;
    float botR = 0.4f, botG = 0.3f, botB = 0.3f;

    if (currentPhase >= PHASE_ERUPTION) {
        float t = clampf((segmentTime) / 10.0f, 0, 1);
        topR = lerpf(0.1f, 0.4f, t); topG = lerpf(0.2f, 0.05f, t); topB = lerpf(0.3f, 0.05f, t);
        botR = lerpf(0.4f, 0.8f, t); botG = lerpf(0.3f, 0.2f, t);  botB = lerpf(0.3f, 0.05f, t);
    }

    glBegin(GL_QUADS);
    glColor3f(botR, botG, botB); glVertex2f(0, groundLevel); glVertex2f(WINDOW_W, groundLevel);
    glColor3f(topR, topG, topB); glVertex2f(WINDOW_W, WINDOW_H); glVertex2f(0, WINDOW_H);
    glEnd();
}

void drawGroundAndRoad() {
    // Dirt base
    glBegin(GL_QUADS);
    if(currentPhase >= PHASE_ERUPTION) glColor3f(0.15f, 0.05f, 0.02f);
    else glColor3f(0.2f, 0.3f, 0.1f);
    glVertex2f(0, groundLevel); glVertex2f(WINDOW_W, groundLevel);
    glVertex2f(WINDOW_W, 0); glVertex2f(0, 0);
    glEnd();

    // Asphalt Road
    glColor3f(0.15f, 0.15f, 0.15f);
    glBegin(GL_QUADS);
    glVertex2f(0, groundLevel); glVertex2f(WINDOW_W, groundLevel);
    glVertex2f(WINDOW_W, groundLevel - 35); glVertex2f(0, groundLevel - 35);
    glEnd();

    // Road dashed line
    glColor3f(0.8f, 0.8f, 0.2f);
    for(int x = 0; x < WINDOW_W; x += 50) {
        glBegin(GL_QUADS);
        glVertex2f(x, groundLevel - 16); glVertex2f(x+25, groundLevel - 16);
        glVertex2f(x+25, groundLevel - 14); glVertex2f(x, groundLevel - 14);
        glEnd();
    }
}

void drawVolcano() {
    glColor3f(0.15f, 0.12f, 0.15f);
    glBegin(GL_TRIANGLES);
    glVertex2f(0, groundLevel); glVertex2f(400, 300); glVertex2f(800, groundLevel);
    glVertex2f(600, groundLevel); glVertex2f(1000, 350); glVertex2f(1400, groundLevel);
    glEnd();

    float baseL = craterX - 500, baseR = craterX + 500;
    float topL = craterX - 80, topR = craterX + 80;

    glColor3f(0.1f, 0.08f, 0.08f);
    glBegin(GL_POLYGON);
    glVertex2f(baseL, groundLevel); glVertex2f(baseR, groundLevel);
    glVertex2f(topR, craterY); glVertex2f(topL, craterY);
    glEnd();

    glColor3f(0.05f, 0.04f, 0.04f);
    glBegin(GL_TRIANGLES);
    glVertex2f(craterX, craterY); glVertex2f(baseR, groundLevel); glVertex2f(craterX+150, groundLevel);
    glEnd();

    if (currentPhase < PHASE_ERUPTION && randf() < 0.4f) {
        spawnParticle(craterX + randRange(-30, 30), craterY, randRange(-10, 10), randRange(20, 50),
                      randRange(2, 5), randRange(15, 30), 0.4f, 0.4f, 0.4f, 0.5f, 1);
    }
}

void drawLavaFlood() {
    if (lavaFloodProgress <= 0) return;

    float floodH = lavaFloodProgress * 300.0f;
    float floodBaseL = (craterX - 80) - (lavaFloodProgress * 500.0f);
    float floodBaseR = (craterX + 80) + (lavaFloodProgress * 500.0f);

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    glColor4f(1.0f, 0.3f, 0.0f, 0.8f);
    glBegin(GL_POLYGON);
    glVertex2f(craterX - 80, craterY); glVertex2f(craterX + 80, craterY);
    glVertex2f(floodBaseR, craterY - floodH); glVertex2f(floodBaseL, craterY - floodH);
    glEnd();

    glColor4f(1.0f, 0.8f, 0.2f, 0.9f);
    glBegin(GL_POLYGON);
    glVertex2f(craterX - 40, craterY); glVertex2f(craterX + 40, craterY);
    glVertex2f(craterX + 40 + (lavaFloodProgress*300), craterY - floodH);
    glVertex2f(craterX - 40 - (lavaFloodProgress*300), craterY - floodH);
    glEnd();
    glDisable(GL_BLEND);

    for (int i = 0; i < buildingCount; i++) {
        if (!buildings[i].destroyed) {
            if (buildings[i].x > floodBaseL && buildings[i].x < floodBaseR) {
                buildings[i].destroyed = 1;
                buildings[i].destroyTime = totalTime;
                for(int p=0; p<20; p++) spawnParticle(buildings[i].x, buildings[i].y+20, randRange(-50,50), randRange(50,150), 2, 8, 1, 0.4f, 0, 1, 2);
            }
        }
    }
}

void drawCity() {
    for (int i = 0; i < buildingCount; i++) {
        Building *b = &buildings[i];
        glPushMatrix();

        if (b->destroyed) {
            b->shearAmount = lerpf(b->shearAmount, 1.2f * (b->x < craterX ? -1 : 1), 0.03f);
            b->collapseY = lerpf(b->collapseY, b->height * 0.8f, 0.02f);
            float remH = b->height - b->collapseY;
            if (remH < 5) remH = 5;

            glTranslatef(b->x + b->width / 2, b->y, 0);
            applyShearing(b->shearAmount, 0);
            glTranslatef(-(b->x + b->width / 2), -b->y, 0);

            glColor3f(b->r * 0.3f, 0.05f, 0.0f);
            glBegin(GL_QUADS);
            glVertex2f(b->x, b->y); glVertex2f(b->x + b->width, b->y);
            glColor3f(0.1f, 0.1f, 0.1f);
            glVertex2f(b->x + b->width, b->y + remH); glVertex2f(b->x, b->y + remH);
            glEnd();
        } else {
            glColor3f(b->r, b->g, b->b);
            glBegin(GL_QUADS);
            glVertex2f(b->x, b->y); glVertex2f(b->x + b->width, b->y);
            glColor3f(b->r * 0.5f, b->g * 0.5f, b->b * 0.5f);
            glVertex2f(b->x + b->width, b->y + b->height); glVertex2f(b->x, b->y + b->height);
            glEnd();

            glColor3f(0.8f, 0.8f, 0.5f);
            for (float wy = b->y + 10; wy < b->y + b->height - 10; wy += 15)
                for (float wx = b->x + 5; wx < b->x + b->width - 5; wx += 10)
                    if (randf() > 0.3f) {
                        glBegin(GL_QUADS);
                        glVertex2f(wx, wy); glVertex2f(wx + 4, wy);
                        glVertex2f(wx + 4, wy + 6); glVertex2f(wx, wy + 6);
                        glEnd();
                    }

            glColor3f(0.5f, 0.5f, 0.5f); glPointSize(2);
            drawLineBresenham((int)(b->x + b->width/2), (int)(b->y + b->height), (int)(b->x + b->width/2), (int)(b->y + b->height + 20));
            glPointSize(1);
        }
        glPopMatrix();
    }
}

void drawDrone() {
    if (!droneVisible) return;
    glPushMatrix();
    glTranslatef(droneX, droneY, 0);
    glScalef(droneScale, droneScale, 1);

    float hover = sinf(totalTime * 3.0f) * 10.0f;
    glTranslatef(0, hover, 0);

    glColor3f(0.8f, 0.8f, 0.9f);
    glBegin(GL_POLYGON);
    glVertex2f(-20, -10); glVertex2f(20, -10); glVertex2f(30, 0);
    glVertex2f(20, 10); glVertex2f(-20, 10); glVertex2f(-30, 0);
    glEnd();

    glColor3f(0.2f, 0.8f, 1.0f);
    drawCircleMidpoint(0, 0, 6);

    glColor3f(0.3f, 0.3f, 0.3f); glLineWidth(3);
    glBegin(GL_LINES);
    glVertex2f(-20, 5); glVertex2f(-50, 15);
    glVertex2f(20, 5); glVertex2f(50, 15);
    glEnd(); glLineWidth(1);

    rotorAngle += 1000 * dt;
    for (int dir = -1; dir <= 1; dir += 2) {
        glPushMatrix();
        glTranslatef(dir * 50, 18, 0);
        glRotatef(rotorAngle * dir, 0, 1, 0);
        glColor3f(0.1f, 0.1f, 0.1f);
        glBegin(GL_QUADS);
        glVertex2f(-25, -2); glVertex2f(25, -2); glVertex2f(25, 2); glVertex2f(-25, 2);
        glEnd();
        glPopMatrix();
    }

    if (randf() < 0.6f) {
        spawnParticle(droneX - 50, droneY + hover + 10, 0, -50, 0.5f, 4, 0.5f, 0.8f, 1.0f, 0.5f, 4);
        spawnParticle(droneX + 50, droneY + hover + 10, 0, -50, 0.5f, 4, 0.5f, 0.8f, 1.0f, 0.5f, 4);
    }

    if(currentPhase == PHASE_DRONE_HOVER || currentPhase == PHASE_PROBE_DROP) {
        glColor3f(1, 0, 0);
        float tX = craterX, tY = craterY + 20;
        glPointSize(2);
        drawLineDDA(tX-30, tY, tX+30, tY);
        drawLineDDA(tX, tY-30, tX, tY+30);
        drawCircleMidpoint((int)tX, (int)tY, 20);

        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(1, 0, 0, 0.3f);
        glBegin(GL_LINES); glVertex2f(0, -10); glVertex2f(tX - droneX, tY - (droneY+hover)); glEnd();
        glDisable(GL_BLEND);
    }
    glPopMatrix();
}

void drawProbe() {
    if (!probeVisible) return;
    glPushMatrix();
    glTranslatef(probeX, probeY, 0);

    glColor3f(0.9f, 0.6f, 0.1f);
    glBegin(GL_POLYGON);
    glVertex2f(-8, 15); glVertex2f(8, 15); glVertex2f(12, 0);
    glVertex2f(8, -15); glVertex2f(-8, -15); glVertex2f(-12, 0);
    glEnd();

    if (sinf(totalTime * 15) > 0) {
        glColor3f(1, 0, 0); drawCircleMidpoint(0, -10, 3);
    }
    glPopMatrix();
}

// ============================================================
// RECURSIVE LIGHTNING (In ash cloud)
// ============================================================
void generateLightning(float x1, float y1, float x2, float y2, int depth, float disp) {
    if(depth <= 0 || lightningCount >= MAX_LIGHTNING - 1) {
        if(lightningCount < MAX_LIGHTNING) {
            lightning[lightningCount] = (LightningSegment){x1, y1, x2, y2, 1.0f, 1};
            lightningCount++;
        }
        return;
    }
    float mx = (x1 + x2) / 2 + randRange(-disp, disp);
    float my = (y1 + y2) / 2 + randRange(-disp, disp);
    generateLightning(x1, y1, mx, my, depth - 1, disp * 0.55f);
    generateLightning(mx, my, x2, y2, depth - 1, disp * 0.55f);
}

void drawLightning() {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int i = 0; i < lightningCount; i++) {
        if (!lightning[i].active) continue;
        float b = lightning[i].brightness;
        float lx1 = lightning[i].x1, ly1 = lightning[i].y1;
        float lx2 = lightning[i].x2, ly2 = lightning[i].y2;
        if (cohenSutherlandClip(&lx1, &ly1, &lx2, &ly2)) {
            glLineWidth(4); glColor4f(0.8f, 0.3f, 1.0f, b * 0.5f);
            glBegin(GL_LINES); glVertex2f(lx1, ly1); glVertex2f(lx2, ly2); glEnd();
            glLineWidth(2); glColor4f(1.0f, 0.9f, 1.0f, b);
            glBegin(GL_LINES); glVertex2f(lx1, ly1); glVertex2f(lx2, ly2); glEnd();
        }
        lightning[i].brightness -= dt * 3.0f;
        if (lightning[i].brightness <= 0) lightning[i].active = 0;
    }
    glLineWidth(1); glDisable(GL_BLEND);
}

// ============================================================
// 3D SCENE (Segment 5)
// ============================================================
void draw3DScene() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluPerspective(60.0, (double)WINDOW_W / WINDOW_H, 1.0, 4000.0);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();

    cameraAngle3D += 5 * dt;
    float camX = sinf(cameraAngle3D * PI / 180) * 800.0f;
    float camZ = cosf(cameraAngle3D * PI / 180) * 800.0f;
    float camY = 400.0f + sinf(totalTime * 0.5f) * 50.0f;

    gluLookAt(camX, camY, camZ, 0, 0, 0, 0, 1, 0);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    GLfloat ambLight[] = {0.1f, 0.02f, 0.02f, 1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambLight);

    glEnable(GL_LIGHT0);
    GLfloat l0pos[] = {0, 50, 0, 1};
    float pulse = 0.7f + 0.3f * sinf(totalTime * 4.0f);
    GLfloat l0diff[] = {1.0f * pulse, 0.4f * pulse, 0.0f, 1};
    GLfloat l0spec[] = {1, 0.6f, 0.2f, 1};
    glLightfv(GL_LIGHT0, GL_POSITION, l0pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, l0diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, l0spec);
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.002f);

    glEnable(GL_FOG);
    GLfloat fogCol[] = {0.1f, 0.02f, 0.01f, 1};
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fogCol);
    glFogf(GL_FOG_START, 300); glFogf(GL_FOG_END, 1800);

    glNormal3f(0, 1, 0);
    glColor3f(0.08f, 0.03f, 0.02f);
    glBegin(GL_QUADS);
    glVertex3f(-2000, 0, -2000); glVertex3f(2000, 0, -2000);
    glVertex3f(2000, 0, 2000); glVertex3f(-2000, 0, 2000);
    glEnd();

    GLfloat cEmit[] = {0.8f * pulse, 0.3f * pulse, 0, 1};
    glMaterialfv(GL_FRONT, GL_EMISSION, cEmit);
    glColor3f(1.0f, 0.3f, 0.0f);
    for(int i=0; i<8; i++) {
        glPushMatrix();
        glRotatef(i * 45.0f, 0, 1, 0);
        glBegin(GL_QUADS);
        glVertex3f(-30, 2, 0); glVertex3f(30, 2, 0);
        glVertex3f(80, 2, 1200); glVertex3f(-80, 2, 1200);
        glEnd();
        glPopMatrix();
    }
    GLfloat noEmit[] = {0, 0, 0, 1};
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);

    GLfloat bSpc[] = {0.2f, 0.1f, 0.05f, 1};
    glMaterialfv(GL_FRONT, GL_SPECULAR, bSpc);
    glMaterialf(GL_FRONT, GL_SHININESS, 16);

    for (int i = 0; i < 60; i++) {
        float bx = sinf(i * 3.1f) * 500;
        float bz = cosf(i * 2.7f) * 500;
        if(bx*bx + bz*bz < 10000) continue;

        float size = 20 + fmodf(i*13.0f, 40.0f);
        glColor3f(0.1f, 0.05f, 0.05f);
        glPushMatrix();
        glTranslatef(bx, size/2, bz);
        glRotatef(i * 25.0f, 0, 1, 0);
        glRotatef(i * 10.0f, 1, 0, 0);
        glutSolidCube(size);
        glPopMatrix();
    }

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float plumeH = 800;
    for(int s=0; s<20; s++) {
        float t = (float)s / 20.0f;
        float sy = t * plumeH;
        float sr = 50 + sinf(t * PI) * 80;
        float sw = sinf(t * 3 + totalTime) * 30;
        glColor4f(0.1f, 0.05f, 0.05f, 0.8f);
        glPushMatrix(); glTranslatef(sw, sy, sw * 0.5f);
        glutSolidSphere(sr, 8, 8);
        glPopMatrix();
    }

    glDisable(GL_BLEND); glDisable(GL_FOG); glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING); glDisable(GL_LIGHT0); glDisable(GL_LIGHT1);
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
}

// ============================================================
// HUD & OVERLAYS
// ============================================================
void drawHUD() {
    int seg = getCurrentSegment();
    SegmentInfo *s = &segments[seg];
    float alpha = 0.9f;

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0, 0, 0, 0.7f);
    glBegin(GL_QUADS);
    glVertex2f(8, WINDOW_H - 8); glVertex2f(388, WINDOW_H - 8);
    glVertex2f(388, WINDOW_H - 160); glVertex2f(8, WINDOW_H - 160);
    glEnd();

    glColor4f(s->r, s->g, s->b, alpha);
    glBegin(GL_QUADS);
    glVertex2f(8, WINDOW_H - 8); glVertex2f(14, WINDOW_H - 8);
    glVertex2f(14, WINDOW_H - 160); glVertex2f(8, WINDOW_H - 160);
    glEnd();

    glColor3f(s->r, s->g, s->b);
    glRasterPos2f(20, WINDOW_H - 30);
    for (int i = 0; s->segmentTitle[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s->segmentTitle[i]);

    glColor3f(0.9f, 0.9f, 0.9f);
    for (int i = 0; i < s->conceptCount; i++) {
        float y = WINDOW_H - 55 - i * 20;
        drawCircleMidpoint(24, (int)y + 4, 3);
        glRasterPos2f(32, y);
        for (int j = 0; s->concepts[i][j]; j++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s->concepts[i][j]);
    }

    glColor4f(0, 0, 0, 0.7f);
    glBegin(GL_QUADS);
    glVertex2f(WINDOW_W - 220, WINDOW_H - 8); glVertex2f(WINDOW_W - 8, WINDOW_H - 8);
    glVertex2f(WINDOW_W - 8, WINDOW_H - 100); glVertex2f(WINDOW_W - 220, WINDOW_H - 100);
    glEnd();

    char buf[128];
    glColor3f(0, 1, 1);
    sprintf(buf, "MISSION TIME: %.1fs", totalTime);
    glRasterPos2f(WINDOW_W - 210, WINDOW_H - 30);
    for (int i = 0; buf[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, buf[i]);

    glColor3f(1, 1, 0);
    sprintf(buf, "VOLCANO TEMP: %.0f C", 800.0f + (currentPhase>=PHASE_ERUPTION ? 1200.0f : sinf(totalTime)*50.0f));
    glRasterPos2f(WINDOW_W - 210, WINDOW_H - 50);
    for (int i = 0; buf[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, buf[i]);

    glColor3f(1, 0, 0);
    sprintf(buf, "LAVA LEVEL: %.1f m", lavaFloodProgress * 100.0f);
    glRasterPos2f(WINDOW_W - 210, WINDOW_H - 70);
    for (int i = 0; buf[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, buf[i]);

    if (segmentBannerTime > 0) {
        float bAlpha = sinf(clampf(segmentBannerTime, 0, PI));
        glColor4f(0, 0, 0, 0.8f * bAlpha);
        glBegin(GL_QUADS);
        glVertex2f(0, WINDOW_H / 2 - 30); glVertex2f(WINDOW_W, WINDOW_H / 2 - 30);
        glVertex2f(WINDOW_W, WINDOW_H / 2 + 30); glVertex2f(0, WINDOW_H / 2 + 30);
        glEnd();
        glColor4f(s->r, s->g, s->b, bAlpha);
        glRasterPos2f(WINDOW_W / 2 - strlen(s->segmentTitle) * 5.0f, WINDOW_H / 2 - 5);
        for (int i = 0; s->segmentTitle[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s->segmentTitle[i]);
    }

    if (scanlineEnabled) {
        glColor4f(0, 0, 0, 0.1f);
        glBegin(GL_LINES);
        for (int y = 0; y < WINDOW_H; y += 3) { glVertex2f(0, (float)y); glVertex2f(WINDOW_W, (float)y); }
        glEnd();
    }
    glDisable(GL_BLEND);
}

// ============================================================
// PHASE LOGIC (Extended Timings)
// ============================================================
int lastSegment = -1;
void updatePhase() {
    phaseTime += dt; totalTime += dt; segmentTime += dt;
    int seg = getCurrentSegment();
    if (seg != lastSegment) { lastSegment = seg; segmentTime = 0; segmentBannerTime = PI; }
    if (segmentBannerTime > 0) segmentBannerTime -= dt * 1.5f;
    screenShake *= 0.95f;

    switch (currentPhase) {
        case PHASE_IDLE:
            if (phaseTime > 8.0f) { currentPhase = PHASE_VOLCANO_RUMBLE; phaseTime = 0; }
            break;
        case PHASE_VOLCANO_RUMBLE:
            screenShake = 2.0f;
            if (phaseTime > 12.0f) { currentPhase = PHASE_DRONE_APPROACH; phaseTime = 0; }
            break;

        case PHASE_DRONE_APPROACH:
            droneVisible = 1;
            droneX = lerpf(-200, WINDOW_W / 2.0f, smoothstep(0, 10, phaseTime)); // Slower approach
            droneY = lerpf(600, 500, smoothstep(0, 10, phaseTime));
            if (phaseTime > 12.0f) { currentPhase = PHASE_DRONE_HOVER; phaseTime = 0; }
            break;
        case PHASE_DRONE_HOVER:
            if (phaseTime > 8.0f) { currentPhase = PHASE_PROBE_DROP; phaseTime = 0; }
            break;

        case PHASE_PROBE_DROP:
            if(phaseTime > 2.0f && !probeVisible) {
                probeVisible = 1;
                probeX = droneX; probeY = droneY - 20;
                probeVY = -50.0f;
            }
            if(phaseTime > 5.0f) { currentPhase = PHASE_PROBE_FALL; phaseTime = 0; }
            break;
        case PHASE_PROBE_FALL:
            if(probeVisible) {
                probeVY -= 300 * dt;
                probeY += probeVY * dt;
                droneX -= 150 * dt; droneY += 100 * dt; // Drone escapes
                if (probeY <= craterY) {
                    probeVisible = 0;
                    currentPhase = PHASE_ERUPTION; phaseTime = 0;
                    screenShake = 40.0f;

                    // Trigger vehicle escape panic
                    for(int i=0; i<MAX_VEHICLES; i++) vehicles[i].escaping = 1;

                    // Giant eruption burst
                    for(int i=0; i<400; i++) {
                        float ang = randRange(PI, PI*2);
                        float spd = randRange(200, 1000);
                        spawnParticle(craterX, craterY, cosf(ang)*spd, -sinf(ang)*spd, randRange(1, 4), randRange(5, 15), 1.0f, 0.4f, 0.0f, 1.0f, 2);
                    }
                }
            }
            break;

        case PHASE_ERUPTION:
            screenShake = lerpf(40, 10, smoothstep(0, 5, phaseTime));
            for(int i=0; i<15; i++) {
                spawnParticle(craterX+randRange(-40,40), craterY, randRange(-150,150), randRange(300,800), randRange(1, 3), randRange(5,12), 1.0f, randRange(0.2f,0.6f), 0.0f, 0.9f, 2);
            }
            if(randf() < 0.2f) {
                lightningCount = 0;
                generateLightning(craterX+randRange(-100,100), craterY+200, craterX+randRange(-300,300), craterY+600, 5, 80);
            }
            if (phaseTime > 10.0f) { currentPhase = PHASE_LAVA_FLOOD; phaseTime = 0; }
            break;
        case PHASE_LAVA_FLOOD:
            screenShake = 5.0f;
            lavaFloodProgress = smoothstep(0, 15, phaseTime); // Slower, dramatic lava flood
            for(int i=0; i<10; i++) spawnParticle(craterX+randRange(-40,40), craterY, randRange(-100,100), randRange(200,600), 2, 8, 1.0f, 0.4f, 0.0f, 0.9f, 2);
            if (phaseTime > 15.0f) { currentPhase = PHASE_ASH_FALL; phaseTime = 0; }
            break;

        case PHASE_ASH_FALL:
            for(int i=0; i<10; i++) spawnParticle(randRange(0, WINDOW_W), WINDOW_H+50, 0, randRange(-200, -100), 5, randRange(2, 6), 0.2f, 0.2f, 0.2f, 0.8f, 3);
            if (phaseTime > 8.0f) { currentPhase = PHASE_AFTERMATH; phaseTime = 0; show3D = 1; }
            break;
        case PHASE_AFTERMATH:
        case PHASE_3D_VIEW:
            if (phaseTime > 25.0f) { // Long 3D Pan
                currentPhase = PHASE_IDLE; phaseTime = 0; totalTime = 0; segmentTime = 0;
                droneVisible = 0; probeVisible = 0; show3D = 0; lavaFloodProgress = 0;
                for(int i=0; i<MAX_PARTICLES; i++) particles[i].active = 0;
                initCity();
                initVehicles();
            }
            break;
        default: break;
    }
}

// ============================================================
// MAIN DISPLAY
// ============================================================
void display() {
    if (show3D) {
        glClearColor(0.1f, 0.02f, 0.01f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        draw3DScene();
        glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
        gluOrtho2D(0, WINDOW_W, 0, WINDOW_H);
        glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
        drawHUD();
        glMatrixMode(GL_PROJECTION); glPopMatrix();
        glMatrixMode(GL_MODELVIEW); glPopMatrix();
    } else {
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        gluOrtho2D(0, WINDOW_W, 0, WINDOW_H);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();

        if (screenShake > 0.1f) glTranslatef(sinf(totalTime*50)*screenShake, cosf(totalTime*45)*screenShake, 0);

        drawSky();
            glColor3f(0.7f, 0.3f, 0.0f);
            drawCircleMidpoint(1120, 700, 50);
        drawVolcano();
        drawCity();

        drawVehicles(); // Cars rendered below lava but above ground
        drawLavaFlood();

        drawDrone();
        drawProbe();
        renderParticles();
        drawLightning();
        drawHUD();
    }
    glutSwapBuffers();
}

void timerFunc(int v) {
    updatePhase();
    updateVehicles(); // Updates car traffic AI
    updateParticles();
    glutPostRedisplay();
    glutTimerFunc(16, timerFunc, 0);
}

void keyboard(unsigned char key, int x, int y) {
    if (key == 27) exit(0);
    if (key == 's' || key == 'S') scanlineEnabled = !scanlineEnabled;
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(30, 30);
    glutCreateWindow("VOLCANIC ERUPTION - CG Project");

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPointSize(1); glLineWidth(1);
    srand((unsigned)time(NULL));
    initCity();
    initVehicles();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, timerFunc, 0);
    glutMainLoop();
    return 0;
}

