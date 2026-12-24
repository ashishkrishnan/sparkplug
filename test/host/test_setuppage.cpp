#include <Arduino.h>
#include <string>
#include "testing.h"
#include "../../src/webservice/SetupPage.h"

namespace {
    std::string renderSetup() {
        std::string html;
        SetupPage::render([&html](const char *chunk) { html += chunk; });
        return html;
    }

    bool contains(const std::string &html, const std::string &text) {
        return html.find(text) != std::string::npos;
    }
}

TEST(setup_page_shows_the_banner_and_three_numbered_steps) {
    std::string html = renderSetup();

    CHECK(contains(html, "| |_) |"));
    CHECK(contains(html, "first-time setup"));
    CHECK(contains(html, "[1/3] operating systems"));
    CHECK(contains(html, "[2/3] target pc"));
    CHECK(contains(html, "[3/3] boot menu"));
}

TEST(setup_page_asks_for_one_or_two_operating_systems) {
    std::string html = renderSetup();

    CHECK(contains(html, "type=radio name=os_count value=1>"));
    CHECK(contains(html, "type=radio name=os_count value=2 checked>"));
}

TEST(setup_page_preselects_the_current_number_of_operating_systems) {
    String error;
    settings.set(Settings::OS_COUNT, "1", error);

    std::string html = renderSetup();

    CHECK(contains(html, "name=os_count value=1 checked>"));
    CHECK(contains(html, "name=os_count value=2>"));
}

TEST(setup_page_asks_for_the_target_ip_and_boot_menu_details) {
    String error;
    settings.set(Settings::TARGET_IP, "10.9.8.7", error);

    std::string html = renderSetup();

    CHECK(contains(html, "name=target_ip value=\"10.9.8.7\""));
    CHECK(contains(html, " name=grub_position"));
    CHECK(contains(html, " name=boot_wait_ms"));
    CHECK(contains(html, std::string("position of ") + OS_NAME_SECONDARY));
}

TEST(setup_page_offers_a_keyboard_check) {
    CHECK(contains(renderSetup(), "href=\"/debug/type?key=down\""));
}

TEST(setup_page_saves_to_config_and_marks_setup_as_done) {
    std::string html = renderSetup();

    CHECK(contains(html, "<form method=post action=/config>"));
    CHECK(contains(html, "name=setup_done value=true"));
    CHECK(contains(html, "name=from value=home"));
}

TEST(setup_page_is_small) {
    CHECK(renderSetup().size() < 4096);
}

TEST(setup_page_outlines_the_element_that_has_keyboard_focus) {
    CHECK(contains(renderSetup(), ":focus-visible{outline:"));
}

TEST(setup_page_asks_for_the_token_only_when_one_is_required) {
    std::string withToken;
    SetupPage::render([&withToken](const char *chunk) { withToken += chunk; }, true);

    CHECK(contains(withToken, "type=password name=token"));
    CHECK(!contains(renderSetup(), "name=token"));
}
