#include <iostream>
#include <cmath>
#include <random>
#include "Engine.hpp"

const int WIDTH = 1024;
const int HEIGHT = 1024;
const int NUM_AGENTS = 10000;

const float PI = 3.14159265f;

struct Agent {
    float x, y;
    float angle;

    float speed = 2.0f;
    float turnAngle = PI / 10.0f;
    float sensorAngleOffset = PI / 3.0f;
    float sensorDistance = 20.0f;

    float readSensor(int sx, int sy, const float* readGrid) {
        if (sx < 0 || sx >= WIDTH || sy < 0 || sy >= HEIGHT) {
            return -10.0f; // off-screen -> repulsion
        }
        return readGrid[sy * WIDTH + sx];
    }

    void senseAndSteer(const float* readGrid, std::mt19937& rng) {
        float sensorAngleLeft  = angle + sensorAngleOffset;
        float sensorAngleFwd   = angle;
        float sensorAngleRight = angle - sensorAngleOffset;

        int leftSensorX = static_cast<int>(x + sensorDistance * std::cos(sensorAngleLeft));
        int leftSensorY = static_cast<int>(y + sensorDistance * std::sin(sensorAngleLeft));

        int fwdSensorX = static_cast<int>(x + sensorDistance * std::cos(sensorAngleFwd));
        int fwdSensorY = static_cast<int>(y + sensorDistance * std::sin(sensorAngleFwd));

        int rightSensorX = static_cast<int>(x + sensorDistance * std::cos(sensorAngleRight));
        int rightSensorY = static_cast<int>(y + sensorDistance * std::sin(sensorAngleRight));

        float weightL = readSensor(leftSensorX, leftSensorY, readGrid);
        float weightF = readSensor(fwdSensorX, fwdSensorY, readGrid);
        float weightR = readSensor(rightSensorX, rightSensorY, readGrid);

        std::uniform_int_distribution<int> coinFlip(0, 1);

        if (weightF > weightL && weightF > weightR) {
            // Rule A: straight ahead, do nothing
        }
        else if (weightF < weightL && weightF < weightR) {
            angle += (coinFlip(rng) == 0) ? turnAngle : -turnAngle;
        }
        else if (weightL > weightR) {
            angle += turnAngle;
        }
        else if (weightR > weightL) {
            angle -= turnAngle;
        }
        else {
            angle += (coinFlip(rng) == 0) ? turnAngle : -turnAngle;
        }
    }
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

    float* readGrid = new float[WIDTH * HEIGHT];
    float* writeGrid = new float[WIDTH * HEIGHT];
    std::fill(readGrid, readGrid + (WIDTH * HEIGHT), 0.0f);
    std::fill(writeGrid, writeGrid + (WIDTH * HEIGHT), 0.0f);

    Agent* agents = new Agent[NUM_AGENTS];

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> distX(0.0f, static_cast<float>(WIDTH));
    std::uniform_real_distribution<float> distY(0.0f, static_cast<float>(HEIGHT));
    std::uniform_real_distribution<float> distAngle(0.0f, 2.0f * PI);
    std::uniform_real_distribution<float> distSpeed(1.0f, 3.0f);

    for (int i = 0; i < NUM_AGENTS; ++i) {
        agents[i].x = distX(rng);
        agents[i].y = distY(rng);
        agents[i].angle = distAngle(rng);
        agents[i].speed = distSpeed(rng);
    }

    while (!engine.shouldClose()) {

        // Step A: Diffuse (Blur) and Decay the Environment
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                float sum = 0.0f;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        int nx = x + dx;
                        int ny = y + dy;
                        if (nx >= 0 && nx < WIDTH && ny >= 0 && ny < HEIGHT) {
                            sum += readGrid[ny * WIDTH + nx];
                        }
                    }
                }
                float averageBlur = sum / 9.0f;
                float decayFactor = 0.99f;
                writeGrid[y * WIDTH + x] = averageBlur * decayFactor;
            }
        }

        // Step B: Update Agents
        for (int i = 0; i < NUM_AGENTS; ++i) {
            agents[i].senseAndSteer(readGrid, rng);

            agents[i].x += std::cos(agents[i].angle) * agents[i].speed;
            agents[i].y += std::sin(agents[i].angle) * agents[i].speed;

            // Boundary bounce safety net
            if (agents[i].x < 0) { agents[i].x = 0; agents[i].angle = PI - agents[i].angle; }
            if (agents[i].x >= WIDTH) { agents[i].x = WIDTH - 1; agents[i].angle = PI - agents[i].angle; }
            if (agents[i].y < 0) { agents[i].y = 0; agents[i].angle = -agents[i].angle; }
            if (agents[i].y >= HEIGHT) { agents[i].y = HEIGHT - 1; agents[i].angle = -agents[i].angle; }

            setTrail(writeGrid, static_cast<int>(agents[i].x), static_cast<int>(agents[i].y), 1.0f);
        }

        // Step C: Render
        engine.renderFrame(writeGrid);

        // Step D: Swap buffers
        float* temp = readGrid;
        readGrid = writeGrid;
        writeGrid = temp;
    }

    delete[] readGrid;
    delete[] writeGrid;
    delete[] agents;
    engine.shutdown();
    return 0;
}
