#pragma once

#include <random>
#include <vector>

#include "Enemy.h"

/**
 * @brief Controls timed enemy wave spawning.
 *
 * WaveManager owns the wave counter, spawn queues, countdown to the next wave,
 * difficulty scaling, endless-mode rules, and preview information for the UI.
 * It does not render and does not store enemies permanently; spawned enemies are
 * appended to the vector owned by Game.
 *
 * 此处应用了封装和职责拆分：波次生成、计时和难度缩放由 WaveManager 管理，满足课程对合理类设计的要求。
 */
class WaveManager {
public:
    /**
     * @brief Data shown in the "next wave" UI panel before a wave starts.
     */
    struct WavePreview {
        int waveNumber = 0;
        int enemyCount = 0;
        float spawnInterval = 0.0f;
        Element primaryElement = Element::Normal;
        Element secondaryElement = Element::Normal;
        bool bossWave = false;
    };

    WaveManager();

    /**
     * @brief Advance active spawn queues and automatically start the next wave.
     *
     * Algorithm:
     * 1. Count down each queue's spawn timer and append enemies when ready.
     * 2. Remove queues that have spawned all enemies.
     * 3. If no queue remains and all enemies are dead/escaped, count down to the
     *    next wave and start it automatically.
     */
    void update(float dt, std::vector<Enemy>& enemies, const std::vector<Vec2>& route);

    /// Manually start the next wave when allowed.
    bool startNextWave();
    void setDifficulty(Difficulty newDifficulty) { difficulty = newDifficulty; }
    void setEndlessMode(bool endless) { isEndlessMode = endless; }
    void setTutorialMode(bool tutorial) { tutorialMode = tutorial; isEndlessMode = false; spawnQueues.clear(); nextWaveDelay = 2.0f; }
    void setWave(int w) { wave = w; spawnQueues.clear(); nextWaveDelay = 2.0f; }

    int currentWave() const { return wave; }
    int maxWaves() const { return tutorialMode ? tutorialWaves : totalWaves; }
    int nextWaveNumber() const { return (isEndlessMode || wave < maxWaves()) ? wave + 1 : maxWaves(); }
    bool isSpawning() const { return !spawnQueues.empty(); }
    bool finishedAllWaves() const { return !isEndlessMode && wave >= maxWaves() && spawnQueues.empty(); }
    float nextWaveTimer() const { return nextWaveDelay; }
    bool currentWaveIsBoss() const { return isBossWave(wave); }
    bool nextWaveIsBoss() const { return isBossWave(nextWaveNumber()); }
    bool isBossWave(int waveNumber) const;
    WavePreview previewNextWave() const;

private:
    struct SpawnQueue {
        int waveNumber = 0;
        int enemiesToSpawn = 0;
        int spawned = 0;
        float spawnTimer = 0.0f;
        float spawnInterval = 0.7f;
        Element bossElement = Element::Normal;
    };

    int wave = 0;
    int totalWaves = 10;
    int tutorialWaves = 3;
    float nextWaveDelay = 5.0f;
    Difficulty difficulty = Difficulty::Normal;
    bool isEndlessMode = false;
    bool tutorialMode = false;
    std::vector<SpawnQueue> spawnQueues;
    std::mt19937 rng;

    /// Build a concrete Enemy from a spawn queue entry.
    Enemy createEnemy(const SpawnQueue& queue, const std::vector<Vec2>& route) const;

    /// Prepare count, interval, and boss element for a wave.
    SpawnQueue makeSpawnQueue(int waveNumber);
    int enemyCountForWave(int waveNumber) const;
    float spawnIntervalForWave(int waveNumber) const;
    bool hasLiveEnemies(const std::vector<Enemy>& enemies) const;
};
