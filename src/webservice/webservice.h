#ifndef WEBSERVICE_H
#define WEBSERVICE_H
#include <WebServer.h>
#include "../connectivity/connectivity.h"
#include "../boot/keyboard/IKeyboard.h"

class WebService {
private:
    WebServer server;
    Connectivity *_network = nullptr;
    IKeyboard *_keyboard = nullptr;

public:
    WebService();

    void setupWebAPI(Connectivity &network, IKeyboard &keyboard);

    void handleWebAPILoop();

private:
    bool authorized();
};
#endif
