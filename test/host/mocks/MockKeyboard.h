#ifndef MOCKKEYBOARD_H
#define MOCKKEYBOARD_H
#include <vector>
#include "../../../src/boot/keyboard/IKeyboard.h"

class MockKeyboard : public IKeyboard {
public:
    std::vector<uint8_t> pressed;
    int releases = 0;

    void pressKey(uint8_t key) override { pressed.push_back(key); }

    void releaseAll() override { releases++; }

    int count(uint8_t key) const {
        int total = 0;
        for (uint8_t k : pressed) if (k == key) total++;
        return total;
    }
};
#endif //MOCKKEYBOARD_H
