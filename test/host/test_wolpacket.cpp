#include <Arduino.h>
#include <vector>
#include "testing.h"
#include "../../src/wakeonlan/WolPacket.h"

namespace {
    const uint8_t DEVICE_MAC[6] = {0x24, 0x58, 0x7C, 0x01, 0x02, 0x03};
    const uint8_t PRIMARY_SUFFIX = 0xAA;
    const uint8_t SECONDARY_SUFFIX = 0xBB;

    std::vector<uint8_t> magicPacketFor(const uint8_t *mac) {
        std::vector<uint8_t> packet(6, 0xFF);
        for (int repetition = 0; repetition < 16; repetition++) {
            packet.insert(packet.end(), mac, mac + 6);
        }
        return packet;
    }

    std::vector<uint8_t> magicPacketWithLastByte(uint8_t lastByte) {
        uint8_t mac[6];
        memcpy(mac, DEVICE_MAC, 6);
        mac[5] = lastByte;
        return magicPacketFor(mac);
    }

    WolTarget classify(const std::vector<uint8_t> &packet) {
        return WolPacket::classify(packet.data(), packet.size(), DEVICE_MAC, PRIMARY_SUFFIX, SECONDARY_SUFFIX);
    }
}

TEST(wol_packet_for_device_mac_selects_default_boot) {
    CHECK(classify(magicPacketFor(DEVICE_MAC)) == WolTarget::DeviceMac);
}

TEST(wol_packet_for_virtual_macs_selects_the_matching_os) {
    CHECK(classify(magicPacketWithLastByte(PRIMARY_SUFFIX)) == WolTarget::Primary);
    CHECK(classify(magicPacketWithLastByte(SECONDARY_SUFFIX)) == WolTarget::Secondary);
}

TEST(wol_packet_for_another_device_is_ignored) {
    CHECK(classify(magicPacketWithLastByte(0x99)) == WolTarget::None);

    const uint8_t otherVendor[6] = {0x00, 0x11, 0x22, 0x33, 0x44, PRIMARY_SUFFIX};
    CHECK(classify(magicPacketFor(otherVendor)) == WolTarget::None);
}

TEST(wol_packet_that_is_too_short_is_ignored) {
    std::vector<uint8_t> packet = magicPacketFor(DEVICE_MAC);
    packet.pop_back();

    CHECK(classify(packet) == WolTarget::None);
}

TEST(wol_packet_without_sync_header_is_ignored) {
    std::vector<uint8_t> packet = magicPacketFor(DEVICE_MAC);
    packet[5] = 0x00;

    CHECK(classify(packet) == WolTarget::None);
}

TEST(wol_packet_requires_all_sixteen_mac_repetitions_to_match) {
    std::vector<uint8_t> packet = magicPacketFor(DEVICE_MAC);
    packet[packet.size() - 1] ^= 0x01;

    CHECK(classify(packet) == WolTarget::None);
}

TEST(wol_packet_with_trailing_secureon_password_is_accepted) {
    std::vector<uint8_t> packet = magicPacketFor(DEVICE_MAC);
    packet.insert(packet.end(), 6, 0x42);

    CHECK(classify(packet) == WolTarget::DeviceMac);
}

TEST(wol_secureon_password_must_be_present_and_match) {
    const uint8_t password[6] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
    std::vector<uint8_t> packet = magicPacketFor(DEVICE_MAC);

    CHECK(!WolPacket::hasPassword(packet.data(), packet.size(), password));

    packet.insert(packet.end(), password, password + 6);
    CHECK(WolPacket::hasPassword(packet.data(), packet.size(), password));

    packet.back() ^= 0x01;
    CHECK(!WolPacket::hasPassword(packet.data(), packet.size(), password));
}
