#include <Arduino.h>
#include "testing.h"
#include "mocks/MockKeyboard.h"
#include "mocks/MockRelay.h"
#include "mocks/MockSafety.h"
#include "mocks/MockSettingsStore.h"
#include "../../src/config/Settings.h"
#include "../../src/core/systemmanager.h"

namespace {
    bool rejects(Settings &subject, const char *key, const char *value) {
        String before = subject.get(key);
        String error;
        bool accepted = subject.set(key, value, error);
        return !accepted && error.length() > 0 && subject.get(key) == before;
    }
}

TEST(settings_start_from_the_config_defaults) {
    Settings subject;

    CHECK(subject.bootMenuWaitMillis() == (unsigned long) TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS);
    CHECK(subject.grubSecondaryPosition() == GRUB_SECONDARY_OS_POSITION);
    CHECK(subject.defaultStrategy() == DEFAULT_BOOT_STRATEGY);
    CHECK(subject.targetIp() == TARGET_PC_IP_ADDRESS);
    CHECK(subject.cooldownSeconds() == COOLDOWN_PERIOD_IN_SECONDS);
    CHECK(subject.hardPowerOffMillis() == HARD_POWER_OFF_PRESS_IN_MILLIS);
}

TEST(settings_accept_valid_values_and_store_them) {
    MockSettingsStore store;
    Settings subject;
    subject.begin(&store);
    String error;

    CHECK(subject.set(Settings::BOOT_WAIT_MS, "25000", error));
    CHECK(subject.set(Settings::GRUB_POSITION, "3", error));
    CHECK(subject.set(Settings::STRATEGY, "hold", error));
    CHECK(subject.set(Settings::TARGET_IP, "10.0.0.7", error));
    CHECK(subject.set(Settings::COOLDOWN_S, "0", error));
    CHECK(subject.set(Settings::HARD_OFF_MS, "8000", error));

    CHECK(subject.bootMenuWaitMillis() == 25000);
    CHECK(subject.grubSecondaryPosition() == 3);
    CHECK(subject.defaultStrategy() == "hold");
    CHECK(subject.targetIp() == "10.0.0.7");
    CHECK(subject.cooldownSeconds() == 0);
    CHECK(subject.hardPowerOffMillis() == 8000);
    CHECK(store.stored.size() == 6);
    CHECK(store.stored["boot_wait_ms"] == "25000");
}

TEST(settings_reject_values_out_of_range_or_malformed) {
    MockSettingsStore store;
    Settings subject;
    subject.begin(&store);

    CHECK(rejects(subject, Settings::BOOT_WAIT_MS, "999"));
    CHECK(rejects(subject, Settings::BOOT_WAIT_MS, "300001"));
    CHECK(rejects(subject, Settings::BOOT_WAIT_MS, ""));
    CHECK(rejects(subject, Settings::BOOT_WAIT_MS, "-5000"));
    CHECK(rejects(subject, Settings::BOOT_WAIT_MS, "20000ms"));
    CHECK(rejects(subject, Settings::BOOT_WAIT_MS, "99999999999999999999"));
    CHECK(rejects(subject, Settings::GRUB_POSITION, "0"));
    CHECK(rejects(subject, Settings::GRUB_POSITION, "31"));
    CHECK(rejects(subject, Settings::STRATEGY, "turbo"));
    CHECK(rejects(subject, Settings::COOLDOWN_S, "3601"));
    CHECK(rejects(subject, Settings::HARD_OFF_MS, "3999"));
    CHECK(rejects(subject, Settings::HARD_OFF_MS, "15001"));
    CHECK(rejects(subject, "relay_pin", "5"));
    CHECK(store.stored.empty());
}

TEST(settings_target_ip_must_be_a_dotted_ipv4_address) {
    Settings subject;

    CHECK(rejects(subject, Settings::TARGET_IP, "192.168.0"));
    CHECK(rejects(subject, Settings::TARGET_IP, "192.168.0.256"));
    CHECK(rejects(subject, Settings::TARGET_IP, "192.168.0.10.1"));
    CHECK(rejects(subject, Settings::TARGET_IP, "192.168..10"));
    CHECK(rejects(subject, Settings::TARGET_IP, "192.168.0.10 "));
    CHECK(rejects(subject, Settings::TARGET_IP, "my-pc.local"));
    CHECK(rejects(subject, Settings::TARGET_IP, "<b>1.2.3.4"));

    String error;
    CHECK(subject.set(Settings::TARGET_IP, "0.0.0.0", error));
    CHECK(subject.set(Settings::TARGET_IP, "255.255.255.255", error));
}

TEST(settings_validate_does_not_change_anything) {
    MockSettingsStore store;
    Settings subject;
    subject.begin(&store);
    String error;

    CHECK(subject.validate(Settings::GRUB_POSITION, "2", error));
    CHECK(!subject.validate(Settings::GRUB_POSITION, "99", error));
    CHECK(subject.grubSecondaryPosition() == GRUB_SECONDARY_OS_POSITION);
    CHECK(store.stored.empty());
}

TEST(settings_load_stored_values_and_ignore_invalid_ones) {
    MockSettingsStore store;
    store.stored["grub_position"] = "2";
    store.stored["strategy"] = "removed-strategy";
    Settings subject;

    subject.begin(&store);

    CHECK(subject.grubSecondaryPosition() == 2);
    CHECK(subject.defaultStrategy() == DEFAULT_BOOT_STRATEGY);
    CHECK(subject.get(Settings::GRUB_POSITION) == "2");
    CHECK(subject.getDefault(Settings::GRUB_POSITION) == String(GRUB_SECONDARY_OS_POSITION));
}

TEST(settings_reset_restores_defaults_and_clears_the_store) {
    MockSettingsStore store;
    Settings subject;
    subject.begin(&store);
    String error;
    subject.set(Settings::COOLDOWN_S, "5", error);

    subject.reset();

    CHECK(subject.cooldownSeconds() == COOLDOWN_PERIOD_IN_SECONDS);
    CHECK(store.stored.empty());
}

TEST(changed_settings_drive_the_boot_sequence) {
    String error;
    CHECK(settings.set(Settings::BOOT_WAIT_MS, "5000", error));
    CHECK(settings.set(Settings::GRUB_POSITION, "3", error));
    CHECK(settings.set(Settings::COOLDOWN_S, "10", error));

    MockKeyboard keyboard;
    Boot boot(&keyboard);
    boot.startSequence(OS_NAME_SECONDARY, "standard");

    FakeClock::advance(4999);
    boot.update();
    CHECK(keyboard.pressed.empty());

    FakeClock::advance(1);
    boot.update();
    CHECK(keyboard.count(KEY_DOWN) == 2);
    CHECK(keyboard.count(KEY_ENTER) == 1);
    CHECK(boot.getCoolDownRemaining() == 10);

    FakeClock::advance(10000);
    boot.update();
    CHECK(!boot.isCoolingDown());
}

TEST(changed_setting_drives_the_hard_power_off_hold_time) {
    String error;
    CHECK(settings.set(Settings::HARD_OFF_MS, "9000", error));

    MockRelay relay;
    MockKeyboard keyboard;
    MockSafety safety;
    Power power(&relay);
    Boot boot(&keyboard);
    SystemManager manager;
    manager.setup(&power, &boot, &safety);

    CHECK(manager.triggerShutdown("Test", false, true) == CommandResult::SUCCESS);

    FakeClock::advance(8999);
    manager.update();
    CHECK(relay.log == "[HIGH]");

    FakeClock::advance(1);
    manager.update();
    CHECK(relay.log == "[HIGH][LOW]");
}

TEST(settings_default_to_two_operating_systems_and_setup_not_done) {
    Settings subject;

    CHECK(subject.isDualBoot() == (NUMBER_OF_OPERATING_SYSTEMS == 2));
    CHECK(!subject.isSetupDone());
}

TEST(settings_os_count_is_one_or_two) {
    Settings subject;
    String error;

    CHECK(subject.set(Settings::OS_COUNT, "1", error));
    CHECK(!subject.isDualBoot());
    CHECK(subject.set(Settings::OS_COUNT, "2", error));
    CHECK(subject.isDualBoot());
    CHECK(rejects(subject, Settings::OS_COUNT, "0"));
    CHECK(rejects(subject, Settings::OS_COUNT, "3"));
}

TEST(settings_setup_done_is_true_or_false_and_reset_clears_it) {
    MockSettingsStore store;
    Settings subject;
    subject.begin(&store);
    String error;

    CHECK(rejects(subject, Settings::SETUP_DONE, "yes"));
    CHECK(subject.set(Settings::SETUP_DONE, "true", error));
    CHECK(subject.isSetupDone());
    CHECK(subject.get(Settings::SETUP_DONE) == "true");

    subject.reset();
    CHECK(!subject.isSetupDone());
}

TEST(setup_done_survives_a_restart) {
    MockSettingsStore store;
    Settings beforeRestart;
    beforeRestart.begin(&store);
    String error;
    beforeRestart.set(Settings::SETUP_DONE, "true", error);
    beforeRestart.set(Settings::OS_COUNT, "1", error);

    Settings afterRestart;
    afterRestart.begin(&store);

    CHECK(afterRestart.isSetupDone());
    CHECK(!afterRestart.isDualBoot());
}
