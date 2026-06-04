#include <graphics.h>
#include <conio.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <math.h>
 
// -- Screen ---------------------------------------------------
const int SCREEN_W = 800;
const int SCREEN_H = 600;
 
// -- Gun ------------------------------------------------------
const int GUN_SPEED = 10;
const int GUN_Y     = SCREEN_H - 80;
 
// -- Bullet ---------------------------------------------------
const int BULLET_SPEED = 16;
 
// -- Target ---------------------------------------------------
const int TARGET_R    = 22;
const int TARGET_ZONE = 220;   // max Y targets spawn at
 
// -- Gameplay -------------------------------------------------
const int MAX_TARGETS = 3;
const int SHOOT_DELAY = 15;    // frames between shots
 
// -- Structs --------------------------------------------------
struct Bullet {
    int  x, y;
    bool active;
};
 
struct Target {
    int  x, y;
    int  vx;      // horizontal speed (+/-)
    int  hp;
    int  color;   // BGI color index
    bool alive;
};
 
struct Particle {
    float x, y;
    float vx, vy;
    float life;   // 1.0 -> 0.0
    int   color;
};
 
// -- Game state -----------------------------------------------
struct Game {
    int  gunX;
    int  score;
    int  lives;
    int  level;
    int  shootCool;
 
    Bullet   bullet;
    Target   targets[MAX_TARGETS];
    Particle particles[200];
    int      numParticles;
};
 
// -- Helpers --------------------------------------------------
int randomInt(int lo, int hi)
{
    return lo + rand() % (hi - lo + 1);
}
 
Target makeTarget(int level)
{
    int colors[] = {RED, CYAN, MAGENTA, YELLOW, GREEN, LIGHTRED, LIGHTCYAN};
 
    Target t;
    t.x     = randomInt(TARGET_R + 10, SCREEN_W - TARGET_R - 10);
    t.y     = randomInt(60, TARGET_ZONE);
    t.vx    = (rand() % 2 ? 1 : -1) * (2 + level);
    t.hp    = (level >= 3) ? 2 : 1;
    t.color = colors[rand() % 7];
    t.alive = true;
    return t;
}
 
void spawnParticles(Game& g, int x, int y, int count, int color)
{
    for (int i = 0; i < count && g.numParticles < 200; i++) {
        float angle = (rand() % 360) * 3.14159f / 180.0f;
        float speed = 0.5f + (rand() % 40) / 10.0f;
 
        Particle& p = g.particles[g.numParticles++];
        p.x    = (float)x;
        p.y    = (float)y;
        p.vx   = cosf(angle) * speed;
        p.vy   = sinf(angle) * speed;
        p.life = 1.0f;
        p.color = color;
    }
}
 
// -- Draw: background -----------------------------------------
void drawBackground()
{
    // Clear to black (drawn into back buffer)
    setfillstyle(SOLID_FILL, BLACK);
    bar(0, 0, SCREEN_W, SCREEN_H);
 
    // Ground strip
    setfillstyle(SOLID_FILL, DARKGRAY);
    bar(0, SCREEN_H - 50, SCREEN_W, SCREEN_H);
 
    // Ground glow line
    setcolor(CYAN);
    line(0, SCREEN_H - 50, SCREEN_W, SCREEN_H - 50);
}
 
// -- Draw: gun ------------------------------------------------
void drawGun(int gunX)
{
    // Body
    setfillstyle(SOLID_FILL, DARKGRAY);
    bar(gunX - 15, GUN_Y + 18, gunX + 15, GUN_Y + 40);
    setcolor(CYAN);
    rectangle(gunX - 15, GUN_Y + 18, gunX + 15, GUN_Y + 40);
 
    // Barrel
    setfillstyle(SOLID_FILL, DARKGRAY);
    bar(gunX - 4, GUN_Y, gunX + 4, GUN_Y + 20);
    setcolor(CYAN);
    rectangle(gunX - 4, GUN_Y, gunX + 4, GUN_Y + 20);
 
    // Barrel tip
    setfillstyle(SOLID_FILL, CYAN);
    bar(gunX - 3, GUN_Y - 4, gunX + 3, GUN_Y);
}
 
// -- Draw: bullet ---------------------------------------------
void drawBullet(const Bullet& b)
{
    // Trail
    setcolor(DARKGRAY);
    line(b.x, b.y + 8, b.x, b.y + 20);
    setcolor(YELLOW);
    line(b.x, b.y + 4, b.x, b.y + 12);
 
    // Core
    setfillstyle(SOLID_FILL, YELLOW);
    fillellipse(b.x, b.y, 4, 7);
}
 
// -- Draw: target ---------------------------------------------
void drawTarget(const Target& t)
{
    // Dark fill
    setfillstyle(SOLID_FILL, BLACK);
    fillellipse(t.x, t.y, TARGET_R, TARGET_R);
 
    // Outer ring
    setcolor(t.color);
    circle(t.x, t.y, TARGET_R);
 
    // Inner ring
    circle(t.x, t.y, TARGET_R / 2);
 
    // Center dot
    setfillstyle(SOLID_FILL, t.color);
    fillellipse(t.x, t.y, 5, 5);
 
    // HP bar (only when HP > 1)
    if (t.hp > 1) {
        setcolor(DARKGRAY);
        rectangle(t.x - TARGET_R, t.y - TARGET_R - 10,
                  t.x + TARGET_R, t.y - TARGET_R - 6);
        setfillstyle(SOLID_FILL, t.color);
        bar(t.x - TARGET_R, t.y - TARGET_R - 10,
            t.x + TARGET_R, t.y - TARGET_R - 6);
    }
}
 
// -- Draw: particles ------------------------------------------
void drawParticles(const Game& g)
{
    for (int i = 0; i < g.numParticles; i++) {
        const Particle& p = g.particles[i];
        if (p.life <= 0) continue;
 
        int r = (int)(p.life * 3);
        if (r < 1) r = 1;
 
        setfillstyle(SOLID_FILL, p.color);
        fillellipse((int)p.x, (int)p.y, r, r);
    }
}
 
// -- Draw: HUD ------------------------------------------------
void drawHUD(const Game& g)
{
    char buf[64];
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 1);
 
    setcolor(CYAN);
    sprintf(buf, "SCORE  %04d", g.score);
    outtextxy(16, 12, buf);
 
    sprintf(buf, "LEVEL  %02d", g.level);
    outtextxy(SCREEN_W / 2 - 40, 12, buf);
 
    setcolor(g.lives > 1 ? GREEN : RED);
    sprintf(buf, "LIVES  %d", g.lives);
    outtextxy(SCREEN_W - 130, 12, buf);
}
 
// -- Update ---------------------------------------------------
void update(Game& g)
{
    // Input
    if (kbhit()) {
        char ch = getch();
 
        if ((ch == 'a' || ch == 'A') && g.gunX > 30)
            g.gunX -= GUN_SPEED;
        if ((ch == 'd' || ch == 'D') && g.gunX < SCREEN_W - 30)
            g.gunX += GUN_SPEED;
        if (ch == ' ' && !g.bullet.active && g.shootCool <= 0) {
            g.bullet = {g.gunX, GUN_Y, true};
            g.shootCool = SHOOT_DELAY;
            spawnParticles(g, g.gunX, GUN_Y, 5, YELLOW);
        }
        if (ch == 27)  // ESC
            exit(0);
    }
 
    if (g.shootCool > 0) g.shootCool--;
 
    // Move bullet
    if (g.bullet.active) {
        g.bullet.y -= BULLET_SPEED;
        if (g.bullet.y < 0)
            g.bullet.active = false;
    }
 
    // Move targets
    for (int i = 0; i < MAX_TARGETS; i++) {
        Target& t = g.targets[i];
        if (!t.alive) continue;
 
        t.x += t.vx;
        if (t.x < TARGET_R || t.x > SCREEN_W - TARGET_R)
            t.vx *= -1;
 
        // Target reaches bottom -> lose a life
        if (t.y > SCREEN_H - 55) {
            g.lives--;
            spawnParticles(g, t.x, t.y, 20, RED);
            t = makeTarget(g.level);
            if (g.lives <= 0) return;
        }
    }
 
    // Bullet <-> target collision
    if (g.bullet.active) {
        for (int i = 0; i < MAX_TARGETS; i++) {
            Target& t = g.targets[i];
            if (!t.alive) continue;
 
            int dx = g.bullet.x - t.x;
            int dy = g.bullet.y - t.y;
            if (dx*dx + dy*dy < TARGET_R * TARGET_R) {
                t.hp--;
                g.bullet.active = false;
                spawnParticles(g, t.x, t.y, 10, t.color);
 
                if (t.hp <= 0) {
                    g.score += 10 * g.level;
                    spawnParticles(g, t.x, t.y, 25, t.color);
                    t = makeTarget(g.level);
                    g.level = g.score / 100 + 1;
                }
                break;
            }
        }
    }
 
    // Update particles
    for (int i = 0; i < g.numParticles; i++) {
        Particle& p = g.particles[i];
        p.x    += p.vx;
        p.y    += p.vy;
        p.vy   += 0.15f;   // gravity
        p.life -= 0.04f;
    }
 
    // Compact dead particles
    int alive = 0;
    for (int i = 0; i < g.numParticles; i++)
        if (g.particles[i].life > 0)
            g.particles[alive++] = g.particles[i];
    g.numParticles = alive;
}
 
// -- Game over ------------------------------------------------
void showGameOver(int score, int level)
{
    char buf[64];
 
    setfillstyle(SOLID_FILL, BLACK);
    bar(SCREEN_W/2 - 180, SCREEN_H/2 - 60, SCREEN_W/2 + 180, SCREEN_H/2 + 70);
    setcolor(RED);
    rectangle(SCREEN_W/2 - 180, SCREEN_H/2 - 60, SCREEN_W/2 + 180, SCREEN_H/2 + 70);
 
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 2);
    setcolor(RED);
    outtextxy(SCREEN_W/2 - 90, SCREEN_H/2 - 40, "GAME OVER");
 
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 1);
    setcolor(WHITE);
    sprintf(buf, "Score: %d   Level: %d", score, level);
    outtextxy(SCREEN_W/2 - 80, SCREEN_H/2 + 10, buf);
 
    setcolor(DARKGRAY);
    outtextxy(SCREEN_W/2 - 95, SCREEN_H/2 + 40, "Press any key to exit");
 
    getch();
}
 
// -- Main -----------------------------------------------------
int main()
{
    srand((unsigned)time(0));
    initwindow(SCREEN_W, SCREEN_H, "2D Shooting Game", 0, 0, true);  // true = double buffer
 
    // Initialize game
    Game g;
    g.gunX         = SCREEN_W / 2;
    g.score        = 0;
    g.lives        = 3;
    g.level        = 1;
    g.shootCool    = 0;
    g.numParticles = 0;
    g.bullet.active = false;
    for (int i = 0; i < MAX_TARGETS; i++)
        g.targets[i] = makeTarget(1);
 
    // Game loop
    while (true) {
        update(g);
 
        drawBackground();
        drawParticles(g);
        for (int i = 0; i < MAX_TARGETS; i++)
            if (g.targets[i].alive)
                drawTarget(g.targets[i]);
        if (g.bullet.active)
            drawBullet(g.bullet);
        drawGun(g.gunX);
        drawHUD(g);
 
        swapbuffers();   // flip back buffer to screen -- eliminates flicker
        delay(16);       // ~60 FPS
 
        if (g.lives <= 0) {
            showGameOver(g.score, g.level);
            break;
        }
    }
 
    closegraph();
    return 0;
}
 
