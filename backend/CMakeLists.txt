add_executable(MiniOSWeb
    main.cpp
    api/MiniOSApi.cpp
    api/MiniHttpServer.cpp
)

target_include_directories(MiniOSWeb PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(MiniOSWeb PRIVATE
    minios_core
    ws2_32
)

if(MSVC)
    target_compile_options(MiniOSWeb PRIVATE /W4 /permissive-)
else()
    target_compile_options(MiniOSWeb PRIVATE -Wall -Wextra -Wpedantic)
endif()
