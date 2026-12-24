#include "webservice.h"
#include "../config/config.h"
#include "ApiAuth.h"

#include "routers/HealthRouter.h"
#include "routers/WakeRouter.h"
#include "routers/ShutdownRouter.h"
#include "routers/DebugRouter.h"
#include "routers/StrategiesRouter.h"
#include "routers/ConfigRouter.h"
#include "routers/HomeRouter.h"
#include "routers/StatusRouter.h"
#include "routers/RestartRouter.h"

WebService::WebService() : server(HTTP_PORT) {
}

void WebService::setupWebAPI(Connectivity &network, IKeyboard &keyboard) {
    _network = &network;
    _keyboard = &keyboard;

    Log.log("[Webservice] WebService Starting");

    server.on("/", HTTP_GET, [this]() {
        HomeRouter::handle(server, *_network);
    });

    server.on("/setup", HTTP_GET, [this]() {
        HomeRouter::handleSetup(server);
    });

    server.on("/config", HTTP_GET, [this]() {
        ConfigRouter::handleGet(server);
    });

    server.on("/config", HTTP_POST, [this]() {
        if (!authorized()) return;
        ConfigRouter::handlePost(server);
    });

    server.on("/status", HTTP_GET, [this]() {
        StatusRouter::handle(server);
    });

    server.on("/health", HTTP_GET, [this]() {
        HealthRouter::handle(server, *_network);
    });

    server.on("/wake", HTTP_ANY, [this]() {
        if (!authorized()) return;
        WakeRouter::handle(server);
    });

    server.on("/shutdown", HTTP_ANY, [this]() {
        if (!authorized()) return;
        ShutdownRouter::handle(server);
    });

    server.on("/restart", HTTP_ANY, [this]() {
        if (!authorized()) return;
        RestartRouter::handle(server);
    });

    server.on("/strategies", HTTP_GET, [this]() {
        StrategiesRouter::handle(server);
    });

    server.on("/debug/type", HTTP_GET, [this]() {
        if (!authorized()) return;
        DebugRouter::handleType(server, *_keyboard);
    });

    server.on("/logs", HTTP_GET, [this]() {
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/plain", "");
        Log.dumpLogs(server.client());
        server.client().stop();
    });

    static const char *collectedHeaders[] = {"Authorization"};
    server.collectHeaders(collectedHeaders, 1);
    server.begin();
    Log.log("[WebService] Service Ready!");
}

bool WebService::authorized() {
    if (ApiAuth::isAuthorized(API_TOKEN, server.header("Authorization"), server.arg("token"))) return true;

    server.sendHeader("WWW-Authenticate", "Bearer");
    server.send(401, "text/plain", "Unauthorized. Send the API token as 'Authorization: Bearer <token>' or as a token parameter.");
    return false;
}

void WebService::handleWebAPILoop() {
    server.handleClient();
}
