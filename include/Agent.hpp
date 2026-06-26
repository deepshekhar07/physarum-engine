#pragma once
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <algorithm>

extern const int WIDTH;
extern const int HEIGHT;
extern const float PI;
extern const float REPULSION;

enum TerrainType : uint8_t {
    AIR = 0,
    OBSTACLE = 1,
    FOOD = 2,
    HOME = 3
};

bool validCoords(int x, int y)
{
    return (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT);
}

struct Agent
{
    float x, y;
    float angle;
    float speed;

    float turnAngle = PI / 10.0f;
    float sensorAngleOffset = PI / 3.0f;
    float sensorDistance = 20.0f;

    bool hasFood = false;

    float baseDeposit = 0.1f;
    float currentDeposit = 1.0f;
    float depositDecay = 0.99f;
    float pheromoneBoost = 100.0f;

    void senseAndSteer(const float* readGrid, const uint8_t* terrainGrid)
    {
        float sensorAngleLeft  = angle + sensorAngleOffset;
        float sensorAngleFwd   = angle;
        float sensorAngleRight = angle - sensorAngleOffset;

        int leftSensorX  = static_cast<int>(x + sensorDistance * cos(sensorAngleLeft));
        int leftSensorY  = static_cast<int>(y + sensorDistance * sin(sensorAngleLeft));
        int fwdSensorX   = static_cast<int>(x + sensorDistance * cos(sensorAngleFwd));
        int fwdSensorY   = static_cast<int>(y + sensorDistance * sin(sensorAngleFwd));
        int rightSensorX = static_cast<int>(x + sensorDistance * cos(sensorAngleRight));
        int rightSensorY = static_cast<int>(y + sensorDistance * sin(sensorAngleRight));

        auto getWeight = [&](int x, int y) -> float {
            if (!validCoords(x, y)) return REPULSION;
            int index = y * WIDTH + x;
            if (terrainGrid[index] == OBSTACLE) return REPULSION;
            if (!hasFood && terrainGrid[index] == FOOD) return 1000.0f;
            if (hasFood  && terrainGrid[index] == HOME) return 1000.0f;
            int sniffChannel = hasFood ? 0 : 1;
            return readGrid[index * 3 + sniffChannel];
        };

        float weightL = getWeight(leftSensorX,  leftSensorY);
        float weightF = getWeight(fwdSensorX,   fwdSensorY);
        float weightR = getWeight(rightSensorX, rightSensorY);

        if (weightF > weightL && weightF > weightR)
            angle += 0.0f;
        else if (weightF < weightL && weightF < weightR)
        {
            if (rand() % 2 == 0) angle += turnAngle;
            else                 angle -= turnAngle;
        }
        else if (weightL > weightR) angle += turnAngle;
        else if (weightR > weightL) angle -= turnAngle;
    }

    void deposit(float* writeGrid)
    {
        int gridX = static_cast<int>(x);
        int gridY = static_cast<int>(y);
        if (validCoords(gridX, gridY))
        {
            int depositChannel = hasFood ? 1 : 0;
            writeGrid[(gridY * WIDTH + gridX) * 3 + depositChannel] += currentDeposit;
        }
    }

    void detectState(uint8_t* terrainGrid)
    {
        int gridX = static_cast<int>(x);
        int gridY = static_cast<int>(y);
        if (!validCoords(gridX, gridY)) return;

        int terrain = terrainGrid[gridY * WIDTH + gridX];

        if (!hasFood && terrain == FOOD)
        {
            hasFood = true;
            angle += PI;
            currentDeposit = baseDeposit * pheromoneBoost;
        }
        else if (hasFood && terrain == HOME)
        {
            hasFood = false;
            angle += PI;
            currentDeposit = baseDeposit * pheromoneBoost;
        }
        else
        {
            currentDeposit = std::max(baseDeposit, currentDeposit * depositDecay);
        }
    }
};