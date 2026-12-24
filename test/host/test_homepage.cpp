#include <Arduino.h>
#include <string>
#include "testing.h"
#include "../../src/webservice/HomePage.h"

namespace {
    HomePageStatus sampleStatus() {
        HomePageStatus status;
        status.state = "READY";
        status.uptime = "3d 4h 12m 9s";
        status.temperature = "41.3 C";
        status.wifiSignal = "-58 dBm";
        status.ipAddress = "192.168.0.25";
        status.time = "25-12-2026 09:41:07 PM";
        return status;
    }

    struct Rendered {
        std::string html;
        size_t largestDynamicChunk = 0;
        int chunks = 0;
    };

    Rendered render(const HomePageStatus &status) {
        Rendered page;
        HomePage::render(status, [&page](const char *chunk) {
            size_t length = strlen(chunk);
            page.chunks++;
            bool isFixedHeadOrTail = (page.chunks == 1 || std::string(chunk).find("</html>") != std::string::npos);
            if (!isFixedHeadOrTail && length > page.largestDynamicChunk) page.largestDynamicChunk = length;
            page.html += chunk;
        });
        return page;
    }

    bool contains(const Rendered &page, const std::string &text) {
        return page.html.find(text) != std::string::npos;
    }
}

TEST(homepage_shows_the_ascii_banner) {
    Rendered page = render(sampleStatus());

    CHECK(contains(page, "<pre>"));
    CHECK(contains(page, "| |_) |"));
    CHECK(contains(page, "- * -"));
    CHECK(contains(page, "<title>Sparkplug</title>"));
}

TEST(homepage_shows_the_status_it_is_given) {
    Rendered page = render(sampleStatus());

    CHECK(contains(page, "<b>READY</b>"));
    CHECK(contains(page, "3d 4h 12m 9s"));
    CHECK(contains(page, "41.3 C"));
    CHECK(contains(page, "-58 dBm"));
    CHECK(contains(page, "192.168.0.25"));
    CHECK(contains(page, "25-12-2026 09:41:07 PM"));
}

TEST(homepage_links_to_wake_each_os_and_to_shutdown) {
    Rendered page = render(sampleStatus());

    CHECK(contains(page, std::string("href=\"/wake?os=") + OS_NAME_PRIMARY + "\""));
    CHECK(contains(page, std::string("href=\"/wake?os=") + OS_NAME_SECONDARY + "\""));
    CHECK(contains(page, "href=\"/shutdown\""));
}

TEST(homepage_never_offers_hard_power_off) {
    Rendered page = render(sampleStatus());

    CHECK(!contains(page, "hard=true"));
}

TEST(homepage_form_posts_every_setting_to_config) {
    Rendered page = render(sampleStatus());

    CHECK(contains(page, "<form method=post action=/config>"));
    for (const char *key : Settings::KEYS) {
        if (strcmp(key, Settings::SETUP_DONE) == 0) continue;
        CHECK(contains(page, std::string(" name=") + key));
    }
}

TEST(homepage_form_shows_the_current_settings) {
    String error;
    settings.set(Settings::BOOT_WAIT_MS, "23456", error);
    settings.set(Settings::TARGET_IP, "10.1.2.3", error);
    settings.set(Settings::STRATEGY, "hold", error);

    Rendered page = render(sampleStatus());

    CHECK(contains(page, "name=boot_wait_ms value=\"23456\""));
    CHECK(contains(page, "name=target_ip value=\"10.1.2.3\""));
    CHECK(contains(page, "<option selected>hold"));
    CHECK(contains(page, "<option>standard"));
    CHECK(contains(page, "<option>aggressive"));
}

TEST(homepage_can_reset_settings_to_defaults) {
    Rendered page = render(sampleStatus());

    CHECK(contains(page, "<button name=reset value=true>"));
}

TEST(homepage_is_streamed_in_small_pieces) {
    Rendered page = render(sampleStatus());

    CHECK(page.chunks > 15);
    CHECK(page.largestDynamicChunk <= 320);
    CHECK(page.html.size() < 4096);
}

TEST(homepage_for_a_single_os_offers_one_wake_and_hides_boot_menu_settings) {
    String error;
    settings.set(Settings::OS_COUNT, "1", error);

    Rendered page = render(sampleStatus());

    CHECK(contains(page, "href=\"/wake\""));
    CHECK(!contains(page, "/wake?os="));
    CHECK(!contains(page, " name=boot_wait_ms"));
    CHECK(!contains(page, " name=grub_position"));
    CHECK(!contains(page, " name=strategy"));
    CHECK(contains(page, "name=os_count value=\"1\""));
    CHECK(contains(page, " name=target_ip"));
}

TEST(homepage_links_to_setup) {
    Rendered page = render(sampleStatus());

    CHECK(contains(page, "<a href=/setup>"));
}

TEST(homepage_outlines_the_element_that_has_keyboard_focus) {
    CHECK(contains(render(sampleStatus()), ":focus-visible{outline:"));
}

TEST(homepage_without_a_token_has_no_token_fields) {
    Rendered page = render(sampleStatus());

    CHECK(!contains(page, "name=token"));
}

TEST(homepage_with_a_token_asks_for_it_and_sends_it_with_actions_and_settings) {
    HomePageStatus status = sampleStatus();
    status.tokenRequired = true;

    Rendered page = render(status);

    CHECK(contains(page, "<form method=post><p><input type=password name=token"));
    CHECK(contains(page, std::string("<button formaction=\"/wake?os=") + OS_NAME_PRIMARY + "\">"));
    CHECK(contains(page, "<button formaction=\"/shutdown\">"));
    CHECK(!contains(page, "<a href=\"/wake"));
    CHECK(contains(page, "<input id=token type=password name=token>"));
}
