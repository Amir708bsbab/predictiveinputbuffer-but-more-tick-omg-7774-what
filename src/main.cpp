#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/cocos/base_nodes/CCNode.h>
#include <Geode/cocos/label_nodes/CCLabelBMFont.h>
#include <Geode/utils/string.hpp>
#include <fmt/format.h>

#ifdef GEODE_IS_WINDOWS
#include <windows.h>
#endif

using namespace geode::prelude;

// ============================================================================
//  USER SETTINGS
// ============================================================================

// True Wave Spam Guard: only bypasses the buffer if you do at least
// SPAM_STREAK_REQUIRED consecutive inputs faster than SPAM_INTERVAL_TICKS apart.
constexpr int SPAM_INTERVAL_TICKS = 8;
constexpr int SPAM_STREAK_REQUIRED = 3;

// Frame-based buffer settings (1-24 frames, 0 = off)
constexpr int MAX_BUFFER_FRAMES = 24;
constexpr int MIN_BUFFER_FRAMES = 1;

// ============================================================================

class TrajectoryBufferSim {
private:
    PlayerObject* m_simPlayer1 = nullptr;
    PlayerObject* m_simPlayer2 = nullptr;

    bool m_simulating = false;
    bool m_firingBuffered = false;
    bool m_simulationDead = false;

    bool m_physicalHolding = false;
    bool m_gameHolding = false;

    // Buffer State - FRAME BASED (1-24 frames, 0 = off)
    bool m_enabled = true;
    int  m_maxFramesNormal = 2;
    int  m_maxFramesWave = 2;

    int  m_waitFrames = -1;
    bool m_bufferedPush = true;
    bool m_queuedOpposite = false;
    float m_frameDt = 0.25f;

    int  m_ticksSinceLastInput = 999;
    int  m_rapidInputStreak = 0;

public:
    void init() {
        auto mod = Mod::get();
        
        std::string normalStr = mod->getSettingValue<std::string>("buffer-frames-normal");
        std::string waveStr = mod->getSettingValue<std::string>("buffer-frames-wave");
        
        m_maxFramesNormal = parseFrameSetting(normalStr);
        m_maxFramesWave = parseFrameSetting(waveStr);
        
        m_enabled = (m_maxFramesNormal > 0 || m_maxFramesWave > 0);
        
        printf("[InputBuffer] Initialized - Normal: %d frames, Wave: %d frames\n", 
               m_maxFramesNormal, m_maxFramesWave);
    }

    int parseFrameSetting(std::string const& value) {
        try {
            int frames = std::stoi(value);
            if (frames == 0) return 0;
            return std::clamp(frames, MIN_BUFFER_FRAMES, MAX_BUFFER_FRAMES);
        } catch (...) {
            return 2;
        }
    }

    void resetInput() {
        m_waitFrames = -1;
        m_queuedOpposite = false;
        m_physicalHolding = false;
        m_gameHolding = false;
        m_rapidInputStreak = 0;
        m_ticksSinceLastInput = 999;
    }

    void quit() {
        if (m_simPlayer1) {
            m_simPlayer1->release();
            m_simPlayer1 = nullptr;
        }
        if (m_simPlayer2) {
            m_simPlayer2->release();
            m_simPlayer2 = nullptr;
        }
    }

    void updateSettings() {
        auto mod = Mod::get();
        
        std::string normalStr = mod->getSettingValue<std::string>("buffer-frames-normal");
        std::string waveStr = mod->getSettingValue<std::string>("buffer-frames-wave");
        
        m_maxFramesNormal = parseFrameSetting(normalStr);
        m_maxFramesWave = parseFrameSetting(waveStr);
        
        m_enabled = (m_maxFramesNormal > 0 || m_maxFramesWave > 0);
        
        printf("[InputBuffer] Settings updated - Normal: %d frames, Wave: %d frames\n", 
               m_maxFramesNormal, m_maxFramesWave);
    }

    bool isSimulating() const { return m_simulating; }
    bool isFiringBuffered() const { return m_firingBuffered; }

    bool checkSimulationDeath(PlayerObject* player) {
        if (!player || !player->m_isDead) return false;
        m_simulationDead = true;
        return true;
    }

    void setFrameDelta(float dt) {
        m_frameDt = dt;
    }

    int getSurvivalTicks(PlayLayer* pl, PlayerObject* realP1, PlayerObject* realP2, bool isDual, int delayFrames, bool actionPush, int maxTicks) {
        if (!m_simPlayer1) {
            m_simPlayer1 = PlayerObject::create(1, 1, pl, pl, false);
            m_simPlayer1->retain();
        }
        if (isDual && !m_simPlayer2) {
            m_simPlayer2 = PlayerObject::create(1, 1, pl, pl, false);
            m_simPlayer2->retain();
        }

        m_simPlayer1->copyAttributesFrom(realP1);
        if (isDual && m_simPlayer2) {
            m_simPlayer2->copyAttributesFrom(realP2);
        }

        m_simPlayer1->m_isHoldingDown = actionPush;
        if (isDual && m_simPlayer2) {
            m_simPlayer2->m_isHoldingDown = actionPush;
        }

        m_simulationDead = false;
        m_simulating = true;

        int survivedTicks = 0;
        for (int i = 0; i < maxTicks; i++) {
            if (m_simulationDead) break;
            
            m_simPlayer1->update(m_frameDt);
            if (isDual && m_simPlayer2) {
                m_simPlayer2->update(m_frameDt);
            }
            
            if (checkSimulationDeath(m_simPlayer1)) break;
            if (isDual && m_simPlayer2 && checkSimulationDeath(m_simPlayer2)) break;
            
            survivedTicks++;
        }

        m_simulating = false;
        return survivedTicks;
    }

    bool interceptInput(GJBaseGameLayer* layer, bool push, bool isPlayer1) {
        PlayLayer* pl = PlayLayer::get();
        if (!pl) return true;

        bool isDual = pl->m_gameState.m_isDualMode && pl->m_player2 != nullptr;
        bool isTwoPlayerControl = pl->m_level && pl->m_level->m_twoPlayerMode;

        if (!isPlayer1) {
            if (isDual && !isTwoPlayerControl && (m_waitFrames >= 0 || m_waitFrames == -2)) {
                return false;
            }
            return true;
        }

        PlayerObject* p1 = layer->m_player1;
        PlayerObject* p2 = isDual ? pl->m_player2 : nullptr;
        if (!p1 || p1->m_isDead || (p2 && p2->m_isDead)) return true;

        m_physicalHolding = push;
        if (!m_enabled) {
            m_gameHolding = push;
            return true;
        }

        if (p1->m_isShip || (isDual && p2 && p2->m_isShip)) {
            m_waitFrames = -1;
            m_queuedOpposite = false;
            m_gameHolding = push;
            return true;
        }

        if (m_waitFrames >= 0) {
            if (push != m_bufferedPush) {
                m_queuedOpposite = true;
            } else {
                m_queuedOpposite = false;
            }
            m_ticksSinceLastInput = 0;
            return false;
        }

        if (m_waitFrames == -2) {
            m_waitFrames = -1;
            m_queuedOpposite = false;
            if (m_gameHolding != !m_bufferedPush) {
                m_SimFireButton(pl, !m_bufferedPush);
            }
        }

        bool isWave = p1->m_isDart || (isDual && p2 && p2->m_isDart);
        bool isMiniWave = (p1->m_isDart && p1->m_vehicleSize < 1.0f) ||
                          (isDual && p2 && p2->m_isDart && p2->m_vehicleSize < 1.0f);

        if (m_ticksSinceLastInput < SPAM_INTERVAL_TICKS) {
            m_rapidInputStreak++;
        } else {
            m_rapidInputStreak = 0;
        }
        m_ticksSinceLastInput = 0;

        if (isWave && m_rapidInputStreak >= SPAM_STREAK_REQUIRED) {
            m_gameHolding = push;
            return true;
        }

        bool releaseAffectsPhysics = p1->m_isDart || p1->m_isRobot ||
                                     (isDual && p2 && (p2->m_isDart || p2->m_isRobot));
        if (!push && !releaseAffectsPhysics) {
            m_gameHolding = false;
            return true;
        }

        m_queuedOpposite = false;
        const char* act = push ? "PRESS" : "RELEASE";

        int targetHorizon = isMiniWave ? 50 : (isWave ? 65 : 160);
        int maxDelayFrames = isWave ? m_maxFramesWave : m_maxFramesNormal;

        int ticksFrame0 = getSurvivalTicks(pl, p1, p2, isDual, 0, push, targetHorizon);
        if (ticksFrame0 >= targetHorizon) {
            m_gameHolding = push;
            return true;
        }

        int bestDelay = 0;
        int bestTicks = ticksFrame0;

        for (int delay = 1; delay <= maxDelayFrames; delay++) {
            int ticks = getSurvivalTicks(pl, p1, p2, isDual, delay, push, targetHorizon);

            if (isWave) {
                int minClearedGain = (delay * 2) + 10;
                if (ticks >= targetHorizon && (ticks - ticksFrame0) >= (delay * 2) + 6) {
                    bestDelay = delay;
                    bestTicks = ticks;
                    break;
                }
                if (ticks >= ticksFrame0 + minClearedGain && ticks > bestTicks + 2) {
                    bestDelay = delay;
                    bestTicks = ticks;
                    if (ticks >= targetHorizon) break;
                }
            } else {
                if (ticks >= targetHorizon) {
                    bestDelay = delay;
                    bestTicks = ticks;
                    break;
                }
                if (ticks > bestTicks + 12) {
                    bestDelay = delay;
                    bestTicks = ticks;
                }
            }
        }

        if (bestDelay > 0) {
            printf("[InputBuffer] *** SAVED +%d FRAMES (%.2f ms @ 60fps) %s! (Frame0: %d -> Delayed: %d) [Limit: %d frames] ***\n",
                bestDelay, bestDelay * 16.67f, act, ticksFrame0, bestTicks, maxDelayFrames);
            if (pl->m_uiLayer) {
                constexpr auto DebugLabelID = "predictive-input-buffer/debug-label"_spr;
                auto node = pl->m_uiLayer->getChildByID(DebugLabelID);
                if (node && node->isVisible()) {
                    auto label = static_cast<CCLabelBMFont*>(node);
                    auto message = fmt::format("Input Buffer Debug\nSAVED +{} frames | {}\nSurvival: {} -> {} ticks | Limit: {} frames",
                        bestDelay, act, ticksFrame0, bestTicks, maxDelayFrames);
                    label->setString(message.c_str());
                }
            }
            m_bufferedPush = push;
            m_waitFrames = bestDelay;
            return false;
        }

        m_gameHolding = push;
        return true;
    }

    void onPlayerUpdate(PlayerObject* player) {
        PlayLayer* pl = PlayLayer::get();
        if (!pl || player != pl->m_player1) return;

#ifdef GEODE_IS_WINDOWS
        if (GetAsyncKeyState(VK_F6) & 1) {
            m_enabled = !m_enabled;
            printf("[InputBuffer] Toggled %s\n", m_enabled ? "ON" : "OFF");
        }
#endif

        if (!m_enabled || player->m_isDead ||
            (pl->m_gameState.m_isDualMode && pl->m_player2 && pl->m_player2->m_isDead)) return;

        if (m_ticksSinceLastInput < 999) {
            m_ticksSinceLastInput++;
        }

        if (player->m_isShip || (pl->m_gameState.m_isDualMode && pl->m_player2 && pl->m_player2->m_isShip)) {
            m_waitFrames = -1;
            m_queuedOpposite = false;
            if (m_gameHolding != m_physicalHolding) {
                m_SimFireButton(pl, m_physicalHolding);
            }
            return;
        }

        if (m_waitFrames == 0) {
            m_SimFireButton(pl, m_bufferedPush);
            if (m_queuedOpposite) {
                m_waitFrames = -2;
                m_queuedOpposite = false;
            } else {
                m_waitFrames = -1;
            }
        } else if (m_waitFrames > 0) {
            m_waitFrames--;
        } else if (m_waitFrames == -2) {
            m_SimFireButton(pl, !m_bufferedPush);
            m_queuedOpposite = false;
            m_waitFrames = -1;
        } else if (m_waitFrames == -1) {
            if (m_gameHolding != m_physicalHolding) {
                m_SimFireButton(pl, m_physicalHolding);
            }
        }
    }

    void m_SimFireButton(PlayLayer* pl, bool push) {
        m_firingBuffered = true;
        m_gameHolding = push;
        pl->handleButton(push, 1, true);
        if (pl->m_gameState.m_isDualMode && (!pl->m_level || !pl->m_level->m_twoPlayerMode)) {
            pl->handleButton(push, 1, false);
        }
        m_firingBuffered = false;
    }
};

static TrajectoryBufferSim s_sim;

struct $modify(MyPlayLayer, PlayLayer) {
    struct Fields {
        TrajectoryBufferSim* sim = &s_sim;
    };

    void handleButton(bool down, int btn, bool isPlayer1) {
        if (fields()->sim->interceptInput(this, down, isPlayer1)) {
            PlayLayer::handleButton(down, btn, isPlayer1);
        }
    }

    void update(float dt) {
        PlayLayer::update(dt);
        fields()->sim->setFrameDelta(dt);
    }
};

$modify(MyPlayerObject, PlayerObject) {
    struct Fields {
        TrajectoryBufferSim* sim = &s_sim;
    };

    void update(float dt) {
        PlayerObject::update(dt);
        fields()->sim->onPlayerUpdate(this);
    }
};

$execute {
    new EventListener<Mod::LoadEvent>([](auto*) {
        s_sim.init();
    });

    new EventListener<Mod::UnloadEvent>([](auto*) {
        s_sim.quit();
    });

    new EventListener<SettingChangedEvent>([](SettingChangedEvent* event) {
        if (event->getKey() == "buffer-frames-normal" || 
            event->getKey() == "buffer-frames-wave") {
            s_sim.updateSettings();
        }
    });
}
