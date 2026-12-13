#ifndef ISAFETY_H
#define ISAFETY_H

/**
 * The checks SystemManager needs before touching the power button.
 */
class ISafety {
public:
    virtual ~ISafety() = default;

    virtual bool isThermalSafe() = 0;

    virtual bool isTargetOnline() = 0;

    /**
     * True when isTargetOnline() comes from hardware (power-sense pin) rather than ping.
     * A frozen PC does not answer ping, so a ping "offline" cannot be trusted for a hard power-off.
     */
    virtual bool isTargetStateReliable() = 0;
};

#endif //ISAFETY_H
