#include <iostream>


#include "video_capture.hpp"


using namespace senseAD::sensor;

int main(int argc, char** argv) {

    VideoCapture cap;
    cap.Open(std::string(argv[1]));


    std::cout << "Size = " << cap.GetHeight() << " * " << cap.GetWidth() << std::endl
         << "Gop  = " << cap.GetGopSize() << std::endl 
         << "Fps  = " << cap.GetFps() << std::endl
         << "EncoderFormat = " << cap.GetEncoderFormat() << std::endl;


    return 0;
}