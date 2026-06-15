
add_toolchain_client_binary_lib(dummy
    SHARED
    SOURCES
        dummy.h
        dummy.cpp
    TESTS
        tests/dummy_test_0.cpp
    TEST_LINK_LIBRARIES
        fakeit::fakeit

)
add_toolchain_client_binary_lib_test(
    dummy_test_1
    BINARY_LIB_NAME
        dummy
    SOURCES
        tests/dummy_test_1.cpp
    LINK_LIBRARIES
        fakeit::fakeit
)

add_toolchain_client_binary_lib_test(
    dummy_test_2
    BINARY_LIB_NAME
        dummy
    SOURCES
        tests/dummy_test_2.cpp
    LINK_LIBRARIES
        fakeit::fakeit
)