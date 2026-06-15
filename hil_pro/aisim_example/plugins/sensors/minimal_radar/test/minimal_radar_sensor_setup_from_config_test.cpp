/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include "minimal_radar_sensor_test.h"

using namespace fakeit;

namespace example::sensors::minimal_radar {

TEST_F(TestMinimalRadarSensor, TestSetupFromConfig)
{
    interface::InitResponse resp;
    SetupFromConfig(resp);

    auto pom = aim::sim::geometry_tools::EulerZYXToMatrix(glm::radians(90.f), glm::radians(0.f), glm::radians(0.f));


    EXPECT_NE(m_frustum_culler, nullptr);
    EXPECT_NE(m_raytracer, nullptr);

    EXPECT_FLOAT_EQ(m_sensor_pom[0].x, pom[0].x);
    EXPECT_FLOAT_EQ(m_sensor_pom[0].y, pom[0].y);
    EXPECT_FLOAT_EQ(m_sensor_pom[0].z, pom[0].z);
    EXPECT_FLOAT_EQ(m_sensor_pom[0].w, pom[0].w);

    EXPECT_FLOAT_EQ(m_sensor_pom[1].x, pom[1].x);
    EXPECT_FLOAT_EQ(m_sensor_pom[1].y, pom[1].y);
    EXPECT_FLOAT_EQ(m_sensor_pom[1].z, pom[1].z);
    EXPECT_FLOAT_EQ(m_sensor_pom[1].w, pom[1].w);

    EXPECT_FLOAT_EQ(m_sensor_pom[2].x, pom[2].x);
    EXPECT_FLOAT_EQ(m_sensor_pom[2].y, pom[2].y);
    EXPECT_FLOAT_EQ(m_sensor_pom[2].z, pom[2].z);
    EXPECT_FLOAT_EQ(m_sensor_pom[2].w, pom[2].w);

    EXPECT_FLOAT_EQ(m_sensor_pom[3].x, 1.f);
    EXPECT_FLOAT_EQ(m_sensor_pom[3].y, 2.f);
    EXPECT_FLOAT_EQ(m_sensor_pom[3].z, 3.f);
    EXPECT_FLOAT_EQ(m_sensor_pom[3].w, 1.f);
}


}  // namespace example::sensors::minimal_radar
