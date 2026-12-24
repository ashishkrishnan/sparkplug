#include <Arduino.h>
#include <string>
#include "testing.h"
#include "mocks/MockKeyboard.h"
#include "mocks/MockRelay.h"
#include "mocks/MockSafety.h"
#include "../../src/core/systemmanager.h"
#include "../../src/core/StatusJson.h"

namespace {
    const char *ONE_PULSE = "[HIGH][LOW]";
    const char *TWO_PULSES = "[HIGH][LOW][HIGH][LOW]";
    const unsigned long SETTLE_MILLIS = RESTART_OFF_SETTLE_IN_SECONDS * 1000;
    const unsigned long CHECK_MILLIS = RESTART_CHECK_INTERVAL_IN_SECONDS * 1000;
    const unsigned long TIMEOUT_MILLIS = RESTART_POWER_OFF_TIMEOUT_IN_SECONDS * 1000;

    struct Rig {
        MockRelay relay;
        MockKeyboard keyboard;
        MockSafety safety;
        Power power{&relay};
        Boot boot{&keyboard};
        SystemManager manager;

        Rig() {
            manager.setup(&power, &boot, &safety);
            safety.targetOnline = true;
        }

        CommandResult restart(const char *os = OS_NAME_SECONDARY, bool force = false) {
            return manager.triggerRestart(os, "standard", force, "Test");
        }

        void run(unsigned long millis) {
            for (unsigned long elapsed = 0; elapsed < millis; elapsed += 500) {
                FakeClock::advance(500);
                manager.update();
            }
        }

        void targetPowersOffAfter(unsigned long millis) {
            run(millis);
            safety.targetOnline = false;
        }
    };
}

TEST(restart_first_presses_the_power_button_to_shut_down) {
    Rig rig;

    CHECK(rig.restart() == CommandResult::SUCCESS);
    CHECK(rig.relay.log == ONE_PULSE);
    CHECK(rig.manager.isBusy());
    CHECK(String(rig.manager.status().restartState) == "in_progress");
    CHECK(String(rig.manager.status().action) == "restart");
}

TEST(restart_does_not_press_the_button_again_while_the_target_is_still_on) {
    Rig rig;
    rig.restart();
    rig.run(60000);

    CHECK(rig.relay.log == ONE_PULSE);
    CHECK(rig.manager.isBusy());
    CHECK(rig.keyboard.pressed.empty());
}

TEST(restart_waits_for_the_target_to_stay_off_before_waking) {
    Rig rig;
    rig.restart();
    rig.targetPowersOffAfter(20000);

    rig.run(SETTLE_MILLIS - CHECK_MILLIS);
    CHECK(rig.relay.log == ONE_PULSE);

    rig.run(2 * CHECK_MILLIS);
    CHECK(rig.relay.log == TWO_PULSES);
}

TEST(restart_settles_faster_with_a_power_sense_pin) {
    Rig rig;
    rig.safety.targetStateReliable = true;
    rig.restart();
    rig.targetPowersOffAfter(20000);

    rig.run(RESTART_OFF_SETTLE_WITH_POWER_SENSE_IN_SECONDS * 1000 + 2 * CHECK_MILLIS);

    CHECK(rig.relay.log == TWO_PULSES);
}

TEST(restart_starts_the_settle_wait_again_if_the_target_comes_back) {
    Rig rig;
    rig.restart();
    rig.targetPowersOffAfter(20000);
    rig.run(SETTLE_MILLIS - CHECK_MILLIS);
    rig.safety.targetOnline = true;
    rig.run(CHECK_MILLIS);
    rig.safety.targetOnline = false;

    rig.run(SETTLE_MILLIS - CHECK_MILLIS);
    CHECK(rig.relay.log == ONE_PULSE);
}

TEST(restart_boots_the_requested_os_and_records_it) {
    Rig rig;
    rig.restart(OS_NAME_SECONDARY);
    rig.targetPowersOffAfter(20000);
    rig.run(SETTLE_MILLIS + 2 * CHECK_MILLIS);
    rig.run(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS + 5000);

    SystemStatus status = rig.manager.status();
    CHECK(rig.keyboard.count(KEY_DOWN) == GRUB_SECONDARY_OS_POSITION - 1);
    CHECK(rig.keyboard.count(KEY_ENTER) == 1);
    CHECK(status.lastBootOs == OS_NAME_SECONDARY);
    CHECK(String(status.restartState) == "ok");
    CHECK(!rig.manager.isBusy());
}

TEST(restart_fails_when_the_target_never_powers_off) {
    Rig rig;
    rig.restart();
    rig.run(TIMEOUT_MILLIS + CHECK_MILLIS);

    SystemStatus status = rig.manager.status();
    CHECK(rig.relay.log == ONE_PULSE);
    CHECK(!rig.manager.isBusy());
    CHECK(String(status.restartState) == "failed");
    CHECK(status.restartReason == "target did not power off");
    CHECK(!status.lastBootKnown);
}

TEST(restart_fails_instead_of_waking_above_the_thermal_limit) {
    Rig rig;
    rig.restart();
    rig.safety.thermalSafe = false;
    rig.targetPowersOffAfter(20000);
    rig.run(SETTLE_MILLIS + 2 * CHECK_MILLIS);

    CHECK(rig.relay.log == ONE_PULSE);
    CHECK(String(rig.manager.status().restartState) == "failed");
    CHECK(rig.manager.status().restartReason == "thermal limit exceeded");
}

TEST(restart_of_a_target_that_is_already_off_just_wakes_it) {
    Rig rig;
    rig.safety.targetOnline = false;

    CHECK(rig.restart(OS_NAME_PRIMARY) == CommandResult::SUCCESS);
    CHECK(rig.relay.log == ONE_PULSE);
    CHECK(rig.boot.isBusy());
    CHECK(String(rig.manager.status().restartState) == "ok");
    CHECK(rig.manager.status().lastBootOs == OS_NAME_PRIMARY);
}

TEST(restart_is_blocked_above_the_thermal_limit) {
    Rig rig;
    rig.safety.thermalSafe = false;

    CHECK(rig.restart() == CommandResult::THERMAL_UNSAFE);
    CHECK(rig.relay.log == "");
}

TEST(restart_is_rejected_while_a_sequence_is_running) {
    Rig rig;
    rig.safety.targetOnline = false;
    rig.manager.triggerWake(OS_NAME_PRIMARY, "standard", false, "Test");
    rig.safety.targetOnline = true;

    CHECK(rig.restart() == CommandResult::BUSY);
    CHECK(rig.relay.log == ONE_PULSE);
}

TEST(restart_is_rejected_during_cooldown_unless_forced) {
    Rig rig;
    rig.safety.targetOnline = false;
    rig.manager.triggerWake(OS_NAME_PRIMARY, "standard", false, "Test");
    rig.run(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS + 1000);
    rig.safety.targetOnline = true;

    CHECK(rig.restart() == CommandResult::COOLING_DOWN);
    CHECK(rig.restart(OS_NAME_SECONDARY, true) == CommandResult::SUCCESS);
}

TEST(wake_shutdown_and_restart_are_busy_while_a_restart_waits_for_power_off) {
    Rig rig;
    rig.restart();
    rig.run(30000);

    CHECK(rig.manager.triggerWake(OS_NAME_PRIMARY, "standard", true, "Test") == CommandResult::BUSY);
    CHECK(rig.manager.triggerShutdown("Test", true) == CommandResult::BUSY);
    CHECK(rig.manager.triggerShutdown("Test", true, true) == CommandResult::BUSY);
    CHECK(rig.restart(OS_NAME_PRIMARY, true) == CommandResult::BUSY);
    CHECK(rig.relay.log == ONE_PULSE);
}

TEST(wake_never_restarts_a_running_target) {
    Rig rig;

    CHECK(rig.manager.triggerWake(OS_NAME_SECONDARY, "standard", true, "Test") == CommandResult::ALREADY_ONLINE);
    CHECK(rig.relay.log == "");
}

TEST(status_json_shows_a_failed_restart_and_its_reason) {
    Rig rig;
    rig.restart();
    rig.run(TIMEOUT_MILLIS + CHECK_MILLIS);
    std::string json = StatusJson::render(rig.manager.status()).c_str();

    CHECK(json.find("\"restart\": {\"state\": \"failed\", \"reason\": \"target did not power off\"}") != std::string::npos);
}

TEST(a_new_restart_clears_the_previous_failure) {
    Rig rig;
    rig.restart();
    rig.run(TIMEOUT_MILLIS + CHECK_MILLIS);
    rig.run(COOLDOWN_PERIOD_IN_SECONDS * 1000);

    CHECK(rig.restart() == CommandResult::SUCCESS);
    CHECK(String(rig.manager.status().restartState) == "in_progress");
    CHECK(rig.manager.status().restartReason.length() == 0);
}
