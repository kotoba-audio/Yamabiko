# DSP test: plain C++, no JUCE.
add_executable(YamabikoDspTest dsp_test.cpp)
target_include_directories(YamabikoDspTest PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_features(YamabikoDspTest PRIVATE cxx_std_20)
add_test(NAME dsp COMMAND YamabikoDspTest)

# UI snapshot: renders the editor offscreen to a PNG (usage: YamabikoSnapshot out.png [scale] [bsod|split]).
juce_add_console_app(YamabikoSnapshot PRODUCT_NAME "YamabikoSnapshot")
target_sources(YamabikoSnapshot PRIVATE snapshot.cpp)
target_link_libraries(YamabikoSnapshot PRIVATE YamabikoCore juce::juce_recommended_warning_flags)

# Offline render: YamabikoRender outDir  (WAV files of every algorithm and function, for listening).
juce_add_console_app(YamabikoRender PRODUCT_NAME "YamabikoRender")
target_sources(YamabikoRender PRIVATE render.cpp)
target_link_libraries(YamabikoRender PRIVATE YamabikoCore juce::juce_recommended_warning_flags)

# Plug-in logic through the real processor (needs a display on Linux: xvfb-run -a ctest ...).
juce_add_console_app(YamabikoPluginTest PRODUCT_NAME "YamabikoPluginTest")
target_sources(YamabikoPluginTest PRIVATE plugin_test.cpp)
target_link_libraries(YamabikoPluginTest PRIVATE YamabikoCore juce::juce_recommended_warning_flags)
add_test(NAME plugin COMMAND YamabikoPluginTest)
