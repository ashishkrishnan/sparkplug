#include <Arduino.h>
#include "testing.h"
#include "mocks/MockKeyboard.h"
#include "../../src/boot/boot.h"
#include "../../src/boot/BootStrategy.h"
#include "../../src/config/config.h"
#include "../../src/config/Settings.h"

static const unsigned long COOLDOWN_MILLIS = COOLDOWN_PERIOD_IN_SECONDS * 1000;

static void waitForBootMenu(Boot &boot) {
    FakeClock::advance(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS);
    boot.update();
}

TEST(boot_starts_idle) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    CHECK(!boot.isBusy());
    CHECK(!boot.isCoolingDown());
    CHECK(boot.getCoolDownRemaining() == 0);
}

TEST(boot_sends_no_keys_before_the_boot_menu_appears) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startSequence(OS_NAME_PRIMARY, "standard");
    FakeClock::advance(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS - 1);
    boot.update();

    CHECK(boot.isBusy());
    CHECK(keyboard.pressed.empty());
}

TEST(boot_primary_os_presses_only_enter) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startSequence(OS_NAME_PRIMARY, "standard");
    waitForBootMenu(boot);

    CHECK(keyboard.pressed.size() == 1);
    CHECK(keyboard.count(KEY_ENTER) == 1);
    CHECK(keyboard.releases == 1);
}

TEST(boot_secondary_os_moves_down_to_its_entry_then_presses_enter) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startSequence(OS_NAME_SECONDARY, "standard");
    waitForBootMenu(boot);

    int expectedDownPresses = GRUB_SECONDARY_OS_POSITION - 1;
    CHECK(keyboard.count(KEY_DOWN) == expectedDownPresses);
    CHECK(keyboard.count(KEY_ENTER) == 1);
    CHECK(keyboard.pressed.back() == KEY_ENTER);
    CHECK(keyboard.releases == expectedDownPresses + 1);
}

TEST(boot_aggressive_strategy_taps_shift_while_waiting) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startSequence(OS_NAME_PRIMARY, "aggressive");
    for (int i = 0; i < 5; i++) {
        FakeClock::advance(2500);
        boot.update();
    }

    CHECK(boot.isBusy());
    CHECK(keyboard.count(KEY_SHIFT) == 5);
    CHECK(keyboard.count(KEY_ENTER) == 0);
}

TEST(boot_hold_strategy_taps_home_while_waiting_then_selects_from_the_top) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startSequence(OS_NAME_SECONDARY, "hold");
    for (int i = 0; i < 3; i++) {
        FakeClock::advance(2500);
        boot.update();
    }
    CHECK(keyboard.count(KEY_HOME) == 3);
    CHECK(keyboard.count(KEY_DOWN) == 0);
    CHECK(keyboard.count(KEY_ENTER) == 0);

    waitForBootMenu(boot);

    size_t navigationKeys = 1 + (GRUB_SECONDARY_OS_POSITION - 1) + 1; // Home, Downs, Enter
    CHECK(keyboard.pressed.size() == 3 + navigationKeys);
    CHECK(keyboard.pressed[3] == KEY_HOME);
    CHECK(keyboard.count(KEY_DOWN) == GRUB_SECONDARY_OS_POSITION - 1);
    CHECK(keyboard.pressed.back() == KEY_ENTER);
}

TEST(boot_cools_down_after_navigation_then_returns_to_idle) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startSequence(OS_NAME_PRIMARY, "standard");
    waitForBootMenu(boot);

    CHECK(!boot.isBusy());
    CHECK(boot.isCoolingDown());
    CHECK(boot.getCoolDownRemaining() == (long) COOLDOWN_PERIOD_IN_SECONDS);

    FakeClock::advance(COOLDOWN_MILLIS - 1000);
    boot.update();
    CHECK(boot.isCoolingDown());
    CHECK(boot.getCoolDownRemaining() == 1);

    FakeClock::advance(1000);
    boot.update();
    CHECK(!boot.isCoolingDown());
    CHECK(!boot.isBusy());
}

TEST(boot_ignores_a_second_sequence_while_one_is_running) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startSequence(OS_NAME_PRIMARY, "standard");
    FakeClock::advance(1000);
    boot.startSequence(OS_NAME_SECONDARY, "standard");
    FakeClock::advance(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS - 1000);
    boot.update();

    CHECK(keyboard.count(KEY_DOWN) == 0);
    CHECK(keyboard.count(KEY_ENTER) == 1);
}

TEST(shutdown_locks_briefly_then_cools_down) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startShutdown();
    boot.update();
    CHECK(boot.isBusy());

    FakeClock::advance(5001);
    boot.update();
    CHECK(!boot.isBusy());
    CHECK(boot.isCoolingDown());
    CHECK(keyboard.pressed.empty());
}

TEST(shutdown_lock_can_be_extended) {
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startShutdown(11000);
    FakeClock::advance(5001);
    boot.update();
    CHECK(boot.isBusy());

    FakeClock::advance(6000);
    boot.update();
    CHECK(!boot.isBusy());
    CHECK(boot.isCoolingDown());
}

TEST(strategy_list_contains_every_strategy_and_the_configured_default) {
    CHECK(BootStrategy::COUNT == 3);
    CHECK(BootStrategy::isKnown(BootStrategy::STANDARD));
    CHECK(BootStrategy::isKnown(BootStrategy::AGGRESSIVE));
    CHECK(BootStrategy::isKnown(BootStrategy::HOLD));
    CHECK(BootStrategy::isKnown(DEFAULT_BOOT_STRATEGY));
    CHECK(!BootStrategy::isKnown("unknown"));
}

TEST(strategy_descriptions_are_safe_to_embed_in_json) {
    for (const BootStrategy::Info &strategy : BootStrategy::ALL) {
        CHECK(strlen(strategy.description) > 0);
        CHECK(strpbrk(strategy.description, "\"\\\n") == nullptr);
    }
}

TEST(single_os_boot_sends_no_keys_and_goes_straight_to_cooldown) {
    String error;
    settings.set(Settings::OS_COUNT, "1", error);
    MockKeyboard keyboard;
    Boot boot(&keyboard);

    boot.startSequence(OS_NAME_SECONDARY, "aggressive");
    CHECK(!boot.isBusy());
    CHECK(boot.isCoolingDown());

    FakeClock::advance(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS);
    boot.update();
    CHECK(keyboard.pressed.empty());

    FakeClock::advance(COOLDOWN_MILLIS);
    boot.update();
    CHECK(!boot.isCoolingDown());
}
