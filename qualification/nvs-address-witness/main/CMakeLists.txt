idf_component_register(SRCS "nvs_address_witness.cpp"
    PRIV_REQUIRES nvs_flash REQUIRED_IDF_TARGETS esp32)
set_target_properties(${COMPONENT_LIB} PROPERTIES
    CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=c++20 -fno-exceptions -fno-rtti)
target_compile_definitions(${COMPONENT_LIB} PRIVATE LUMA_NVS_ADDRESS_QUALIFICATION_ONLY=1)

