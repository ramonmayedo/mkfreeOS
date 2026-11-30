add_subdirectory(block)

target_sources(kernel PRIVATE
    input/InputManager.cc
    DeviceManager.cc
    BusManager.cc
    info/DeviceInfoObject.cc
    DeviceNamespace.cc
    console/ConsoleObject.cc
    console/TextConsoleRenderer.cc
    console/Console.cc
    video/VideoManager.cc
)
