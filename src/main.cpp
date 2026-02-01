#include <cmath>
#include <cstdio>
#include <cstring>
#include <raylib.h>
#include <vector>

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//                          debuging
bool DEBUG = false;

//                          window properties
#define WIDTH 1024.0f
#define HEIGHT 768.0f

// ROW_COUT * COL_COUNT = total cells
#define CELL_SIZE 16
#define ROW_COUNT (int)WIDTH / CELL_SIZE
#define COL_COUNT (int)HEIGHT / CELL_SIZE

bool debugGrid[ROW_COUNT][COL_COUNT] = {};

//                          initial particle properties
#define MAX_PARTICLES 1000
#define PARTICLE_RAD (float)GetRandomValue(1, 5)
#define COL colors[GetRandomValue(0, MAX_COLORS_COUNT - 1)]
#define POSX (float)GetRandomValue(WIDTH / 10, (WIDTH / 10) * 9)
#define POSY (float)GetRandomValue(HEIGHT / 10, (HEIGHT / 10) * 9)
#define VEL (float)GetRandomValue(-200, 200)

typedef struct {
  float x, y, r, vx, vy;
  Color col;
} Particle;

typedef struct {
  Particle particle;
  int cell[2];
} ParticleCell;

#define MAX_COLORS_COUNT 18

Color colors[MAX_COLORS_COUNT] = {
    MAROON,    ORANGE, DARKGREEN, DARKBLUE, DARKPURPLE, DARKBROWN,
    GRAY,      RED,    GOLD,      LIME,     VIOLET,     BROWN,
    LIGHTGRAY, YELLOW, GREEN,     SKYBLUE,  PURPLE,     BEIGE};

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//                          check collision between particles - return bool
bool checkCollision(ParticleCell &p1, ParticleCell &p2) {
  float dx = p2.particle.x - p1.particle.x;
  float dy = p2.particle.y - p1.particle.y;

  float distSq = dx * dx + dy * dy;
  float radiusSum = p1.particle.r + p2.particle.r;

  return distSq < radiusSum * radiusSum;
}

//                          physics contained in each collision
void Collision(ParticleCell &particle1, ParticleCell &particle2) {
  Particle &p1 = particle1.particle;
  Particle &p2 = particle2.particle;

  float dx = p2.x - p1.x;
  float dy = p2.y - p1.y;

  float sqrtd = sqrt(dx * dx + dy * dy);

  float midx = (p1.x + p2.x) / 2;
  float midy = (p1.y + p2.y) / 2;

  if (sqrtd < 0.0001f)
    return;
  else {
    p1.x = midx - p1.r * dx / sqrtd;
    p1.y = midy - p1.r * dy / sqrtd;
    p2.x = midx + p2.r * dx / sqrtd;
    p2.y = midy + p2.r * dy / sqrtd;
  }

  float m = p1.r + p2.r;
  float dm = p1.r - p2.r;

  float tempx1 = p1.vx;
  float tempy1 = p1.vy;
  float tempx2 = p2.vx;
  float tempy2 = p2.vy;

  p1.vx = ((dm / m) * tempx1 + (2 * p2.r / m) * tempx2);
  p1.vy = ((dm / m) * tempy1 + (2 * p2.r / m) * tempy2);
  p2.vx = ((2 * p1.r / m) * tempx1 - (dm / m) * tempx2);
  p2.vy = ((2 * p1.r / m) * tempy1 - (dm / m) * tempy2);
}

//                          loops through cells and checks for nearby particles
void gridCheck(std::vector<ParticleCell> &particles,
               std::vector<int> grid[ROW_COUNT][COL_COUNT]) {

  std::memset(debugGrid, 0, sizeof(debugGrid));

  for (int i = 0; i < ROW_COUNT; i++) {
    for (int j = 0; j < COL_COUNT; j++)
      grid[i][j].clear();
  }

  for (int i = 0; i < particles.size(); i++) {
    int cx = particles[i].cell[0];
    int cy = particles[i].cell[1];

    if (cx < 0 || cx >= ROW_COUNT || cy < 0 || cy >= COL_COUNT)
      continue;

    grid[cx][cy].push_back(i);
  }

  for (int i = 0; i < particles.size(); i++) {
    int cx = particles[i].cell[0];
    int cy = particles[i].cell[1];

    if (cx < 0 || cx >= ROW_COUNT || cy < 0 || cy >= COL_COUNT)
      continue;

    if (DEBUG)
      debugGrid[cx][cy] = true;

    for (int dx = -1; dx <= 1; dx++) {
      for (int dy = -1; dy <= 1; dy++) {

        if (DEBUG) {
          DrawRectangleV(
              {(float)(CELL_SIZE * (cx + dx) + (float)CELL_SIZE / 4),
               (float)(CELL_SIZE * (cy + dy) + (float)CELL_SIZE / 4)},
              {(float)CELL_SIZE / 2, (float)CELL_SIZE / 2}, BLUE);
        }

        int newCx = cx + dx;
        int newCy = cy + dy;

        if (newCx < 0 || newCx >= ROW_COUNT || newCy < 0 || newCy >= COL_COUNT)
          continue;

        for (int j : grid[newCx][newCy]) {
          if (i < j && checkCollision(particles[i], particles[j]))
            Collision(particles[i], particles[j]);
        }
      }
    }
  }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// initialize the particles
void initParticles(std::vector<ParticleCell> &particles) {
  for (int i = 0; i < MAX_PARTICLES; i++)
    particles.push_back({{POSX, POSY, PARTICLE_RAD, VEL, VEL, COL},
                         {static_cast<int>(WIDTH / 2 / CELL_SIZE),
                          static_cast<int>(HEIGHT / 2 / CELL_SIZE)}});
}

// draw the particles on screen
void DrawParticles(std::vector<ParticleCell> &particles) {
  for (int i = 0; i < particles.size(); i++) {
    Particle particle = particles[i].particle;
    DrawCircle(particle.x, particle.y, particle.r, particle.col);
  }
}

// update the particle data
void UpdateParticles(std::vector<ParticleCell> &particles,
                     std::vector<int> grid[ROW_COUNT][COL_COUNT]) {
  gridCheck(particles, grid);

  for (int i = 0; i < particles.size(); i++) {
    Particle particle = particles[i].particle;

    particle.x += particle.vx * GetFrameTime();
    particle.y += particle.vy * GetFrameTime();

    float x = particle.x;
    float y = particle.y;
    float r = particle.r;

    particles[i].cell[0] = (int)x / CELL_SIZE;
    particles[i].cell[1] = (int)y / CELL_SIZE;

    if (x - r < 0) { // left bound
      particle.x = r;
      particle.vx = -particle.vx;
    }
    if (x + r > WIDTH) { // right bound
      particle.x = WIDTH - r;
      particle.vx = -particle.vx;
    }
    if (y - r < 0) { // upper bound
      particle.y = r;
      particle.vy = -particle.vy;
    }
    if (y + r > HEIGHT) { // lower bound
      particle.y = HEIGHT - r;
      particle.vy = -particle.vy;
    }

    particles[i].particle = particle;
  }
}

int main() {

  InitWindow(WIDTH, HEIGHT, "particles");
  SetTargetFPS(240);

  std::vector<int> grid[ROW_COUNT][COL_COUNT];

  std::vector<ParticleCell> particles;
  initParticles(particles);

  while (!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(BLACK);
    DrawFPS(5, 5);

    if (IsKeyPressed(KEY_SPACE))
      DEBUG = !DEBUG;

    if (DEBUG) {
      for (int i = 0; i < COL_COUNT; i++)
        DrawLine(0, CELL_SIZE * i, WIDTH, CELL_SIZE * i, GRAY);
      for (int i = 0; i < ROW_COUNT; i++)
        DrawLine(CELL_SIZE * i, 0, CELL_SIZE * i, HEIGHT, GRAY);

      for (int i = 0; i < ROW_COUNT; i++)
        for (int j = 0; j < COL_COUNT; j++)
          if (debugGrid[i][j])
            DrawRectangleV({(float)(CELL_SIZE * i), (float)(CELL_SIZE * j)},
                           {CELL_SIZE, CELL_SIZE}, PINK);
    }

    UpdateParticles(particles, grid);
    DrawParticles(particles);

    // stopwatch
    static char buf[32];
    std::snprintf(buf, sizeof(buf), "%.3f", GetTime());
    DrawText(buf, 5, 50, 25, WHITE);

    EndDrawing();
  }

  CloseWindow();

  return 0;
}
