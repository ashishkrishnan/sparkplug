#ifndef HOME_PAGE_H
#define HOME_PAGE_H

#include <Arduino.h>
#include "PageChrome.h"
#include "../config/Settings.h"
#include "../boot/BootStrategy.h"

struct HomePageStatus {
    String state;
    String uptime;
    String temperature;
    String wifiSignal;
    String ipAddress;
    String time;
};

class HomePage {
public:
    template<typename Emit>
    static void render(const HomePageStatus &status, Emit emit) {
        emit(PageChrome::HEAD);
        emit("<p>-=[ pc controller // esp32-s3 ]=-</p><fieldset><legend>status</legend><table>");

        row(emit, "state", "<b>" + status.state + "</b>");
        row(emit, "uptime", status.uptime);
        row(emit, "temp", status.temperature);
        row(emit, "wifi", status.wifiSignal);
        row(emit, "ip", status.ipAddress);
        row(emit, "time", status.time);

        emit("</table></fieldset><fieldset><legend>actions</legend>");
        if (settings.isDualBoot()) {
            action(emit, String("/wake?os=") + OS_NAME_PRIMARY, String("wake ") + OS_NAME_PRIMARY);
            action(emit, String("/wake?os=") + OS_NAME_SECONDARY, String("wake ") + OS_NAME_SECONDARY);
        } else {
            action(emit, "/wake", "wake");
        }
        action(emit, "/shutdown", "shutdown");

        emit("</fieldset><fieldset><legend>settings</legend>"
             "<form id=r method=post action=/config><input type=hidden name=from value=home>"
             "<input type=hidden name=reset value=true></form>"
             "<form method=post action=/config><input type=hidden name=from value=home><table>");
        field(emit, Settings::OS_COUNT, "operating systems (1 or 2)");
        if (settings.isDualBoot()) {
            field(emit, Settings::BOOT_WAIT_MS, "boot menu wait (ms)");
            field(emit, Settings::GRUB_POSITION, "secondary os position");
            strategyField(emit);
        }
        field(emit, Settings::TARGET_IP, "target pc ip");
        field(emit, Settings::COOLDOWN_S, "cooldown (s)");
        field(emit, Settings::HARD_OFF_MS, "hard power-off hold (ms)");

        emit(TAIL);
    }

private:
    static constexpr const char *TAIL =
        "</table><p><button>[ save ]</button><button form=r>[ reset to defaults ]</button></p></form></fieldset>"
        "<p>$ <a href=/health>health</a><a href=/logs>logs</a>"
        "<a href=/strategies>strategies</a><a href=/config>config</a><a href=/setup>setup</a></p>"
        "</html>";

    template<typename Emit>
    static void row(Emit &emit, const char *label, const String &value) {
        emit(("<tr><td>" + String(label) + "<td>" + value).c_str());
    }

    template<typename Emit>
    static void action(Emit &emit, const String &url, const String &label) {
        emit(("<a href=\"" + url + "\">[ " + label + " ]</a>").c_str());
    }

    template<typename Emit>
    static void field(Emit &emit, const char *key, const char *label) {
        emit(("<tr><td><label for=" + String(key) + ">" + label + "</label><td><input id=" + String(key) +
              " name=" + String(key) + " value=\"" + settings.get(key) + "\">").c_str());
    }

    template<typename Emit>
    static void strategyField(Emit &emit) {
        const char *key = Settings::STRATEGY;
        emit(("<tr><td><label for=" + String(key) + ">default strategy</label><td><select id=" + String(key) +
              " name=" + String(key) + ">").c_str());
        for (const BootStrategy::Info &strategy : BootStrategy::ALL) {
            bool selected = (settings.defaultStrategy() == strategy.name);
            emit((String(selected ? "<option selected>" : "<option>") + strategy.name).c_str());
        }
        emit("</select>");
    }
};

#endif //HOME_PAGE_H
