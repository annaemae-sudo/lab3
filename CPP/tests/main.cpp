#include "test_framework.h"

int main(int argc, char** argv) {
#ifdef USE_GTEST
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
#else
    (void)argc;
    (void)argv;
    std::cout << "Autonomous test runner (no GoogleTest installed)\n";
    return localtest::run();
#endif
}
