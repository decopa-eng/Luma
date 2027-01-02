idf_component_register(SRCS "tlsp_deletion_entry.cpp" "tlsp_deletion_link.cpp" "tlsp_deletion_callback.cpp"
                       PRIV_REQUIRES freertos
                       REQUIRED_IDF_TARGETS esp32)
set_target_properties(${COMPONENT_LIB} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=c++20 -fno-exceptions -fno-rtti)
target_compile_definitions(${COMPONENT_LIB} PRIVATE LUMA_TLSP_DELETION_LINK_QUALIFICATION_ONLY=1)
