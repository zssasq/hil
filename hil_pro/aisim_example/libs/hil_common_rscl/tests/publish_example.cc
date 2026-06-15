/*
 * Copyright (C) 2024 by SenseTime Group Limited. All rights reserved.
 * Pei Yulong <peiyulong@senseauto.com>
 */

#include <iostream>
#include <string.h>
#include <vector>
#include <typeinfo>

#include "ad_rscl/ad_rscl.h"
#include <ad_msg_idl/ad_sensor/sensor.capnp.h>

using senseAD::ad_msg_bridge::BridgeCore;
using senseAD::ad_msg_bridge::ExternalCommRegsiter;
using senseAD::ad_msg_bridge::MsgBridgeConfig;

using InsMessage = senseAD::msg::sensor::Ins;

void signalHandler(int sign_num) { exit(0); }

int main(int argc, char** argv) {
    auto rt = senseAD::rscl::GetCurRuntime();
    rt->Init(argc, argv);

    auto node = rt->CreateNode("TestPubSensorIns");

    auto pub = node->CreatePublisher<InsMessage>("/sensor/ins");
    std::cout << "[TODEL] Create Publisher Done" << std::endl;

    int count = 0;
    signal(SIGINT, signalHandler);

    while (count < 5000) {
        auto send_msg = std::make_shared<SendMsg<InsMessage>>();
        auto builder  = send_msg->MsgBuilder();
        auto now      = std::chrono::high_resolution_clock::now();
        auto now_ns =
            std::chrono::time_point_cast<std::chrono::nanoseconds>(now);
        auto epoch = now_ns.time_since_epoch();
        auto value =
            std::chrono::duration_cast<std::chrono::nanoseconds>(epoch);

        builder.getHeader().getTime().setNanoSec(value.count());
        builder.getHeader().setSeq(count);
        builder.setActualTimeNs(value.count());
        pub->Publish(std::move(send_msg));

        std::cout << "sending msg success " << ++count << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return 0;
}
