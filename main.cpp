#include <iostream>
#include <cmath>
#include <random>
#include <algorithm>
#include "Agent.hpp"
#include "ImageMapper.hpp"
#include "Engine.hpp"

const int WIDTH = 900;
const int HEIGHT = 900;
const int NUM_AGENTS = 10000;
const float PI = 3.14159265f;
const float REPULSION = -10.0f;
const float MAX_SPEED = 6.0f;

std::mt19937 rng(42);

float getRandomFloat(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng);
}

void addZone(uint8_t* terrainGrid, int centerX, int centerY, int radius, TerrainType type) {
    for (int i = centerX - radius; i <= centerX + radius; i++) {
        for (int j = centerY - radius; j <= centerY + radius; j++) {
            if (validCoords(i, j)) terrainGrid[j * WIDTH + i] = type;
        }
    }
}

int main(int argc, char** argv) {

    // --- Terrain Setup ---
    uint8_t* terrainGrid = new uint8_t[WIDTH * HEIGHT];

    if (argc >= 2) {
        if (!loadTerrainMap(argv[1], terrainGrid, WIDTH, HEIGHT))
            return -1;
    } else {
        std::fill(terrainGrid, terrainGrid + (WIDTH * HEIGHT), AIR);
    }

    // Draw Food zones in corners, Home zone in center
    addZone(terrainGrid, 50,  50,  15, FOOD);
    addZone(terrainGrid, 50,  849, 15, FOOD);
    addZone(terrainGrid, 849, 50,  15, FOOD);
    addZone(terrainGrid, 849, 849, 15, FOOD);
    addZone(terrainGrid, 449, 449, 15, HOME);

    // --- Grid Setup (3 channels: R, G, B) ---
    float* readGrid  = new float[WIDTH * HEIGHT * 3];
    float* writeGrid = new float[WIDTH * HEIGHT * 3];
    std::fill(readGrid,  readGrid  + (WIDTH * HEIGHT * 3), 0.0f);
    std::fill(writeGrid, writeGrid + (WIDTH * HEIGHT * 3), 0.0f);

    // --- Agent Setup ---
    Agent* agents = new Agent[NUM_AGENTS];

    int HomeX = 449, HomeY = 449, HomeRadius = 15;

    for (int i = 0; i < NUM_AGENTS; i++) {
        agents[i].x     = getRandomFloat(HomeX - HomeRadius, HomeX + HomeRadius);
        agents[i].y     = getRandomFloat(HomeY - HomeRadius, HomeY + HomeRadius);
        agents[i].angle = getRandomFloat(0.0f, 2.0f * PI);
        agents[i].speed = getRandomFloat(0.8f * MAX_SPEED, MAX_SPEED);
        agents[i].hasFood = false;
    }

    // --- Engine Setup ---
    RenderEngine engine(WIDTH, HEIGHT);
    if (!engine.init()) {
        std::cerr << "Failed to initialize graphics engine!" << std::endl;
        return -1;
    }

    // --- Main Loop ---
    while (!engine.shouldClose()) {

        // Step A: Diffuse and Decay (3 channels)
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                for (int c = 0; c < 3; c++) {
                    float sum = 0.0f;
                    for (int offsetX = -1; offsetX <= 1; offsetX++) {
                        for (int offsetY = -1; offsetY <= 1; offsetY++) {
                            int X = x + offsetX;
                            int Y = y + offsetY;
                            if (validCoords(X, Y)) {
                                sum += readGrid[(Y * WIDTH + X) * 3 + c];
                            }
                        }
                    }
                    float averageBlur = sum / 9.0f;
                    float finalValue  = averageBlur * 0.995f;
                    finalValue = std::min(finalValue, 5.0f);
                    writeGrid[(y * WIDTH + x) * 3 + c] = finalValue;
                }
            }
        }

        // Step B: Update Agents
        for (int i = 0; i < NUM_AGENTS; ++i) {
            agents[i].x += cos(agents[i].angle) * agents[i].speed;
            agents[i].y += sin(agents[i].angle) * agents[i].speed;

            // Boundary bounce
            if (agents[i].x < 0)       { agents[i].x = 0;          agents[i].angle = PI - agents[i].angle; }
            if (agents[i].x >= WIDTH)   { agents[i].x = WIDTH - 1;  agents[i].angle = PI - agents[i].angle; }
            if (agents[i].y < 0)        { agents[i].y = 0;          agents[i].angle = -agents[i].angle; }
            if (agents[i].y >= HEIGHT)  { agents[i].y = HEIGHT - 1; agents[i].angle = -agents[i].angle; }

            agents[i].senseAndSteer(readGrid, terrainGrid);
            agents[i].detectState(terrainGrid);
            agents[i].deposit(writeGrid);
        }

        // Step C: Render
        engine.renderFrame(writeGrid);

        // Step D: Swap buffers
        float* temp = readGrid;
        readGrid    = writeGrid;
        writeGrid   = temp;
    }

    delete[] readGrid;
    delete[] writeGrid;
    delete[] agents;
    delete[] terrainGrid;
    engine.shutdown();
    return 0;
}