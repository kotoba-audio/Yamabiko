# Third-party dependencies, pinned to an exact tag (same JUCE as the other Kotoba plugins).
# Offline: -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE-8.0.15
include(FetchContent)

set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE)
FetchContent_MakeAvailable(JUCE)
