cmake_minimum_required(VERSION 3.28)

add_library(fov-integration-test MODULE)
add_library(OBS::fov-integration-test ALIAS fov-integration-test)

target_sources(fov-integration-test PRIVATE
    integration_test.cpp
)

target_link_libraries(fov-integration-test PRIVATE OBS::libobs $<$<PLATFORM_ID:Windows>:OBS::w32-pthreads> OBS::frontend-api)
target_link_libraries(fov-integration-test INTERFACE obs-studio)

target_compile_definitions(fov-integration-test PRIVATE
    FOV_INTEGRATION_TEST_KEY=\"${FOV_INTEGRATION_TEST_KEY}\"
    FOV_INTEGRATION_TEST_SERVER=\"${FOV_INTEGRATION_TEST_SERVER}\"
)

set_target_properties_obs(fov-integration-test PROPERTIES FOLDER plugins PREFIX "")
