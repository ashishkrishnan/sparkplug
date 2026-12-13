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
};

#endif //ISAFETY_H
