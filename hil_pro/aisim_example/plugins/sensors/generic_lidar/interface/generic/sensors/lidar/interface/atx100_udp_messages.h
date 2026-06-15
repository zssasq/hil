#pragma once

#include <cstdint>
#include <cstring>

namespace generic::sensors::lidar::interface {

constexpr uint8_t ATX100_CHANNEL_NUM = 100;
constexpr uint8_t ATX100_BLOCK_NUM = 2;
constexpr uint8_t ATX100_DIS_UNIT = 5;

inline uint16_t ToBE16(uint16_t val) {
    return static_cast<uint16_t>((val >> 8) | (val << 8));
}

inline uint32_t ToBE32(uint32_t val) {
    return ((val >> 24) & 0x000000FFu) |
           ((val >> 8)  & 0x0000FF00u) |
           ((val << 8)  & 0x00FF0000u) |
           ((val << 24) & 0xFF000000u);
}

#pragma pack(push, 1)

struct ATX100_PacketHeader {
    uint8_t start_flag_1 = 0xEE;
    uint8_t start_flag_2 = 0xFF;
    uint8_t protocol_version_major = 0x04;
    uint8_t protocol_version_minor = 0x07;
    uint8_t reserved[2] = {0, 0};
};

struct ATX100_DataHeader {
    uint8_t channel_num = ATX100_CHANNEL_NUM;
    uint8_t block_num = ATX100_BLOCK_NUM;
    uint8_t reserved1 = 0x01;
    uint8_t dis_unit = ATX100_DIS_UNIT;
    uint8_t reserved2[2] = {0x02, 0x19};
};

struct ATX100_ChannelData {
    uint16_t distance = 0;
    uint8_t reflectivity = 0;
    uint8_t reserved = 0;
};

struct ATX100_DataBlock {
    uint16_t azimuth = 0;
    uint8_t reserved = 0;
    ATX100_ChannelData channels[ATX100_CHANNEL_NUM];
};

struct ATX100_DataBody {
    ATX100_DataBlock block1;
    ATX100_DataBlock block2;
    uint32_t crc = 0;
};

struct ATX100_DataTail {
    uint8_t reserved1[10] = {0};
    uint8_t parity_flag = 0;
    uint8_t reserved2[7] = {0};
    int16_t motor_speed = 0;
    uint32_t timestamp = 0;
    uint8_t return_mode = 0x37;
    uint8_t factory_info = 0x42;
    uint8_t date_time[6] = {0};
    uint32_t udp_sequence = 0;
};

struct ATX100_E2EHeader {
    uint16_t length = 0;
    uint16_t counter = 0;
    uint32_t data_id = 0;
    uint32_t crc = 0;
};

struct ATX100_NetworkSecurity {
    uint8_t reserved[32] = {0};
};

struct ATX100_UDPPacket {
    ATX100_PacketHeader header;
    ATX100_DataHeader data_header;
    ATX100_DataBody data_body;
    ATX100_DataTail data_tail;
    ATX100_E2EHeader e2e_header;
    ATX100_NetworkSecurity network_security;

    void setE2ELength() {
        e2e_header.length = ToBE16(static_cast<uint16_t>(sizeof(ATX100_UDPPacket)));
    }

    void setE2ECounter(uint16_t cnt) {
        e2e_header.counter = ToBE16(cnt);
    }

    void setE2EDataID() {
        e2e_header.data_id = ToBE32(0x0000EFFEu);
    }
};

#pragma pack(pop)

static_assert(sizeof(ATX100_UDPPacket) == 902, "ATX100_UDPPacket size mismatch!");

} // namespace generic::sensors::lidar::interface
