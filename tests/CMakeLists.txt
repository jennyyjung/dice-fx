FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)

add_executable(DiceFXTests
    AllocationDetector.cpp
    ControlTests.cpp
    EditorTests.cpp
    EngineTests.cpp
    LoopPlayerTests.cpp
    Main.cpp
    ProcessorTests.cpp
    RenderPresets.cpp
    ../src/standalone/LoopPlayer.cpp)

target_link_libraries(DiceFXTests PRIVATE DiceFX Catch2::Catch2)
target_compile_definitions(DiceFXTests PRIVATE $<TARGET_PROPERTY:DiceFX,COMPILE_DEFINITIONS>)
target_include_directories(DiceFXTests PRIVATE $<TARGET_PROPERTY:DiceFX,INCLUDE_DIRECTORIES>)

add_test(NAME DiceFXTests COMMAND DiceFXTests)
