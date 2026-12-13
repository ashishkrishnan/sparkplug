#ifndef BOOTSTRATEGY_H
#define BOOTSTRATEGY_H

#include <stddef.h>
#include <string.h>

/**
 * The boot strategies accepted by /wake?strategy=... and DEFAULT_BOOT_STRATEGY.
 * This table is the single list of them: Boot compares against these names and
 * /strategies publishes it. Descriptions go into JSON as-is, so keep them free of quotes.
 */
namespace BootStrategy {
    constexpr const char *STANDARD = "standard";
    constexpr const char *AGGRESSIVE = "aggressive";
    constexpr const char *HOLD = "hold";

    struct Info {
        const char *name;
        const char *description;
    };

    constexpr Info ALL[] = {
        {STANDARD,
         "Waits for the boot menu, then selects the OS."},
        {AGGRESSIVE,
         "Like standard, but taps Shift every 2 seconds while waiting. "
         "For motherboards that ignore the keyboard during POST."},
        {HOLD,
         "Like standard, but taps Home every 2 seconds while waiting, so the boot menu countdown stops "
         "as soon as the menu appears, then selects from the top entry. "
         "For boot menus with varying timing or a remembered last entry."},
    };

    constexpr size_t COUNT = sizeof(ALL) / sizeof(ALL[0]);

    inline bool isKnown(const char *name) {
        for (const Info &strategy : ALL) {
            if (strcmp(strategy.name, name) == 0) return true;
        }
        return false;
    }
}

#endif //BOOTSTRATEGY_H
