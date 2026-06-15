/*
Copyright 2025, SENSEAUTO
*/

#include "GUIModel.h"
#include "ad_rscl/ad_rscl.h"
#include "common/logging.h"

int main(int argc, char** argv) {
    std::cout << "Toolchain version: " << EXAMPLE_TOOLCHAIN_VERSION
              << std::endl;

    auto rscl_rt = senseAD::rscl::Runtime::Instance();
    rscl_rt->Init(argc, argv);

    hil::common::InitLogging(argv[0]);

    MyGUIRunner runner{argc, argv};
    runner.Run();

    // rscl_rt->Shutdown();
    return 0;
}
