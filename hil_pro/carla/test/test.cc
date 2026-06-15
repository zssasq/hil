#include <string>
#include <stdint.h>
#include <vector>
#include <iostream>

uint16_t HashString(const std::string& str) {
    const int p = 31;
    const int m = 65521;
    int64_t power_of_p = 1;
    int64_t hash_val = 0;
    for (size_t i = 0; i < str.length(); i++) {
        hash_val = (hash_val + (str[i] - 'a' + 1) * power_of_p) % m;
        power_of_p = (power_of_p * p) % m;
    }
    return (hash_val % m + m) % m;
}


int main(int argc, char** argv) {
    std::vector<std::string> cases {
        "center_camera_fov30",
        "center_camera_fov120",
        "rear_camera",
        "left_front_camera",
        "left_rear_camera"
    };


    for (auto& str: cases) {
        auto hash = HashString(str);
        std::cout << hash << std::endl;
    }

    return 0;
}