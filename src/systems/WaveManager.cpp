#include "WaveManager.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>

namespace {
const std::array<Element, 4> kElementOrder = {
    Element::Grass, Element::Fire, Element::Water, Element::Electric
};
}

WaveManager::WaveManager() {
    const auto seed = static_cast<unsigned int>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count()
    );
    rng.seed(seed);
}

void WaveManager::update(float dt, std::vector<Enemy>& enemies, const std::vector<Vec2>& route) {
    for (SpawnQueue& queue : spawnQueues) {
        queue.spawnTimer -= dt;
        if (queue.spawnTimer <= 0.0f && queue.spawned < queue.enemiesToSpawn) {
            enemies.push_back(createEnemy(queue, route));
            queue.spawned += 1;
            queue.spawnTimer = queue.spawnInterval;
        }
    }

    spawnQueues.erase(
        std::remove_if(
            spawnQueues.begin(),
            spawnQueues.end(),
            [](const SpawnQueue& queue) {
                return queue.spawned >= queue.enemiesToSpawn;
            }
        ),
        spawnQueues.end()
    );

    if (!spawnQueues.empty()) {
        return;
    }

    if (wave < totalWaves || isEndlessMode) {
        if (hasLiveEnemies(enemies)) {
            return;
        }

        nextWaveDelay -= dt;
        if (nextWaveDelay <= 0.0f) {
            startNextWave();
        }
    }
}

bool WaveManager::startNextWave() {
    if (!isEndlessMode && wave >= maxWaves()) {
        return false;
    }

    wave += 1;
    spawnQueues.push_back(makeSpawnQueue(wave));
    nextWaveDelay = isBossWave(wave) ? 7.0f : 5.0f;
    return true;
}

Enemy WaveManager::createEnemy(const SpawnQueue& queue, const std::vector<Vec2>& route) const {
    const bool bossSpawn = isBossWave(queue.waveNumber) && queue.spawned == queue.enemiesToSpawn - 1;
    const Element element = bossSpawn ?
        queue.bossElement :
        kElementOrder[(queue.waveNumber + queue.spawned) % kElementOrder.size()];
    return Enemy(element, queue.waveNumber, route, bossSpawn, difficulty, isEndlessMode);
}

WaveManager::SpawnQueue WaveManager::makeSpawnQueue(int waveNumber) {
    SpawnQueue queue{};
    queue.waveNumber = waveNumber;
    queue.enemiesToSpawn = enemyCountForWave(waveNumber);
    queue.spawnInterval = spawnIntervalForWave(waveNumber);

    if (isBossWave(waveNumber)) {
        std::uniform_int_distribution<int> pickElement(0, static_cast<int>(kElementOrder.size()) - 1);
        queue.bossElement = kElementOrder[static_cast<size_t>(pickElement(rng))];
    }

    return queue;
}

int WaveManager::enemyCountForWave(int waveNumber) const {
    if (tutorialMode) {
        return 2 + waveNumber * 2;
    }

    int count = isBossWave(waveNumber) ? 5 + waveNumber + 1 : 6 + waveNumber * 2;
    if (isEndlessMode && waveNumber > totalWaves) {
        count = 6 + waveNumber * 2;
    }
    if (difficulty == Difficulty::Easy) {
        count = std::max(1, count - (isBossWave(waveNumber) ? 2 : 1));
    } else if (difficulty == Difficulty::Hard) {
        count += isBossWave(waveNumber) ? 2 : 1;
    }
    return count;
}

float WaveManager::spawnIntervalForWave(int waveNumber) const {
    if (tutorialMode) {
        return std::max(0.72f, 1.15f - static_cast<float>(waveNumber) * 0.08f);
    }

    float interval = 0.0f;
    if (isEndlessMode && waveNumber > totalWaves) {
        interval = 0.82f * std::pow(0.95f, static_cast<float>(waveNumber));
        if (difficulty == Difficulty::Easy) {
            interval += 0.08f;
        } else if (difficulty == Difficulty::Hard) {
            interval -= 0.05f;
        }
        return std::max(0.2f, interval);
    }
    interval = 0.82f - static_cast<float>(waveNumber) * 0.035f;
    if (difficulty == Difficulty::Easy) {
        interval += 0.08f;
    } else if (difficulty == Difficulty::Hard) {
        interval -= 0.05f;
    }
    return std::max(0.38f, interval);
}

WaveManager::WavePreview WaveManager::previewNextWave() const {
    WavePreview preview{};
    preview.waveNumber = nextWaveNumber();
    if (isEndlessMode && wave >= totalWaves) {
        preview.waveNumber = wave + 1;
    }
    preview.bossWave = isBossWave(preview.waveNumber);
    preview.enemyCount = enemyCountForWave(preview.waveNumber);
    preview.spawnInterval = spawnIntervalForWave(preview.waveNumber);
    preview.primaryElement = kElementOrder[static_cast<size_t>(preview.waveNumber % static_cast<int>(kElementOrder.size()))];
    preview.secondaryElement = kElementOrder[static_cast<size_t>((preview.waveNumber + 1) % static_cast<int>(kElementOrder.size()))];
    return preview;
}

bool WaveManager::isBossWave(int waveNumber) const {
    if (tutorialMode) {
        return false;
    }
    if (isEndlessMode) {
        return waveNumber > 0 && waveNumber % 5 == 0;
    }
    return waveNumber > 0 && (waveNumber == totalWaves || waveNumber % 5 == 0);
}

bool WaveManager::hasLiveEnemies(const std::vector<Enemy>& enemies) const {
    return std::any_of(
        enemies.begin(),
        enemies.end(),
        [](const Enemy& enemy) {
            return enemy.isAlive();
        }
    );
}
