#include <Arduino.h>
#include "testing.h"
#include "mocks/MockKeyboard.h"
#include "mocks/MockRelay.h"
#include "mocks/MockSafety.h"
#include "../../src/core/systemmanager.h"
#include "../../src/config/config.h"

namespace {
    const char *ONE_PULSE = "[HIGH][LOW]";

    struct Rig {
        MockRelay relay;
        MockKeyboard keyboard;
        MockSafety safety;
        Power power{&relay};
        Boot boot{&keyboard};
        SystemManager manager;

        Rig() { manager.setup(&power, &boot, &safety); }

        CommandResult wake(bool force = false) {
            return manager.triggerWake(OS_NAME_PRIMARY, "standard", force, "Test");
        }

        void finishBootSequence() {
            FakeClock::advance(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS);
            manager.update();
        }
    };
}

TEST(wake_pulses_power_button_when_target_is_offline) {
    Rig rig;
    rig.safety.targetOnline = false;

    CHECK(rig.wake() == CommandResult::SUCCESS);
    CHECK(rig.relay.log == ONE_PULSE);
    CHECK(rig.boot.isBusy());
}

TEST(wake_never_touches_power_button_when_target_is_online) {
    Rig rig;
    rig.safety.targetOnline = true;

    CHECK(rig.wake() == CommandResult::ALREADY_ONLINE);
    CHECK(rig.wake(true) == CommandResult::ALREADY_ONLINE);
    CHECK(rig.relay.log == "");
}

TEST(wake_is_blocked_above_thermal_limit) {
    Rig rig;
    rig.safety.thermalSafe = false;

    CHECK(rig.wake() == CommandResult::THERMAL_UNSAFE);
    CHECK(rig.relay.log == "");
}

TEST(wake_is_rejected_while_a_sequence_is_running) {
    Rig rig;
    CHECK(rig.wake() == CommandResult::SUCCESS);

    CHECK(rig.wake() == CommandResult::BUSY);
    CHECK(rig.wake(true) == CommandResult::BUSY);
    CHECK(rig.relay.log == ONE_PULSE);
}

TEST(wake_is_rejected_during_cooldown_unless_forced) {
    Rig rig;
    CHECK(rig.wake() == CommandResult::SUCCESS);
    rig.finishBootSequence();
    CHECK(rig.boot.isCoolingDown());

    CHECK(rig.wake() == CommandResult::COOLING_DOWN);
    CHECK(rig.relay.log == ONE_PULSE);

    CHECK(rig.wake(true) == CommandResult::SUCCESS);
    CHECK(rig.relay.log == "[HIGH][LOW][HIGH][LOW]");
}

TEST(shutdown_pulses_power_button_when_target_is_online) {
    Rig rig;
    rig.safety.targetOnline = true;

    CHECK(rig.manager.triggerShutdown("Test") == CommandResult::SUCCESS);
    CHECK(rig.relay.log == ONE_PULSE);
    CHECK(rig.boot.isBusy());
}

TEST(shutdown_never_touches_power_button_when_target_is_offline) {
    Rig rig;
    rig.safety.targetOnline = false;

    CHECK(rig.manager.triggerShutdown("Test") == CommandResult::ALREADY_OFFLINE);
    CHECK(rig.relay.log == "");
}

TEST(shutdown_is_still_allowed_above_thermal_limit) {
    Rig rig;
    rig.safety.targetOnline = true;
    rig.safety.thermalSafe = false;

    CHECK(rig.manager.triggerShutdown("Test") == CommandResult::SUCCESS);
    CHECK(rig.relay.log == ONE_PULSE);
}

TEST(shutdown_is_rejected_during_cooldown_unless_forced) {
    Rig rig;
    CHECK(rig.wake() == CommandResult::SUCCESS);
    rig.finishBootSequence();
    rig.safety.targetOnline = true;

    CHECK(rig.manager.triggerShutdown("Test") == CommandResult::COOLING_DOWN);
    CHECK(rig.relay.log == ONE_PULSE);

    CHECK(rig.manager.triggerShutdown("Test", true) == CommandResult::SUCCESS);
    CHECK(rig.relay.log == "[HIGH][LOW][HIGH][LOW]");
}

TEST(hard_power_off_holds_the_button_then_releases_it) {
    Rig rig;
    rig.safety.targetOnline = false; // a frozen PC does not answer ping

    CHECK(rig.manager.triggerShutdown("Test", false, true) == CommandResult::SUCCESS);
    CHECK(rig.relay.log == "[HIGH]");

    FakeClock::advance(HARD_POWER_OFF_PRESS_IN_MILLIS - 1);
    rig.manager.update();
    CHECK(rig.relay.log == "[HIGH]");
    CHECK(rig.boot.isBusy());

    FakeClock::advance(1);
    rig.manager.update();
    CHECK(rig.relay.log == ONE_PULSE);
}

TEST(releasing_a_held_power_button_lets_go_immediately_and_only_once) {
    Rig rig;
    CHECK(rig.manager.triggerShutdown("Test", false, true) == CommandResult::SUCCESS);

    rig.power.release();
    CHECK(rig.relay.log == ONE_PULSE);

    FakeClock::advance(HARD_POWER_OFF_PRESS_IN_MILLIS);
    rig.manager.update();
    CHECK(rig.relay.log == ONE_PULSE);
}

TEST(hard_power_off_blocks_other_commands_while_the_button_is_held) {
    Rig rig;
    CHECK(rig.manager.triggerShutdown("Test", false, true) == CommandResult::SUCCESS);

    FakeClock::advance(HARD_POWER_OFF_PRESS_IN_MILLIS / 2);
    rig.manager.update();

    CHECK(rig.wake(true) == CommandResult::BUSY);
    CHECK(rig.manager.triggerShutdown("Test", true, true) == CommandResult::BUSY);
    CHECK(rig.relay.log == "[HIGH]");
}

TEST(hard_power_off_ignores_cooldown) {
    Rig rig;
    CHECK(rig.wake() == CommandResult::SUCCESS);
    rig.finishBootSequence();
    CHECK(rig.boot.isCoolingDown());

    CHECK(rig.manager.triggerShutdown("Test", false, true) == CommandResult::SUCCESS);
}

TEST(hard_power_off_is_skipped_when_power_sense_says_the_pc_is_off) {
    Rig rig;
    rig.safety.targetStateReliable = true;
    rig.safety.targetOnline = false;

    CHECK(rig.manager.triggerShutdown("Test", false, true) == CommandResult::ALREADY_OFFLINE);
    CHECK(rig.relay.log == "");
}

TEST(single_os_wake_presses_the_power_button_and_types_nothing) {
    String error;
    settings.set(Settings::OS_COUNT, "1", error);
    Rig rig;

    CHECK(rig.wake() == CommandResult::SUCCESS);
    rig.finishBootSequence();

    CHECK(rig.relay.log == ONE_PULSE);
    CHECK(rig.keyboard.pressed.empty());
    CHECK(rig.wake() == CommandResult::COOLING_DOWN);
}
