#ifndef SETUP_PAGE_H
#define SETUP_PAGE_H

#include <Arduino.h>
#include "PageChrome.h"
#include "../config/Settings.h"

class SetupPage {
public:
    template<typename Emit>
    static void render(Emit emit, bool tokenRequired = false) {
        emit(PageChrome::HEAD);
        emit("<p>-=[ first-time setup ]=-</p>"
             "<form method=post action=/config><input type=hidden name=from value=home>"
             "<input type=hidden name=setup_done value=true>"
             "<fieldset><legend>[1/3] operating systems</legend>"
             "<p>How many operating systems does the target PC boot?</p>");
        choice(emit, "1", "one - sparkplug only presses the power button");
        choice(emit, "2", "two - sparkplug also picks the os in the boot menu, as a usb keyboard");

        emit("</fieldset><fieldset><legend>[2/3] target pc</legend>"
             "<p>Sparkplug pings this address to tell whether the PC is on. "
             "Reserve it in your router so it never changes.</p><table>");
        field(emit, Settings::TARGET_IP, "ip address");

        emit("</table></fieldset><fieldset><legend>[3/3] boot menu</legend>"
             "<p>Only needed for two operating systems. Skip it otherwise.</p><table>");
        field(emit, Settings::GRUB_POSITION, (String("position of ") + OS_NAME_SECONDARY + " (top entry is 1)").c_str());
        field(emit, Settings::BOOT_WAIT_MS, "power-on until the menu shows (ms)");
        emit("</table><p>Keyboard check: with the boot menu on screen, "
             "<a href=\"/debug/type?key=down\" target=_blank>[ press down ]</a> should move the selection.</p>"
             "</fieldset>");
        if (tokenRequired) {
            emit("<p><label for=token>api token </label><input id=token type=password name=token></p>");
        }
        emit("<p><button>[ finish setup ]</button></p></form></html>");
    }

private:
    template<typename Emit>
    static void choice(Emit &emit, const char *count, const char *label) {
        bool checked = (settings.get(Settings::OS_COUNT) == count);
        emit(("<p><label><input type=radio name=os_count value=" + String(count) + (checked ? " checked>" : ">") +
              label + "</label></p>").c_str());
    }

    template<typename Emit>
    static void field(Emit &emit, const char *key, const char *label) {
        emit(("<tr><td><label for=" + String(key) + ">" + label + "</label><td><input id=" + String(key) +
              " name=" + String(key) + " value=\"" + settings.get(key) + "\">").c_str());
    }
};

#endif //SETUP_PAGE_H
