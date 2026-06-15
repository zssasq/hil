#include <iostream>
#include <chrono>
#include <opencv2/opencv.hpp>
#include "common/camera_decode.h"
#include "common/gpu_encode.h"

void test_image_encode() {
    hil::common::GpuEncoder encode1(3840, 2160, 3840, 2160, 10);
    hil::common::GpuEncoder encode2(1920, 1280, 3840, 2560, 10);
    hil::common::GpuEncoder encode3(1920, 1536, 3840, 1536, 10);

    std::cout << "start test_image_encode" << std::endl; 

    int cnt_1 = 0, cnt_2 = 0, cnt_3 = 0;
    for (int i = 1; i < 11; i++) {
        std::string img_file = "logs/" + std::to_string(i) + ".png";
        auto        im       = cv::imread(img_file, cv::IMREAD_COLOR);

        // cout << "image channel: " << im.channels() << endl;
        hil::common::GpuEncoder* encoder = nullptr;
        auto                        w = im.cols, h = im.rows;

        std::cout << "-----*********************************-----\n"
                  << "\t " << w << " x " << h << std::endl;

        if (w == 3840 && h == 2160) {
            encoder = &encode1;
            ++cnt_1;
        } else if (w == 1920 && h == 1280) {
            encoder = &encode2;
            ++cnt_2;
        } else if (w == 1920 && h == 1536) {
            encoder = &encode3;
            ++cnt_3;
        } else {
            std::cout << "skip " << img_file << ", size: " << w << ", " << h
                      << std::endl;
            continue;
        }

        size_t   buf_size = w * h * 1.5;
        uint8_t* buffer   = nullptr;

        cv::Mat img_yuv;
        img_yuv.create(h + h / 2, w, CV_8UC1);

        cv::cvtColor(im, img_yuv, cv::COLOR_BGR2YUV_I420);

        auto start       = std::chrono::high_resolution_clock::now();
        auto encode_size = encoder->Encode(im.data, buf_size, &buffer);
        auto encode_time = std::chrono::high_resolution_clock::now() - start;

        std::cout << "img : " << img_file << std::endl;
        std::cout << "origin size: " << buf_size
                  << " , encode size: " << encode_size
                  << " , encode time(ms): " << (encode_time.count() * 1e-6) << std::endl;
    }

    std::cout << "img cnt: " << cnt_1 << ", " << cnt_2 << ", " << cnt_3
              << std::endl;
}

void test_image_decode() {
    hil::common::GpuEncoder encode(1920, 1280, 3840, 2560, 10);
    hil::common::CameraDecode  decode;

    std::string img_file = "/home/stit21/ws/hil/hil_pro/carla/tmp/7.jpg";
    auto        im       = cv::imread(img_file, cv::IMREAD_COLOR);

    auto    w = im.cols, h = im.rows;
    cv::Mat img_yuv(h + h / 2, w, CV_8UC1);
    cv::cvtColor(im, img_yuv, cv::COLOR_BGR2YUV_I420);

    size_t   buf_size = w * h * 1.5;
    uint8_t* buffer   = nullptr;

    auto encode_size = encode.Encode(img_yuv.data, buf_size, &buffer);

    // decode
    auto img_dec = decode.Decode(buffer, encode_size);

    cv::Mat img2;
    cv::resize(im, img2, cv::Size(3840, 2560), 0, 0, cv::INTER_LINEAR);

    cv::imwrite("test_dec.jpg", img_dec);
    cv::imwrite("test_resize.jpg", img2);
}

int main(int argc, char** argv) {
    test_image_encode();
    test_image_decode();
    return 0;
}
