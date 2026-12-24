#ifndef CONFIG_ROUTER_H
#define CONFIG_ROUTER_H

#include <WebServer.h>
#include "../../config/Settings.h"
#include "../../logger/EventLogger.h"

class ConfigRouter {
public:
    static void handleGet(WebServer &server) {
        server.send(200, "application/json", toJson());
    }

    static void handlePost(WebServer &server) {
        if (server.arg("reset") == "true") {
            settings.reset();
            Log.log("[Config] Settings reset to defaults");
            respond(server);
            return;
        }

        int given = 0;
        for (const char *key : Settings::KEYS) {
            if (!server.hasArg(key)) continue;
            given++;

            String error;
            if (!settings.validate(key, server.arg(key), error)) {
                server.send(400, "text/plain", error);
                return;
            }
        }

        if (given == 0) {
            server.send(400, "text/plain", "No setting given. See GET /config for the setting names.");
            return;
        }

        for (const char *key : Settings::KEYS) {
            if (!server.hasArg(key)) continue;
            String value = server.arg(key);
            if (value == settings.get(key)) continue;

            String error;
            settings.set(key, value, error);
            Log.log("[Config] " + String(key) + " set to " + value);
        }

        respond(server);
    }

private:
    static void respond(WebServer &server) {
        if (server.arg("from") == "home") {
            server.sendHeader("Location", "/");
            server.send(303, "text/plain", "Saved");
            return;
        }
        server.send(200, "application/json", toJson());
    }

    static String toJson() {
        String json = "{\"settings\": {";
        json += entries(false);
        json += "}, \"defaults\": {";
        json += entries(true);
        json += "}}";
        return json;
    }

    static String entries(bool defaults) {
        String json;
        for (const char *key : Settings::KEYS) {
            if (json.length() > 0) json += ", ";
            String value = defaults ? settings.getDefault(key) : settings.get(key);
            bool isText = (strcmp(key, Settings::STRATEGY) == 0 || strcmp(key, Settings::TARGET_IP) == 0);

            json += "\"" + String(key) + "\": ";
            json += isText ? "\"" + value + "\"" : value;
        }
        return json;
    }
};
#endif
