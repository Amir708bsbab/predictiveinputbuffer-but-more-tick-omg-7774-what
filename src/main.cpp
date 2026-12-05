#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <vector>
#include <deque>
#include <unordered_map>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// Forward declarations
class TrajectoryBufferSim;

static TrajectoryBufferSim s_sim;

// ============================================================
// Simulated player state snapshot
// ============================================================
struct SimPlayerState {
    CCPoint position;
    float rotation = 0.f;
    bool isOnGround = false;
    bool isRobot = false;
    bool isSpider = false;
    bool isBall = false;
    bool isBird = false;
    bool isDart = false;
    bool isSwing = false;
    bool isUpsideDown = false;
    float gravityMod = 1.f;
    float yVelocity = 0.f;
    float groundYVelocity = 0.f;
    bool isGoingLeft = false;
    float scaleX = 1.f;
    float scaleY = 1.f;
};

// ============================================================
// Trajectory buffer simulation
// ============================================================
class TrajectoryBufferSim {
public:
    struct BufferedInput {
        int frame;
        bool down;
        int btn;
        bool isPlayer1;
    };

    std::deque<BufferedInput> inputQueue;
    std::deque<SimPlayerState> trajectory;
    int currentFrame = 0;
    float frameDelta = 1.f / 60.f;
    bool enabled = true;
    int bufferSize = 8; // default tick buffer size

    void setFrameDelta(float dt) {
        if (dt > 0.f) frameDelta = dt;
    }

    bool interceptInput(PlayLayer* pl, bool down, bool isPlayer1) {
        if (!enabled) return false;

        // Record the input
        BufferedInput input;
        input.frame = currentFrame;
        input.down = down;
        input.btn = 0; // simplified
        input.isPlayer1 = isPlayer1;
        inputQueue.push_back(input);

        // If we have buffered inputs ahead, consume one instead of applying immediately
        if ((int)inputQueue.size() > bufferSize) {
            // Let GD handle it normally (we're past the buffer window)
            return false;
        }

        // Within buffer: apply immediately but record for replay
        return false; // let original pass through
    }

    void onPlayerUpdate(PlayerObject* player) {
        if (!enabled || !player) return;

        SimPlayerState state;
        state.position = player->getPosition();
        state.rotation = player->getRotation();
        state.isOnGround = player->m_isOnGround;
        state.isRobot = player->m_isRobot;
        state.isSpider = player->m_isSpider;
        state.isBall = player->m_isBall;
        state.isBird = player->m_isBird;
        state.isDart = player->m_isDart;
        state.isSwing = player->m_isSwing;
        state.isUpsideDown = player->m_isUpsideDown;
        state.gravityMod = player->m_gravityMod;
        state.yVelocity = player->m_yVelocity;
        state.groundYVelocity = player->m_groundYVelocity;
        state.isGoingLeft = player->m_isGoingLeft;
        state.scaleX = player->m_scaleX;
        state.scaleY = player->m_scaleY;

        trajectory.push_back(state);

        // Trim trajectory to buffer size
        while ((int)trajectory.size() > bufferSize * 2) {
            trajectory.pop_front();
        }
    }

    void reset() {
        inputQueue.clear();
        trajectory.clear();
        currentFrame = 0;
    }
};

// ============================================================
// Global toggle
// ============================================================
static bool g_enabled = true;

// ============================================================
// PlayLayer modification
// ============================================================
class $modify(MyPlayLayer, PlayLayer) {
    struct Fields {
        TrajectoryBufferSim* sim = &s_sim;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        s_sim.reset();
        return true;
    }

    void resetLevel() override {
        PlayLayer::resetLevel();
        s_sim.reset();
    }

    void handleButton(bool down, int btn, bool isPlayer1) {
        if (s_sim.interceptInput(this, down, isPlayer1)) {
            // Input was intercepted/buffered
        }
        PlayLayer::handleButton(down, btn, isPlayer1);
    }

    void update(float dt) override {
        PlayLayer::update(dt);
        s_sim.setFrameDelta(dt);
        s_sim.currentFrame++;
    }
};

// ============================================================
// PlayerObject modification
// ============================================================
class $modify(MyPlayerObject, PlayerObject) {
    struct Fields {
        TrajectoryBufferSim* sim = &s_sim;
    };

    void update(float dt) override {
        PlayerObject::update(dt);
        s_sim.onPlayerUpdate(this);
    }
};

// ============================================================
// Mod load/unload hooks (Geode v6 style)
// ============================================================
$on_mod(Loaded) {
    log::info("Predictive Input Buffer loaded!");

    listenForSettingChanges<bool>("enable-buffer", [](bool value) {
        s_sim.enabled = value;
        g_enabled = value;
    });

    listenForSettingChanges<int>("buffer-ticks", [](int value) {
        s_sim.bufferSize = std::max(1, std::min(value, 30));
    });
}

$on_mod(Unloaded) {
    log::info("Predictive Input Buffer unloaded.");
}
