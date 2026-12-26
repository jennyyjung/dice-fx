FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)

add_executable(RevRevTests
    AllocationDetector.cpp
    BounceTests.cpp
    ControlTests.cpp
    EditorTests.cpp
    EngineTests.cpp
    LoopPlayerTests.cpp
    Main.cpp
    OrderTests.cpp
    ProcessorTests.cpp
    RenderPresets.cpp
    ../src/standalone/LoopPlayer.cpp)

target_link_libraries(RevRevTests PRIVATE RevRev Catch2::Catch2)
target_compile_definitions(RevRevTests PRIVATE $<TARGET_PROPERTY:RevRev,COMPILE_DEFINITIONS>)
target_include_directories(RevRevTests PRIVATE $<TARGET_PROPERTY:RevRev,INCLUDE_DIRECTORIES>)

add_test(NAME RevRevTests COMMAND RevRevTests)
