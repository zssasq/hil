#include "components/can_base_component.h"

namespace hil {
namespace components {

// clang-format off
unsigned char crc8_lut[256] = {
    0x00,0x1D,0x3A,0x27,0x74,0x69,0x4E,0x53,0xE8,0xF5,
    0xD2,0xCF,0x9C,0x81,0xA6,0xBB,0xCD,0xD0,0xF7,0xEA,
    0xB9,0xA4,0x83,0x9E,0x25,0x38,0x1F,0x02,0x51,0x4C,
    0x6B,0x76,0x87,0x9A,0xBD,0xA0,0xF3,0xEE,0xC9,0xD4,
    0x6F,0x72,0x55,0x48,0x1B,0x06,0x21,0x3C,0x4A,0x57,
    0x70,0x6D,0x3E,0x23,0x04,0x19,0xA2,0xBF,0x98,0x85,
    0xD6,0xCB,0xEC,0xF1,0x13,0x0E,0x29,0x34,0x67,0x7A,
    0x5D,0x40,0xFB,0xE6,0xC1,0xDC,0x8F,0x92,0xB5,0xA8,
    0xDE,0xC3,0xE4,0xF9,0xAA,0xB7,0x90,0x8D,0x36,0x2B,
    0x0C,0x11,0x42,0x5F,0x78,0x65,0x94,0x89,0xAE,0xB3,
    0xE0,0xFD,0xDA,0xC7,0x7C,0x61,0x46,0x5B,0x08,0x15,
    0x32,0x2F,0x59,0x44,0x63,0x7E,0x2D,0x30,0x17,0x0A,
    0xB1,0xAC,0x8B,0x96,0xC5,0xD8,0xFF,0xE2,0x26,0x3B,
    0x1C,0x01,0x52,0x4F,0x68,0x75,0xCE,0xD3,0xF4,0xE9,
    0xBA,0xA7,0x80,0x9D,0xEB,0xF6,0xD1,0xCC,0x9F,0x82,
    0xA5,0xB8,0x03,0x1E,0x39,0x24,0x77,0x6A,0x4D,0x50,
    0xA1,0xBC,0x9B,0x86,0xD5,0xC8,0xEF,0xF2,0x49,0x54,
    0x73,0x6E,0x3D,0x20,0x07,0x1A,0x6C,0x71,0x56,0x4B,
    0x18,0x05,0x22,0x3F,0x84,0x99,0xBE,0xA3,0xF0,0xED,
    0xCA,0xD7,0x35,0x28,0x0F,0x12,0x41,0x5C,0x7B,0x66,
    0xDD,0xC0,0xE7,0xFA,0xA9,0xB4,0x93,0x8E,0xF8,0xE5,
    0xC2,0xDF,0x8C,0x91,0xB6,0xAB,0x10,0x0D,0x2A,0x37,
    0x64,0x79,0x5E,0x43,0xB2,0xAF,0x88,0x95,0xC6,0xDB,
    0xFC,0xE1,0x5A,0x47,0x60,0x7D,0x2E,0x33,0x14,0x09,
    0x7F,0x62,0x45,0x58,0x0B,0x16,0x31,0x2C,0x97,0x8A,
    0xAD,0xB0,0xE3,0xFE,0xD9,0xC4,
};
// clang-format on

std::unordered_map<std::string, std::vector<int>> DataID_dict = {
    {"ACU_2", {0x0001}},
    {"ACU_3", {0x0002}},
    {"EPB_R_1", {0x002B, 0x002C}},
    {"EPS_1", {0x002E}},
    {"EPS_3", {0x002F}},
    {"EPS_4", {0x0030, 0x0031, 0x0032, 0x0033, 0x0034}},
    {"ONEBOX_1", {0x0049, 0x004A}},
    {"ONEBOX_2_G", {0x007A}},
    {"ONEBOX_3", {0x004D, 0x004E, 0x004F, 0x0050}},
    {"ONEBOX_4", {0x0051, 0x0052, 0x0053, 0x0054}},
    {"ONEBOX_5", {0x0055}},
    {"SAS_1", {0x0035}},
    {"VCU_1_G", {0x005C}},
    {"VCU_2_G", {0x005D}},
    {"VCU_ADCC_12", {0x006D, 0x006E, 0x006F}},
    {"VCU_COM_10", {0x0068}},
    {"VCU_ONEBOX_11", {0x0069, 0x006A, 0x006B, 0x006C}},
    {"FLZCU_1", {0x0036}},
    {"FLZCU_2", {0x00A0}},
    {"FLZCU_12", {0x009B}},
    {"RZCU_2", {0x003B}},
    {"FRZCU_1", {0x003A}},
};

unsigned char crc8_sae_j1850(unsigned char msg[],
    size_t                                 msg_size,
    const std::string&                     message_name,
    size_t                                 i) {
    unsigned char crc = 0x00;
    // 获取 DATA_ID 高低位值
    int           data_id   = DataID_dict[message_name][i];
    unsigned char data_id_l = (data_id >> 8) & 0xFF;
    unsigned char data_id_h = data_id & 0xFF;
    crc                     = crc8_lut[crc ^ data_id_h];
    crc                     = crc8_lut[crc ^ data_id_l];
    // 获取 pdata，假设 pdata 是从 msg[8 * i + 1] 开始的8个字节
    unsigned char pdata[8];
    for (size_t j = 0; j < 8; ++j) {
        pdata[j] = msg[8 * i + j];  // 假设 pdata 是 msg 的一部分
    }
    // 循环计算 CRC
    for (size_t j = 1; j < 8; ++j) {
        crc = crc8_lut[crc ^ pdata[j]];
    }
    msg[8 * i] = crc;  // 将 CRC 存回 msg 的相应位置
    return crc;
}

unsigned char crc8_sae_j1850_general(
    unsigned char msg[], size_t msg_size, const std::string& message_name) {
    unsigned char last_crc = 0;
    for (size_t i = 0; i < msg_size / 8; i++) {
        last_crc = crc8_sae_j1850(msg, 8, message_name, i);
    }
    return last_crc;
}

void counter_step_forward(unsigned int* cntr) {
    (*cntr)++;
    if (*cntr > 14) {
        *cntr = 0;
    }
}

bool CANComponent::OnInit() {
    context_->CreateSubscriber<assv::VehicleMessage>(
        "/vehicle_sensor/vehicle_sensor",
        [=](std::shared_ptr<assv::VehicleMessage> msg) {
            vehicle_data_ = msg;
        });
    can_init(can_data);
    return true;
}

bool CANComponent::OnTick(uint64_t nano_ts) {
    LOG(INFO) << "Ontick GUI level";
    return true;
}

void CANComponent::can_init_data(std::shared_ptr<CanData>& can_data) {
    LOG(INFO) << "virtual can init data @ can base component";
}

void CANComponent::can_init_handles(std::shared_ptr<CanData>& can_data) {
    KvaDbStatus     status_db = kvaDbOK;
    KvaDbHnd        hnd_db    = nullptr;
    KvaDbMessageHnd hnd_db_msg;
    KvaDbSignalHnd  hnd_db_sig;
    char*           errstr;
    char            dbcfilename[256];
    unsigned int    buflen = 128;
    // char            signame[256];
    char prefix[256] = "./data/";
    strcpy(dbcfilename, can_data->dbc_file_name.c_str());
    strcat(prefix, dbcfilename);

    status_db = kvaDbOpen(&hnd_db);
    status_db = kvaDbReadFile(hnd_db, prefix);
    if (status_db == kvaDbErr_DbFileOpen) {
        printf("Could not open the file '%s'.\n", dbcfilename);
    } else if (status_db == kvaDbErr_DbFileParse) {
        printf("Could not parse the file '%s'.\n", dbcfilename);
        errstr    = (char*)malloc(buflen * sizeof(char));
        status_db = kvaDbGetLastParseError(errstr, &buflen);
        // If the array is too short, adjust it and try anew
        if (status_db == kvaDbErr_BufferSize) {
            free(errstr);
            errstr    = (char*)malloc(buflen * sizeof(char));
            status_db = kvaDbGetLastParseError(errstr, &buflen);
        }
        printf("%s", errstr);
        free(errstr);
    }
    can_data->hnd_db = hnd_db;

    // get message handler for tx message
    for (auto& msginfo : can_data->messages_tx) {
        status_db = kvaDbGetMsgById(hnd_db, msginfo.first, &hnd_db_msg);
        can_data->messages_tx[msginfo.first].hnd_db_msg = hnd_db_msg;

        for (auto& siginfo : can_data->messages_tx[msginfo.first].signals) {
            // get signal handler
            char local_signame[256];
            strcpy(local_signame, siginfo.first.c_str());
            status_db =
                kvaDbGetSignalByName(hnd_db_msg, local_signame, &hnd_db_sig);
            can_data->messages_tx[msginfo.first]
                .signals[local_signame]
                .hnd_db_sig = hnd_db_sig;
        }
    }
    // get message handler for tx message
    for (auto& msginfo : can_data->messages_rx) {
        status_db = kvaDbGetMsgById(hnd_db, msginfo.first, &hnd_db_msg);
        can_data->messages_rx[msginfo.first].hnd_db_msg = hnd_db_msg;

        for (auto& siginfo : can_data->messages_rx[msginfo.first].signals) {
            // get signal handler
            char local_signame[256];
            strcpy(local_signame, siginfo.first.c_str());
            status_db =
                kvaDbGetSignalByName(hnd_db_msg, local_signame, &hnd_db_sig);
            can_data->messages_rx[msginfo.first]
                .signals[local_signame]
                .hnd_db_sig = hnd_db_sig;
        }
    }
}

void CANComponent::can_init(std::shared_ptr<CanData>& can_data) {
    LOG(INFO) << "can_init_data";
    can_init_data(can_data);
    LOG(INFO) << "can_init_handles";
    can_init_handles(can_data);
    // init can handler read
    if (can_data->messages_rx.size() > 0) {
        //
        canInitializeLibrary();

        can_data->hnd_can_read =
            canOpenChannel(can_data->channel, canOPEN_CAN_FD);

        if (can_data->hnd_can_read < 0) {
            can_data->hnd_can_read =
                canOpenChannel(can_data->channel, canOPEN_ACCEPT_VIRTUAL);
            can_data->isVirtual = true;
        } else {
            canSetBusParams(
                can_data->hnd_can_read, canFD_BITRATE_500K_80P, 0, 0, 0, 0, 0);
            canSetBusParamsFd(
                can_data->hnd_can_read, canFD_BITRATE_2M_80P, 0, 0, 0);
            canSetBusOutputControl(can_data->hnd_can_read, canDRIVER_NORMAL);
            canBusOn(can_data->hnd_can_read);
            printf("[CanBus %d] Reading Data... \n", can_data->channel);
        }
    } else {
        printf("[CanBus %d] DATABASE EMPTY, NOT Reading Data... \n",
            can_data->channel);
    }
    // init can handler read
    if (can_data->messages_tx.size() > 0) {
        //
        canInitializeLibrary();
        can_data->hnd_can_write =
            canOpenChannel(can_data->channel, canOPEN_CAN_FD);
        if (can_data->hnd_can_write < 0) {
            can_data->hnd_can_write =
                canOpenChannel(can_data->channel, canOPEN_ACCEPT_VIRTUAL);
            can_data->isVirtual = true;
        } else {
            canSetBusParams(
                can_data->hnd_can_read, canFD_BITRATE_500K_80P, 0, 0, 0, 0, 0);
            canSetBusParamsFd(
                can_data->hnd_can_write, canFD_BITRATE_2M_80P, 0, 0, 0);
            canSetBusOutputControl(can_data->hnd_can_write, canDRIVER_NORMAL);
            canBusOn(can_data->hnd_can_write);
            printf("[CanBus %d] Writing Data... \n", can_data->channel);
        }
    } else {
        printf("[CanBus %d] DATABASE EMPTY, NOT Writing Data... \n",
            can_data->channel);
    }
}

int CANComponent::can_read(
    std::shared_ptr<CanData>& candata, std::mutex* mtx_can_read) {
    KvaDbStatus status_db  = kvaDbOK;
    canStatus   status_can = canOK;
    // canHandle       hnd_can;

    // canInitializeLibrary();
    // hnd_can = canOpenChannel(candata->channel, canOPEN_CAN_FD);
    // if (hnd_can < 0) {
    //   char msg[64];
    //   canGetErrorText((canStatus)hnd_can, msg, sizeof(msg));
    //   // fprintf(stderr, "canOpenChannel failed (%s), try to get channel: %d,
    //   get handle value: %d\n", msg, candata->channel, hnd_can);
    //   printf("canOpenChannel failed (%s), try to get channel: %d, get handle
    //   value: %d\n", msg, candata->channel, hnd_can); while(true) {
    //     printf("[CanBus %d] (R) Sleeping... \n",candata->channel);
    //     std::this_thread::sleep_for(std::chrono::seconds(30));
    //   }
    //   std::terminate();
    //   // exit(1);
    // }
    // canSetBusParamsFd(hnd_can, canFD_BITRATE_2M_80P, 15, 4, 3);
    // canSetBusOutputControl(hnd_can, canDRIVER_NORMAL);
    // canBusOn(hnd_can);
    // printf("[CanBus %d] Reading Data... \n",candata->channel);

    // do {
    // std::this_thread::sleep_for(std::chrono::milliseconds(BASE_PERIOD/2));
    long          id;
    unsigned char msg[128];
    unsigned int  dlc;
    unsigned int  flag;
    unsigned long time;

    status_can = canReadWait(can_data->hnd_can_read, &id, &msg, &dlc, &flag,
        &time, 10);  // 0xFFFFFFFF
    if (status_can == canOK) {
        char*        can_std;
        unsigned int i;
        if (flag & canMSG_ERROR_FRAME) {
            printf("ERROR FRAME flags:0x%x time:%lu\n", flag, time);
            return 1;
            // exit(1);
        }
        std::lock_guard<std::mutex> lock(*mtx_can_read);
        auto                        rx_it = candata->messages_rx.find(id);
        if (rx_it != candata->messages_rx.end()) {
            LOG(INFO) << "Updating signals for message ID " << id
                      << " in messages_rx:";
            for (auto& signal_info : rx_it->second.signals) {
                double signalValue = 1.0;
                size_t signallen   = dlc;
                status_db =
                    kvaDbRetrieveSignalValuePhys(signal_info.second.hnd_db_sig,
                        &signalValue, msg, signallen);
                if (status_db == kvaDbOK) {
                    signal_info.second.value = signalValue;
                    // LOG(INFO)
                    //     << "\t" << signal_info.first << " : " << signalValue;
                } else {
                    printf("error here");
                }
            }
        }
    }
    return 0;
}

int CANComponent::can_write(std::shared_ptr<CanData>& candata,
    uint64_t                                          nano_ts,
    std::mutex*                                       mtx_can_write,
    bool                                              can_write_active) {
    KvaDbStatus status_db  = kvaDbOK;
    canStatus   status_can = canOK;
    // canHandle       hnd_can;

    // canInitializeLibrary();

    // if (can_write_active) {
    //   hnd_can = canOpenChannel(candata->channel, canOPEN_CAN_FD);
    // }
    // else {
    //   hnd_can = canOpenChannel(candata->channel, canOPEN_ACCEPT_VIRTUAL);
    // }

    // // if (hnd_can < 0 || can_write_active == false) {
    // if (hnd_can < 0) {
    //   char msg[64];
    //   canGetErrorText((canStatus)hnd_can, msg, sizeof(msg));
    //   // fprintf(stderr, "canOpenChannel failed (%s), try to get channel: %d,
    //   get handle value: %d\n", msg, candata->channel, hnd_can);
    //   printf("canOpenChannel failed (%s), try to get channel: %d, get handle
    //   value: %d\n", msg, candata->channel, hnd_can); while(true) {
    //     printf("[CanBus %d] (W) Sleeping... \n",candata->channel);
    //     std::this_thread::sleep_for(std::chrono::seconds(30));
    //   }
    //   std::terminate();
    //   // exit(1);
    // }
    // canSetBusParamsFd(hnd_can, canFD_BITRATE_2M_80P, 15, 4, 3);
    // canSetBusOutputControl(hnd_can, canDRIVER_NORMAL);
    // canBusOn(hnd_can);
    // printf("[CanBus %d] Writing Data... \n",candata->channel);
    candata->cntr++;
    if (!candata->isVirtual) {
        for (auto& cntr : candata->counter_list) {
            // if ((nano_ts / 1000000) % cntr.first == 0) {
            if ((candata->cntr * 10) % cntr.first == 0) {
                counter_step_forward(&cntr.second);
            }
        }
        for (auto& msginfo : candata->messages_tx) {
            // if ((nano_ts / 1000000) * BASE_PERIOD % msginfo.second.period ==
            // 0) {
            if ((candata->cntr * 10) % msginfo.second.period == 0) {
                std::lock_guard<std::mutex> lock(*mtx_can_write);
                unsigned char msg[candata->messages_tx[msginfo.first].length] =
                    {0};
                for (auto& siginfo :
                    candata->messages_tx[msginfo.first].signals) {
                    if (siginfo.first.find("RollgCntr") != std::string::npos) {
                        candata->messages_tx[msginfo.first]
                            .signals[siginfo.first]
                            .value =
                            candata->counter_list[msginfo.second.period];
                    }

                    status_db =
                        kvaDbStoreSignalValuePhys(siginfo.second.hnd_db_sig,
                            msg, msginfo.second.length, siginfo.second.value);
                    if (status_db != kvaDbOK) {
                        LOG(INFO) << "Error in store data to message: "
                                  << msginfo.second.msgname
                                  << ", signal : " << siginfo.first;
                    }
                }
                unsigned char crc_result = crc8_sae_j1850_general(
                    msg, msginfo.second.length, msginfo.second.msgname);
                // std::this_thread::sleep_for(std::chrono::milliseconds(1));
                status_can = canWrite(candata->hnd_can_write, msginfo.first,
                    msg, msginfo.second.length, canFDMSG_FDF);
                // LOG(INFO) << "send time" << nano_ts / 1000000 << " period: "
                // << msginfo.second.period;
                if (status_can != canOK) {
                    LOG(INFO) << "Error in sending message: " << msginfo.first
                              << " , err code: " << status_can;
                }
            }
        }
    }
    // (*BASE_COUNTER)++;
    return 0;
}

}  // namespace components
}  // namespace hil
