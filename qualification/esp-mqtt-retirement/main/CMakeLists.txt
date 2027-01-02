idf_component_register(SRCS "mqtt_retirement_entry.cpp" "mqtt_retirement_link.cpp"
                       PRIV_REQUIRES esp-mqtt
                       REQUIRED_IDF_TARGETS esp32)
set_target_properties(${COMPONENT_LIB} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=c++20 -fno-exceptions -fno-rtti)
target_include_directories(${COMPONENT_LIB} PRIVATE
    "../../../firmware/main" "../../../firmware/components/contracts/include"
    "../../../firmware/components/network/include" "../../../firmware/components/platform/include")
target_compile_definitions(${COMPONENT_LIB} PRIVATE LUMA_MQTT_RETIREMENT_LINK_QUALIFICATION_ONLY=1)
