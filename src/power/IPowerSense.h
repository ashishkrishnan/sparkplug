#ifndef IPOWERSENSE_H
#define IPOWERSENSE_H

/**
 * Hardware ground truth for "is the target PC powered on".
 */
class IPowerSense {
public:
    virtual ~IPowerSense() = default;

    virtual void configure() = 0;

    /** False when no sense pin is wired; callers must fall back to another signal. */
    virtual bool isAvailable() = 0;

    virtual bool isPoweredOn() = 0;
};

#endif //IPOWERSENSE_H
