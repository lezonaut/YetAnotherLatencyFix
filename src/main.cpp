#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <chrono>
#include <cstdint>

using namespace geode::prelude;

namespace YALF {

using Clock = std::chrono::steady_clock;

struct Statistics {
    uint64_t presses = 0;
    uint64_t releases = 0;
    uint64_t totalInputs = 0;
    uint64_t frameCount = 0;

    double lastIntervalMs = 0.0;
    double totalIntervalMs = 0.0;
    double minIntervalMs = 0.0;
    double maxIntervalMs = 0.0;

    double lastFrameMs = 0.0;
    double totalFrameMs = 0.0;
};

static Statistics stats;
static Clock::time_point lastInput;
static bool hasLastInput = false;

static void recordInput(bool pressed) {
    auto now = Clock::now();

    if (pressed)
        stats.presses++;
    else
        stats.releases++;

    stats.totalInputs++;

    if (hasLastInput) {
        double interval =
            std::chrono::duration<double, std::milli>(
                now - lastInput
            ).count();

        stats.lastIntervalMs = interval;
        stats.totalIntervalMs += interval;

        if (stats.minIntervalMs == 0.0 ||
            interval < stats.minIntervalMs)
            stats.minIntervalMs = interval;

        if (interval > stats.maxIntervalMs)
            stats.maxIntervalMs = interval;
    }

    lastInput = now;
    hasLastInput = true;

    if (stats.totalInputs % 100 == 0) {
        double average = stats.totalIntervalMs /
            (stats.totalInputs - 1);

        log::info(
            "[YALF] Inputs: {} | Press: {} | Release: {} | Avg interval: {:.3f} ms",
            stats.totalInputs,
            stats.presses,
            stats.releases,
            average
        );
    }
}

static void recordFrame(float dt) {
    double ms = static_cast<double>(dt) * 1000.0;

    stats.frameCount++;
    stats.totalFrameMs += ms;
    stats.lastFrameMs = ms;
}

}

// Input telemetry
class $modify(YALFPlayer, PlayerObject) {

    void pushButton(PlayerButton button) {
        YALF::recordInput(true);
        PlayerObject::pushButton(button);
    }

    void releaseButton(PlayerButton button) {
        YALF::recordInput(false);
        PlayerObject::releaseButton(button);
    }
};

// Frame telemetry and HUD
class $modify(YALFPlayLayer, PlayLayer) {

    void onEnter() {
        PlayLayer::onEnter();

        log::info("[YALF] PlayLayer onEnter reached");
        FLAlertLayer::create(
            "YALF Diagnostic",
            "PlayLayer hook is working!",
            "OK"
        )->show();

        auto label = CCLabelBMFont::create("YALF: Starting...", "bigFont.fnt");
        if (label) {
            label->setID("yalf-latency-hud");
            label->setAnchorPoint({0.f, 1.f});
            label->setPosition({10.f, CCDirector::sharedDirector()->getWinSize().height - 10.f});
            label->setScale(0.35f);
            label->setZOrder(999);
            addChild(label);
        }
    }

    void update(float dt) {
        YALF::recordFrame(dt);
        PlayLayer::update(dt);

        auto label = typeinfo_cast<CCLabelBMFont*>(getChildByID("yalf-latency-hud"));
        if (label) {
            label->setString(fmt::format(
                "YALF | Inputs: {} | Avg: {:.2f} ms | Frame: {:.2f} ms",
                YALF::stats.totalInputs,
                YALF::stats.totalInputs > 1
                    ? YALF::stats.totalIntervalMs / (YALF::stats.totalInputs - 1)
                    : 0.0,
                YALF::stats.lastFrameMs
            ).c_str());
        }
    }
};
