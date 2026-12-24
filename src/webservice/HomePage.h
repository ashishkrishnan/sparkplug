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
    bool tokenRequired = false;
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
        bool token = status.tokenRequired;
        if (token) emit("<form method=post><p><input type=password name=token placeholder=\"api token\"></p>");
        if (settings.isDualBoot()) {
            action(emit, token, String("/wake?os=") + OS_NAME_PRIMARY, String("wake ") + OS_NAME_PRIMARY);
            action(emit, token, String("/wake?os=") + OS_NAME_SECONDARY, String("wake ") + OS_NAME_SECONDARY);
        } else {
            action(emit, token, "/wake", "wake");
        }
        action(emit, token, "/shutdown", "shutdown");
        if (token) emit("</form>");

        emit("</fieldset><fieldset><legend>settings</legend>"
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
        if (token) emit("<tr><td><label for=token>api token<td><input id=token type=password name=token>");

        emit(TAIL);
    }

private:
    static constexpr const char *TAIL =
        "</table><p><button>[ save ]</button><button name=reset value=true>[ reset to defaults ]</button></p></form></fieldset>"
        "<p>$ <a href=/health>health</a><a href=/logs>logs</a>"
        "<a href=/strategies>strategies</a><a href=/config>config</a><a href=/setup>setup</a></p>"
        "</html>";

    template<typename Emit>
    static void row(Emit &emit, const char *label, const String &value) {
        emit(("<tr><td>" + String(label) + "<td>" + value).c_str());
    }

    template<typename Emit>
    static void action(Emit &emit, bool asButton, const String &url, const String &label) {
        if (asButton) {
            emit(("<button formaction=\"" + url + "\">[ " + label + " ]</button>").c_str());
            return;
        }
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
