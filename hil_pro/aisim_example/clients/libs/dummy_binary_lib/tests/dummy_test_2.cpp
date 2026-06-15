/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include "dummy.h"

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <fakeit.hpp>

using namespace fakeit;


namespace aim::sim::dummy {

class TestDummy : public Dummy, public testing::Test
{
public:
    TestDummy()
        : Dummy()
    {
    }
};

TEST_F(TestDummy, TestDummySum2)
{
    EXPECT_EQ(SumIntegers(3, 4), 7);
}

}