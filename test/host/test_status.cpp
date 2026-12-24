#include <Arduino.h>
#include <string>
#include "testing.h"
#include "mocks/MockKeyboard.h"
#include "mocks/MockRelay.h"
#include "mocks/MockSafety.h"
#include "../../src/core/systemmanager.h"
#include "../../src/core/StatusJson.h"

namespace {
    struct Rig {
        MockRelay relay;
        MockKeyboard keyboard;
        MockSafety safety;
        Power power{&relay};
        Boot boot{&keyboard};
        SystemManager manager;

        Rig() { manager.setup(&power, &boot, &safety); }

        void run(unsigned long millis) {
            for (unsigned long elapsed = 0; elapsed < millis; elapsed += 500) {
                FakeClock::advance(500);
                manager.update();
            }
        }

        std::string json() { return StatusJson::render(manager.status()).c_str(); }
    };

    bool contains(const std::string &json, const std::string &text) {
        return json.find(text) != std::string::npos;
    }
}

TEST(status_reports_whether_the_target_is_on) {
    Rig rig;
    rig.safety.targetOnline = true;
    CHECK(rig.manager.status().targetOnline);

    Rig other;
    other.safety.targetOnline = false;
    CHECK(!other.manager.status().targetOnline);
}

TEST(status_says_whether_the_target_reading_comes_from_hardware) {
    Rig rig;
    CHECK(!rig.manager.status().targetReliable);

    rig.safety.targetStateReliable = true;
    CHECK(rig.manager.status().targetReliable);
}

TEST(status_reuses_a_recent_target_reading) {
    Rig rig;
    rig.manager.status();
    FakeClock::advance(TARGET_STATE_MAX_AGE_IN_SECONDS * 1000 - 1);
    SystemStatus status = rig.manager.status();

    CHECK(rig.safety.targetReads == 1);
    CHECK(status.targetAgeSeconds == TARGET_STATE_MAX_AGE_IN_SECONDS - 1);
}

TEST(status_reads_the_target_again_once_the_reading_is_stale) {
    Rig rig;
    rig.manager.status();
    rig.safety.targetOnline = true;
    FakeClock::advance(TARGET_STATE_MAX_AGE_IN_SECONDS * 1000);
    SystemStatus status = rig.manager.status();

    CHECK(rig.safety.targetReads == 2);
    CHECK(status.targetOnline);
    CHECK(status.targetAgeSeconds == 0);
}

TEST(status_never_reads_the_target_while_a_sequence_is_running) {
    Rig rig;
    rig.manager.triggerWake(OS_NAME_PRIMARY, "standard", false, "Test");
    int readsAfterWake = rig.safety.targetReads;

    FakeClock::advance(TARGET_STATE_MAX_AGE_IN_SECONDS * 1000 + 1000);
    rig.manager.update();
    SystemStatus status = rig.manager.status();

    CHECK(rig.safety.targetReads == readsAfterWake);
    CHECK(status.targetAgeSeconds >= TARGET_STATE_MAX_AGE_IN_SECONDS);
}

TEST(status_is_ready_with_no_action_when_idle) {
    Rig rig;
    SystemStatus status = rig.manager.status();

    CHECK(String(status.sequenceState) == "ready");
    CHECK(status.action == nullptr);
    CHECK(status.cooldownRemainingSeconds == 0);
}

TEST(status_is_busy_with_wake_while_booting_then_cooling_down_then_ready) {
    Rig rig;
    rig.manager.triggerWake(OS_NAME_PRIMARY, "standard", false, "Test");

    SystemStatus booting = rig.manager.status();
    CHECK(String(booting.sequenceState) == "busy");
    CHECK(String(booting.action) == "wake");

    rig.run(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS);
    SystemStatus cooling = rig.manager.status();
    CHECK(String(cooling.sequenceState) == "cooling_down");
    CHECK(String(cooling.action) == "wake");
    CHECK(cooling.cooldownRemainingSeconds > 0);

    rig.run(COOLDOWN_PERIOD_IN_SECONDS * 1000);
    SystemStatus ready = rig.manager.status();
    CHECK(String(ready.sequenceState) == "ready");
    CHECK(ready.action == nullptr);
}

TEST(status_reports_shutdown_as_the_action) {
    Rig rig;
    rig.safety.targetOnline = true;
    rig.manager.triggerShutdown("Test");

    CHECK(String(rig.manager.status().action) == "shutdown");
}

TEST(status_does_not_know_the_last_booted_os_until_a_wake) {
    Rig rig;

    CHECK(!rig.manager.status().lastBootKnown);
}

TEST(status_remembers_the_os_of_the_last_wake_and_how_long_ago) {
    Rig rig;
    rig.manager.triggerWake(OS_NAME_SECONDARY, "standard", false, "Test");
    rig.run(10000);
    SystemStatus status = rig.manager.status();

    CHECK(status.lastBootKnown);
    CHECK(status.lastBootOs == OS_NAME_SECONDARY);
    CHECK(status.lastBootSecondsAgo == 10);
}

TEST(status_last_booted_os_is_unchanged_by_a_rejected_wake) {
    Rig rig;
    rig.safety.targetOnline = true;
    rig.manager.triggerWake(OS_NAME_SECONDARY, "standard", false, "Test");

    CHECK(!rig.manager.status().lastBootKnown);
}

TEST(status_last_booted_os_is_the_primary_in_single_os_mode) {
    String error;
    settings.set(Settings::OS_COUNT, "1", error);
    Rig rig;
    rig.manager.triggerWake(OS_NAME_SECONDARY, "standard", false, "Test");
    SystemStatus status = rig.manager.status();

    CHECK(status.lastBootOs == OS_NAME_PRIMARY);
    CHECK(!status.dualBoot);
}

TEST(status_json_for_an_idle_device_that_has_not_booted_the_target) {
    Rig rig;

    CHECK(rig.json() ==
          "{\"target\": {\"power\": \"off\", \"source\": \"ping\", \"reliable\": false, \"age_s\": 0}, "
          "\"sequence\": {\"state\": \"ready\", \"action\": null, \"cooldown_remaining_s\": 0}, "
          "\"last_boot\": {\"os\": null, \"seconds_ago\": null}, "
          "\"restart\": {\"state\": \"none\", \"reason\": null}, "
          "\"os_count\": 2, \"dual_boot\": true}");
}

TEST(status_json_after_a_wake_with_a_power_sense_pin) {
    Rig rig;
    rig.safety.targetStateReliable = true;
    rig.manager.triggerWake(OS_NAME_PRIMARY, "standard", false, "Test");
    std::string json = rig.json();

    CHECK(contains(json, "\"source\": \"gpio\", \"reliable\": true"));
    CHECK(contains(json, "\"state\": \"busy\", \"action\": \"wake\""));
    CHECK(contains(json, std::string("\"last_boot\": {\"os\": \"") + OS_NAME_PRIMARY + "\", \"seconds_ago\": 0}"));
}
