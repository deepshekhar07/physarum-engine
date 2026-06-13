#include <iostream>
#include <cmath>
#include <random>
#include "Engine.hpp"

const int WIDTH = 1024;
const int HEIGHT = 1024;
const int NUM_AGENTS = 10000;

struct Agent {
    float x, y;
    float vx, vy;
};

void setTrail(float* grid, int x, int y, float value) {
    if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
        grid[y * WIDTH + x] = value;
    }
}

int main() {
    RenderEngine engine(WIDTH, HEIGHT);
    if (!engine.init()) {
        std::cerr << "Failed to initialize graphics engine!" << std::endl;
        return -1;
    }

    float* trailGrid = new float[WIDTH * HEIGHT];
    Agent* agents = new Agent[NUM_AGENTS];

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> distAngle(0, 2.0f * 3.14159f);
    std::uniform_real_distribution<float> distRadius(10.0f, 500.0f);
    std::uniform_int_distribution<int> distDir(0, 1);

    float cx = WIDTH / 2.0f;
    float cy = HEIGHT / 2.0f;
    float orbitSpeed = 2.0f;

    for (int i = 0; i < NUM_AGENTS; ++i) {
        // Place agents at random angles and radii from center
        float angle = distAngle(rng);
        float radius = distRadius(rng);

        agents[i].x = cx + radius * std::cos(angle);
        agents[i].y = cy + radius * std::sin(angle);

        // Tangential velocity perpendicular to radius
        int dir = distDir(rng) == 0 ? 1 : -1;
        agents[i].vx = dir * (-std::sin(angle)) * orbitSpeed;
        agents[i].vy = dir * ( std::cos(angle)) * orbitSpeed;
    }

    while (!engine.shouldClose()) {
        std::fill(trailGrid, trailGrid + (WIDTH * HEIGHT), 0.0f);

        for (int i = 0; i < NUM_AGENTS; ++i) {
            // Centripetal acceleration toward center
            float dx = cx - agents[i].x;
            float dy = cy - agents[i].y;
            float r = std::sqrt(dx * dx + dy * dy);
            if (r < 0.001f) r = 0.001f;

            float ax = (dx / r) * (orbitSpeed * orbitSpeed / r) * r;
            float ay = (dy / r) * (orbitSpeed * orbitSpeed / r) * r;

            agents[i].vx += ax * 0.016f;
            agents[i].vy += ay * 0.016f;

            // Clamp speed
            float speed = std::sqrt(agents[i].vx * agents[i].vx + agents[i].vy * agents[i].vy);
            if (speed > 3.0f) {
                agents[i].vx = (agents[i].vx / speed) * 3.0f;
                agents[i].vy = (agents[i].vy / speed) * 3.0f;
            }

            agents[i].x += agents[i].vx;
            agents[i].y += agents[i].vy;

            int gridX = static_cast<int>(agents[i].x);
            int gridY = static_cast<int>(agents[i].y);
            setTrail(trailGrid, gridX, gridY, 1.0f);
        }

        engine.renderFrame(trailGrid);
    }

    delete[] trailGrid;
    delete[] agents;
    engine.shutdown();
    return 0;
}
