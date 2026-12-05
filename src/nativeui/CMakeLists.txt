juce_add_binary_data(${RNBO_TARGET}_KnobAssets
    HEADER_NAME KnobBinaryData.h
    NAMESPACE KnobBinaryData
    SOURCES
        ${CMAKE_CURRENT_LIST_DIR}/knob_oscillator_1.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_oscillator_2.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_oscillator_3.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_volume.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_adsr_attack.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_adsr_decay.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_adsr_sustain.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_adsr_release.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_noise.png
        ${CMAKE_CURRENT_LIST_DIR}/knob_on_off_noise.png)

target_link_libraries(${RNBO_TARGET} PRIVATE ${RNBO_TARGET}_KnobAssets)

target_sources(${RNBO_TARGET} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/CustomAudioEditor.cpp)
target_compile_definitions(${RNBO_TARGET} PRIVATE RNBO_EDITOR_NATIVE)
