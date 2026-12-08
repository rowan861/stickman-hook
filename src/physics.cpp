#include "physics.hpp"
#include "save.hpp"
#include <algorithm>
#include <cmath>

namespace sh {

float GameWorld::rand01() {
    rng_ = rng_ * 1664525u + 1013904223u;
    return static_cast<float>(rng_ >> 8) / 16777216.0f;
}

void GameWorld::resetPlayerAtSpawn() {
    player_ = Player{};
    player_.pos = level_.spawnPos;
    player_.vel = {0.0f, 0.0f};
    player_.radius = PLAYER_RADIUS;
    player_.morph = 0.0f;
    player_.squashX = 1.0f;
    player_.squashY = 1.0f;
    player_.targetHookIndex = findBestHook();

    camera_.pos = {level_.spawnPos.x + 170.0f, 20.0f};
    camera_.zoom = 0.90f;
    camera_.shake = 0.0f;

    particles_.clear();
    accumulator_ = 0.0f;
    levelTime_ = 0.0f;
    trailTimer_ = 0.0f;
    slowMoTimer_ = 0.0f;
    timeScale_ = 1.0f;
    resultCooldown_ = 0.0f;
    unlockedSkinId_ = -1;
    inputDesired_ = false;
}

void GameWorld::startLevel(int levelNumber) {
    level_ = buildLevel(levelNumber);
    simTime_ = 0.0f;
    resetPlayerAtSpawn();
    screen_ = UiScreen::Playing;
}

void GameWorld::startEndless(uint32_t seed) {
    level_ = LevelDef{};
    level_.number = 0;
    level_.name = "Endless";
    level_.themeIndex = static_cast<int>(seed % 6u);
    level_.spawnPos = {0.0f, 150.0f};
    level_.finishX = 1e9f;
    level_.deathY = 630.0f;
    level_.isEndless = true;

    const ThemePalette& pal = getPalette(level_.themeIndex);
    BouncyPad starter;
    starter.pos = {20.0f, 278.0f};
    starter.halfW = 108.0f;
    starter.halfH = 14.0f;
    starter.angle = 0.0f;
    starter.color = pal.padPrimary;
    starter.bounceBoost = 1.02f;
    level_.pads.push_back(starter);

    endlessGen_.reset(seed);
    endlessGen_.update(level_, 0.0f);

    simTime_ = 0.0f;
    resetPlayerAtSpawn();
    screen_ = UiScreen::Playing;
}

void GameWorld::startTitleDemo() {
    level_ = buildTitleDemoLevel();
    simTime_ = 0.0f;
    resetPlayerAtSpawn();
    screen_ = UiScreen::Title;
}

int GameWorld::endlessMeters() const {
    return std::max(0, static_cast<int>((player_.pos.x - level_.spawnPos.x) / 35.0f));
}

float GameWorld::progress01() const {
    if (level_.isEndless) return 0.0f;
    float denom = std::max(1.0f, level_.finishX - level_.spawnPos.x);
    return std::clamp((player_.pos.x - level_.spawnPos.x) / denom, 0.0f, 1.0f);
}

int GameWorld::findBestHook() const {
    int bestAhead = -1;
    float bestAheadScore = 1e9f;
    int bestFallback = -1;
    float bestFallbackDist = 1e9f;

    const float rangeSq = MAX_HOOK_RANGE * MAX_HOOK_RANGE;
    for (int i = 0; i < static_cast<int>(level_.hooks.size()); ++i) {
        const Vec2& hp = level_.hooks[i].pos;
        float dx = hp.x - player_.pos.x;
        float dy = hp.y - player_.pos.y;
        float dSq = dx * dx + dy * dy;
        if (dSq > rangeSq) continue;

        float dist = std::sqrt(dSq);
        if (dist < bestFallbackDist) {
            bestFallbackDist = dist;
            bestFallback = i;
        }

        if (dx >= -65.0f) {
            float score = dist
                - (dx > 0.0f ? 180.0f : 0.0f)
                - (dy < 40.0f ? 60.0f : 0.0f)
                + std::abs(dx - 160.0f) * 0.25f;
            if (score < bestAheadScore) {
                bestAheadScore = score;
                bestAhead = i;
            }
        }
    }

    return (bestAhead != -1) ? bestAhead : bestFallback;
}

void GameWorld::attachToHook(int idx, AudioEngine* audio) {
    if (idx < 0 || idx >= static_cast<int>(level_.hooks.size())) return;
    player_.hooked = true;
    player_.hookIndex = idx;
    player_.hasEverHooked = true;

    Vec2 r = player_.pos - level_.hooks[idx].pos;
    float dist = r.len();
    player_.ropeLen = std::clamp(dist, MIN_ROPE_LEN, MAX_HOOK_RANGE);

    level_.hooks[idx].grabPulse = 1.0f;
    const ThemePalette& pal = getPalette(level_.themeIndex);
    spawnRing(level_.hooks[idx].pos, pal.hookActive, 58.0f);
    spawnBurst(level_.hooks[idx].pos, pal.hookActive, 8, 90.0f, 220.0f);

    if (audio) audio->playHookAttach();
}

void GameWorld::releaseHook(AudioEngine* audio) {
    if (!player_.hooked) return;
    player_.hooked = false;
    player_.hookIndex = -1;

    // Authentic Stickman Hook crisp release pop when launching forward & upward
    if (player_.vel.x > 170.0f && player_.vel.y < -60.0f) {
        player_.vel *= 1.07f;
        float spd = player_.vel.len();
        if (spd > 1280.0f) {
            player_.vel *= (1280.0f / spd);
        }
        spawnBurst(player_.pos, Color::fromHex(0xFFFFFF, 0.9f), 7, 60.0f, 180.0f);
    }

    player_.ballOmega = std::clamp(player_.vel.x * 0.024f, -22.0f, 22.0f);
    if (audio) audio->playHookRelease(player_.vel.len());
}

void GameWorld::setInputHeld(bool held, AudioEngine* audio) {
    inputDesired_ = held;
    if (screen_ != UiScreen::Playing) return;

    if (held) {
        if (!player_.hooked) {
            int idx = findBestHook();
            if (idx != -1) {
                attachToHook(idx, audio);
            }
        }
    } else {
        if (player_.hooked) {
            releaseHook(audio);
        }
    }
}

void GameWorld::updateMovingHooks() {
    for (auto& h : level_.hooks) {
        if (h.moving) {
            float offset = std::sin(simTime_ * h.moveSpeed + h.movePhase) * h.moveAmp;
            h.pos = h.basePos + h.moveAxis * offset;
        } else {
            h.pos = h.basePos;
        }
    }
}

void GameWorld::updateCollisions(AudioEngine* audio) {
    for (auto& pad : level_.pads) {
        float c = std::cos(pad.angle);
        float s = std::sin(pad.angle);

        // World delta from pad center to player
        Vec2 d = player_.pos - pad.pos;
        // Transform into pad local frame (rotate by -pad.angle)
        Vec2 local{
            d.x * c + d.y * s,
            -d.x * s + d.y * c
        };
        Vec2 velLocal{
            player_.vel.x * c + player_.vel.y * s,
            -player_.vel.x * s + player_.vel.y * c
        };

        // One-way top-surface trampoline: allow swinging cleanly up from underneath,
        // and never ricochet backwards off the thin side caps.
        if (velLocal.y < -40.0f) continue;
        if (std::abs(local.x) > pad.halfW + player_.radius * 0.55f) continue;
        if (local.y < -(pad.halfH + player_.radius) || local.y > pad.halfH * 0.65f) continue;

        // Top surface outward normal in world space = rotate((0, -1), pad.angle) = (sin, -cos)
        Vec2 normalWorld{s, -c};

        // Push player cleanly above top face
        float topY = -(pad.halfH + player_.radius + 0.5f);
        float pushUp = topY - local.y;
        if (pushUp < 0.0f) {
            player_.pos += normalWorld * (-pushUp);
        }

        // Reflect inward downward velocity relative to pad top face
        float vn = player_.vel.dot(normalWorld);
        if (vn < 0.0f) {
            player_.vel -= normalWorld * vn;
        }

        float targetBounceSpeed = std::clamp(880.0f * pad.bounceBoost, 760.0f, 1160.0f);
        float outSpeed = player_.vel.dot(normalWorld);
        if (outSpeed < targetBounceSpeed) {
            player_.vel += normalWorld * (targetBounceSpeed - outSpeed);
        }

        // Gentle forward assist on nearly-flat pads if player has almost zero horizontal momentum
        if (std::abs(pad.angle) < 0.12f && player_.vel.x < 40.0f && player_.pos.x > 60.0f) {
            player_.vel.x = std::max(player_.vel.x, 180.0f);
        }

        pad.bounceAnim = 1.0f;
        player_.squashX = 1.32f;
        player_.squashY = 0.72f;
        player_.ballOmega = std::clamp(player_.vel.x * 0.020f, -16.0f, 16.0f);
        camera_.shake = std::max(camera_.shake, 3.5f);

        spawnBurst(player_.pos - normalWorld * player_.radius, pad.color, 10, 100.0f, 260.0f);
        if (audio) audio->playBounce(pad.bounceBoost);
    }
}

void GameWorld::spawnBurst(Vec2 pos, Color col, int count, float minSpd, float maxSpd) {
    for (int i = 0; i < count; ++i) {
        float ang = rand01() * 2.0f * PI;
        float spd = minSpd + (maxSpd - minSpd) * rand01();
        Particle p;
        p.pos = pos;
        p.vel = {std::cos(ang) * spd, std::sin(ang) * spd};
        p.size = 4.0f + rand01() * 4.5f;
        p.maxLife = 0.28f + rand01() * 0.25f;
        p.life = p.maxLife;
        p.color = col;
        particles_.push_back(p);
    }
}

void GameWorld::spawnConfettiBurst(Vec2 pos, int count) {
    static const Color colors[] = {
        Color::fromHex(0xFF4757),
        Color::fromHex(0x2ED573),
        Color::fromHex(0x1E90FF),
        Color::fromHex(0xFFA502),
        Color::fromHex(0xFF6B81),
        Color::fromHex(0xA55EEA)
    };
    for (int i = 0; i < count; ++i) {
        float ang = -PI * 0.85f + rand01() * (PI * 0.70f);
        float spd = 280.0f + rand01() * 640.0f;
        Particle p;
        p.pos = pos + Vec2{rand01() * 40.0f - 20.0f, rand01() * 140.0f - 70.0f};
        p.vel = {std::cos(ang) * spd + 140.0f, std::sin(ang) * spd - 120.0f};
        p.size = 7.0f + rand01() * 6.0f;
        p.maxLife = 1.4f + rand01() * 1.1f;
        p.life = p.maxLife;
        p.color = colors[i % 6];
        p.rot = rand01() * 6.28f;
        p.vrot = (rand01() - 0.5f) * 14.0f;
        p.isConfetti = true;
        particles_.push_back(p);
    }
}

void GameWorld::spawnRing(Vec2 pos, Color col, float maxSize) {
    Particle p;
    p.pos = pos;
    p.size = maxSize;
    p.maxLife = 0.28f;
    p.life = p.maxLife;
    p.color = col;
    p.isRing = true;
    particles_.push_back(p);
}

void GameWorld::updateParticles(float dt) {
    for (auto& p : particles_) {
        p.life -= dt;
        if (p.isRing) continue;
        if (p.isConfetti) {
            p.vel.y += 460.0f * dt;
            p.vel.x *= (1.0f - 1.2f * dt);
            p.rot += p.vrot * dt;
        } else {
            p.vel *= (1.0f - 3.5f * dt);
        }
        p.pos += p.vel * dt;
    }
    particles_.erase(
        std::remove_if(particles_.begin(), particles_.end(), [](const Particle& p) {
            return p.life <= 0.0f;
        }),
        particles_.end()
    );
}

void GameWorld::updateCamera(float dt) {
    float lookAhead = std::clamp(player_.vel.x * 0.28f, 95.0f, 340.0f);
    float targetX = player_.pos.x + lookAhead;
    float targetY = std::clamp(player_.pos.y * 0.45f - 10.0f, -150.0f, 110.0f);

    float speed = player_.vel.len();
    float targetZoom = std::clamp(0.95f - (speed - 350.0f) * 0.00024f, 0.72f, 0.96f);

    float lerpPos = 1.0f - std::exp(-7.5f * dt);
    float lerpZoom = 1.0f - std::exp(-3.2f * dt);

    camera_.pos.x += (targetX - camera_.pos.x) * lerpPos;
    camera_.pos.y += (targetY - camera_.pos.y) * lerpPos;
    camera_.zoom += (targetZoom - camera_.zoom) * lerpZoom;
    camera_.shake = std::max(0.0f, camera_.shake - 18.0f * dt);
}

void GameWorld::updateTitleAi(AudioEngine* /*audio*/) {
    // Seamless AI demo on Title screen
    if (player_.pos.y > level_.deathY - 40.0f || player_.pos.x > 12500.0f) {
        startTitleDemo();
        return;
    }

    if (!player_.hooked) {
        int best = findBestHook();
        if (best != -1) {
            const Vec2& hp = level_.hooks[best].pos;
            float dx = hp.x - player_.pos.x;
            if (dx > 20.0f && dx < 320.0f && player_.vel.y > -120.0f) {
                attachToHook(best, nullptr);
            }
        }
    } else {
        const Vec2& hp = level_.hooks[player_.hookIndex].pos;
        Vec2 r = player_.pos - hp;
        // Release when past bottom-right of swing arc with strong upward/forward velocity
        if (r.x > 55.0f && player_.vel.y < -160.0f && player_.vel.x > 340.0f) {
            releaseHook(nullptr);
        }
    }
}

void GameWorld::stepFixed(float dt, AudioEngine* audio, SaveData* save) {
    simTime_ += dt;

    if (resultCooldown_ > 0.0f) {
        resultCooldown_ = std::max(0.0f, resultCooldown_ - dt);
    }

    updateMovingHooks();

    for (auto& h : level_.hooks) {
        h.grabPulse = std::max(0.0f, h.grabPulse - 3.6f * dt);
    }
    for (auto& pad : level_.pads) {
        pad.bounceAnim = std::max(0.0f, pad.bounceAnim - 5.5f * dt);
    }

    if (screen_ == UiScreen::Title) {
        updateTitleAi(audio);
    }

    if (screen_ == UiScreen::Playing || screen_ == UiScreen::Title || screen_ == UiScreen::LevelComplete) {
        if (screen_ == UiScreen::Playing) {
            levelTime_ += dt;
            if (level_.isEndless) {
                endlessGen_.update(level_, player_.pos.x);
            }
        }

        // If player is holding Space/Click in mid-air and enters range of a hook, attach immediately
        if (screen_ == UiScreen::Playing && inputDesired_ && !player_.hooked) {
            int idx = findBestHook();
            if (idx != -1) {
                attachToHook(idx, audio);
            }
        }

        // Integrate gravity
        player_.vel.y += GRAVITY * dt;

        // Tether constraint & forward swing pump
        if (player_.hooked && player_.hookIndex >= 0 && player_.hookIndex < static_cast<int>(level_.hooks.size())) {
            const Vec2& hp = level_.hooks[player_.hookIndex].pos;

            // Generous low-save reel-in if dangling near bottom
            if (player_.pos.y > level_.deathY - 130.0f && player_.ropeLen > 120.0f) {
                player_.ropeLen = std::max(120.0f, player_.ropeLen - 125.0f * dt);
            }

            Vec2 r = player_.pos - hp;
            float dist = r.len();
            if (dist > 1e-4f) {
                // Take up excess slack when grabbing while rising toward a distant hook
                if (player_.ropeLen > 185.0f && dist < player_.ropeLen) {
                    player_.ropeLen = std::max(185.0f, dist);
                }

                Vec2 rNorm = r / dist;
                // Forward unit tangent in screen coords (+x right, +y down): (r.y/d, -r.x/d)
                Vec2 tFwd{rNorm.y, -rNorm.x};

                float vTangential = player_.vel.dot(tFwd);
                if (rNorm.y > -0.25f && vTangential > -220.0f && vTangential < 1100.0f) {
                    player_.vel += tFwd * (680.0f * dt);
                }

                if (dist > player_.ropeLen) {
                    player_.pos = hp + rNorm * player_.ropeLen;
                    float vRad = player_.vel.dot(rNorm);
                    if (vRad > 0.0f) {
                        player_.vel -= rNorm * vRad;
                    }
                    player_.vel *= 0.9992f;
                }
            }
        }

        // Clamp max speed so physics never explodes
        float spd = player_.vel.len();
        if (spd > 1420.0f) {
            player_.vel *= (1420.0f / spd);
        }

        player_.pos += player_.vel * dt;
        updateCollisions(audio);

        // Character morphing & visual kinematics
        if (player_.hooked) {
            player_.morph = std::min(1.0f, player_.morph + 12.0f * dt);
            if (player_.hookIndex >= 0) {
                Vec2 r = player_.pos - level_.hooks[player_.hookIndex].pos;
                float targetAngle = std::atan2(r.y, r.x) - PI * 0.5f;
                player_.ballAngle = targetAngle;
            }
        } else {
            player_.morph = std::max(0.0f, player_.morph - 9.0f * dt);
            player_.ballAngle += player_.ballOmega * dt;
        }

        // Squash & stretch recovery
        player_.squashX += (1.0f - player_.squashX) * std::min(1.0f, 14.0f * dt);
        player_.squashY += (1.0f - player_.squashY) * std::min(1.0f, 14.0f * dt);
        player_.scarfPhase += (6.0f + player_.vel.len() * 0.012f) * dt;
        player_.legSwing += (std::clamp(player_.vel.x * 0.001f, -0.8f, 0.8f) - player_.legSwing) * std::min(1.0f, 10.0f * dt);

        // Update best hook indicator
        player_.targetHookIndex = findBestHook();

        // Motion trail points
        trailTimer_ += dt;
        if (trailTimer_ >= 0.012f) {
            trailTimer_ = 0.0f;
            player_.trail.push_back({player_.pos, 0.0f});
            if (player_.trail.size() > 36) {
                player_.trail.erase(player_.trail.begin());
            }
        }
        for (auto& tp : player_.trail) {
            tp.age += dt;
        }
        player_.trail.erase(
            std::remove_if(player_.trail.begin(), player_.trail.end(), [](const TrailPoint& t) {
                return t.age > 0.34f;
            }),
            player_.trail.end()
        );

        // Check win / fail during Playing
        if (screen_ == UiScreen::Playing) {
            if (!level_.isEndless && player_.pos.x >= level_.finishX) {
                if (player_.hooked) {
                    player_.hooked = false;
                    player_.hookIndex = -1;
                }
                screen_ = UiScreen::LevelComplete;
                slowMoTimer_ = 1.2f;
                timeScale_ = 0.25f;
                resultCooldown_ = 0.30f;
                spawnConfettiBurst(player_.pos, 90);
                if (audio) audio->playLevelWin();

                if (save) {
                    auto it = save->bestTimes.find(level_.number);
                    if (it == save->bestTimes.end() || levelTime_ < it->second) {
                        save->bestTimes[level_.number] = levelTime_;
                    }
                    int prevHigh = save->highestUnlocked;
                    if (level_.number >= save->highestUnlocked) {
                        save->highestUnlocked = level_.number + 1;
                    }
                    save->currentLevel = level_.number + 1;
                    // Check if a new built-in skin just unlocked
                    for (int s = 0; s < NUM_BUILTIN_SKINS; ++s) {
                        int req = getSkins()[s].unlockLevel;
                        if (req > prevHigh && req <= save->highestUnlocked) {
                            unlockedSkinId_ = s;
                            break;
                        }
                    }
                    writeSaveData(*save);
                }
            } else if (player_.pos.y > level_.deathY) {
                if (player_.hooked) {
                    player_.hooked = false;
                    player_.hookIndex = -1;
                }
                screen_ = UiScreen::Failed;
                resultCooldown_ = 0.30f;
                camera_.shake = 7.0f;
                Color failCol = save ? getActiveSkin(*save).bodyColor : getSkins()[0].bodyColor;
                spawnBurst(Vec2{player_.pos.x, level_.deathY - 12.0f}, failCol, 20, 140.0f, 380.0f);
                if (audio) audio->playFail();

                if (save && level_.isEndless) {
                    int meters = endlessMeters();
                    if (meters > save->endlessBestMeters) {
                        save->endlessBestMeters = meters;
                        writeSaveData(*save);
                    }
                }
            }
        }
    }

    updateParticles(dt);
    updateCamera(dt);
}

void GameWorld::stepFrame(float realDt, AudioEngine* audio, SaveData* save) {
    if (screen_ == UiScreen::Paused || screen_ == UiScreen::LevelSelect || screen_ == UiScreen::Skins) {
        return;
    }

    float clampedDt = std::min(realDt, 0.05f);

    if (screen_ == UiScreen::LevelComplete && slowMoTimer_ > 0.0f) {
        slowMoTimer_ -= clampedDt;
        if (slowMoTimer_ <= 0.0f) {
            timeScale_ = 1.0f;
        }
    } else {
        timeScale_ = 1.0f;
    }

    accumulator_ += clampedDt * timeScale_;
    int steps = 0;
    while (accumulator_ >= FIXED_DT && steps < 10) {
        stepFixed(FIXED_DT, audio, save);
        accumulator_ -= FIXED_DT;
        ++steps;
    }
}

} // namespace sh
