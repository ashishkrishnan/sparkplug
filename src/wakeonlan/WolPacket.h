#ifndef WOLPACKET_H
#define WOLPACKET_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

/**
 * Which boot target a magic packet asks for.
 */
enum class WolTarget {
    /** Not a magic packet, or not addressed to this device. */
    None,
    /** Addressed to the device's real MAC: boot with default settings. */
    DeviceMac,
    Primary,
    Secondary
};

/**
 * Pure magic-packet parsing, free of network and hardware dependencies.
 *
 * A magic packet is 6 bytes of 0xFF followed by the target MAC repeated 16 times.
 * Anything after those 102 bytes (e.g. a SecureOn password) is ignored.
 */
namespace WolPacket {
    constexpr size_t MAC_LENGTH = 6;
    constexpr size_t MAC_REPETITIONS = 16;
    constexpr size_t MAGIC_PACKET_SIZE = MAC_LENGTH + MAC_LENGTH * MAC_REPETITIONS;

    inline bool isAddressedTo(const uint8_t *packet, size_t length, const uint8_t *mac) {
        if (length < MAGIC_PACKET_SIZE) return false;

        for (size_t i = 0; i < MAC_LENGTH; i++) {
            if (packet[i] != 0xFF) return false;
        }

        for (size_t repetition = 0; repetition < MAC_REPETITIONS; repetition++) {
            const uint8_t *candidate = packet + MAC_LENGTH + repetition * MAC_LENGTH;
            if (memcmp(candidate, mac, MAC_LENGTH) != 0) return false;
        }
        return true;
    }

    constexpr size_t PASSWORD_LENGTH = 6;
    constexpr size_t MAX_PACKET_SIZE = MAGIC_PACKET_SIZE + PASSWORD_LENGTH;

    /** SecureOn: the 6 bytes that follow the 16 MAC repetitions. */
    inline bool hasPassword(const uint8_t *packet, size_t length, const uint8_t *password) {
        if (length < MAX_PACKET_SIZE) return false;
        return memcmp(packet + MAGIC_PACKET_SIZE, password, PASSWORD_LENGTH) == 0;
    }

    /**
     * Virtual MACs are the device MAC with the last byte replaced by a suffix.
     * They win over the real MAC if a suffix happens to equal the real last byte.
     */
    inline WolTarget classify(const uint8_t *packet, size_t length, const uint8_t *deviceMac,
                              uint8_t primarySuffix, uint8_t secondarySuffix) {
        uint8_t mac[MAC_LENGTH];
        memcpy(mac, deviceMac, MAC_LENGTH);

        mac[MAC_LENGTH - 1] = primarySuffix;
        if (isAddressedTo(packet, length, mac)) return WolTarget::Primary;

        mac[MAC_LENGTH - 1] = secondarySuffix;
        if (isAddressedTo(packet, length, mac)) return WolTarget::Secondary;

        if (isAddressedTo(packet, length, deviceMac)) return WolTarget::DeviceMac;

        return WolTarget::None;
    }
}

#endif //WOLPACKET_H
