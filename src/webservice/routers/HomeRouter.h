#ifndef HOME_ROUTER_H
#define HOME_ROUTER_H

#include <WebServer.h>
#include "../../config/Settings.h"
#include "../../boot/BootStrategy.h"
#include "../../connectivity/connectivity.h"
#include "../../core/systemmanager.h"
#include "../../system/systeminfo.h"
#include "../../time/timeprovider.h"

class HomeRouter {
public:
    static void handle(WebServer &server, Connectivity &network) {
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/html; charset=utf-8", "");

        send(server, PAGE_HEAD);

        row(server, "Sparkplug", stateText());
        row(server, "Uptime", system_info.getUptime());
        row(server, "Temperature", String(system_info.getInternalTemp(), 1) + " &deg;C");
        row(server, "WiFi signal", String(network.getWifiSignalStrength()) + " dBm");
        row(server, "IP address", network.getIpAddress());
        row(server, "Time", time_provider.getFormattedTime());

        send(server, "</table><h2>Actions</h2><p>");
        action(server, String("/wake?os=") + OS_NAME_PRIMARY, String("Wake ") + OS_NAME_PRIMARY);
        action(server, String("/wake?os=") + OS_NAME_SECONDARY, String("Wake ") + OS_NAME_SECONDARY);
        action(server, "/shutdown", "Shutdown");

        send(server, "</p><h2>Settings</h2><form method=post action=/config>"
                     "<input type=hidden name=from value=home><table>");
        numberField(server, Settings::BOOT_WAIT_MS, "Boot menu wait (ms)");
        numberField(server, Settings::GRUB_POSITION, "Secondary OS position in boot menu");
        strategyField(server);
        textField(server, Settings::TARGET_IP, "Target PC IP address");
        numberField(server, Settings::COOLDOWN_S, "Cooldown (seconds)");
        numberField(server, Settings::HARD_OFF_MS, "Hard power-off hold (ms)");

        send(server, PAGE_TAIL);
        server.sendContent("");
    }

private:
    static constexpr const char *PAGE_HEAD =
        "<!doctype html><html lang=en><meta charset=utf-8>"
        "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
        "<title>Sparkplug</title>"
        "<style>"
        "body{font:16px system-ui,sans-serif;max-width:36em;margin:1em auto;padding:0 1em}"
        "td{padding:.25em 1em .25em 0}input,select{width:10em;font:inherit}"
        "a.b,button{display:inline-block;margin:0 .5em .5em 0;padding:.4em .8em;border:1px solid;"
        "border-radius:.3em;background:none;color:inherit;font:inherit;text-decoration:none;cursor:pointer}"
        "@media(prefers-color-scheme:dark){body{background:#111;color:#ddd}a{color:#8bf}}"
        "</style>"
        "<h1>Sparkplug</h1><table>";

    static constexpr const char *PAGE_TAIL =
        "</table><p><button>Save</button></p></form>"
        "<form method=post action=/config><input type=hidden name=from value=home>"
        "<input type=hidden name=reset value=true><button>Reset settings to defaults</button></form>"
        "<p><a href=/health>Health</a> &middot; <a href=/logs>Logs</a> &middot; "
        "<a href=/strategies>Strategies</a> &middot; <a href=/config>Settings as JSON</a></p>"
        "</html>";

    static void send(WebServer &server, const char *text) {
        server.sendContent(text, strlen(text));
    }

    static String stateText() {
        if (system_manager.isBusy()) return "Busy (sequence in progress)";
        long remaining = system_manager.getCoolDownRemaining();
        if (remaining > 0) return "Cooling down (" + String(remaining) + "s)";
        return "Ready";
    }

    static void row(WebServer &server, const char *label, const String &value) {
        server.sendContent("<tr><td>" + String(label) + "<td>" + value);
    }

    static void action(WebServer &server, const String &url, const String &label) {
        server.sendContent("<a class=b href=\"" + url + "\">" + label + "</a>");
    }

    static void numberField(WebServer &server, const char *key, const char *label) {
        field(server, key, label, "inputmode=numeric");
    }

    static void textField(WebServer &server, const char *key, const char *label) {
        field(server, key, label, "");
    }

    static void field(WebServer &server, const char *key, const char *label, const char *attributes) {
        server.sendContent("<tr><td><label for=" + String(key) + ">" + label + "</label><td><input id=" +
                           String(key) + " name=" + String(key) + " value=\"" + settings.get(key) + "\" " +
                           attributes + ">");
    }

    static void strategyField(WebServer &server) {
        const char *key = Settings::STRATEGY;
        server.sendContent("<tr><td><label for=" + String(key) + ">Default boot strategy</label><td><select id=" +
                           String(key) + " name=" + String(key) + ">");
        for (const BootStrategy::Info &strategy : BootStrategy::ALL) {
            bool selected = (settings.defaultStrategy() == strategy.name);
            server.sendContent("<option" + String(selected ? " selected>" : ">") + strategy.name);
        }
        send(server, "</select>");
    }
};
#endif
