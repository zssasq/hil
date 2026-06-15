add_toolchain_client(
        my_external_scenario_player
    SOURCES
        my_external_scenario_player.cpp

        callbacks/add_actor.h
        callbacks/light_control_test.h
        callbacks/replay_scenario.h
        callbacks/es_pedestrian.h
        callbacks/es_actor_placement.h
    LINK_LIBRARIES
        toolchain_example::client_sdk
        tc_core::external_scenario_application
)
