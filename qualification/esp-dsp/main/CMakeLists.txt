idf_component_register(SRCS "dsp_qualification.cpp"
                       PRIV_REQUIRES esp-dsp
                       REQUIRED_IDF_TARGETS esp32)
set_target_properties(${COMPONENT_LIB} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
# Compiler-only per-function evidence for these isolated witnesses, not a task budget.
target_compile_options(${COMPONENT_LIB} PRIVATE -std=c++20 -fno-exceptions -fno-rtti -fstack-usage)
target_compile_definitions(${COMPONENT_LIB} PRIVATE LUMA_DSP_LINK_QUALIFICATION_ONLY=1)

if(LUMA_DSP_BRIDGE_LINK_QUALIFICATION AND NOT LUMA_DSP_OWNER_LINK_QUALIFICATION)
    message(FATAL_ERROR "Explicit table owner mode is required for typed bridge witness")
endif()
if(LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION AND NOT LUMA_DSP_BRIDGE_LINK_QUALIFICATION)
    message(FATAL_ERROR "Explicit typed bridge mode is required for caller storage witness")
endif()

if(LUMA_DSP_OWNER_LINK_QUALIFICATION)
    target_sources(${COMPONENT_LIB} PRIVATE "dsp_owner_link_qualification.cpp")
    target_include_directories(${COMPONENT_LIB} PRIVATE
        "../../../firmware/main" "../../../firmware/components/contracts/include")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE LUMA_DSP_OWNER_LINK_QUALIFICATION=1)
    if(LUMA_DSP_BRIDGE_LINK_QUALIFICATION)
        target_include_directories(${COMPONENT_LIB} PRIVATE
            ".." "../../../firmware/components/audio_dsp/include")
        target_compile_definitions(${COMPONENT_LIB} PRIVATE LUMA_DSP_BRIDGE_LINK_QUALIFICATION=1)
        if(LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION)
            target_compile_definitions(${COMPONENT_LIB} PRIVATE LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION=1)
        endif()
    endif()
endif()
