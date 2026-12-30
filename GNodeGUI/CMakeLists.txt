project(gnodegui)

# CopperSpice does not use moc: no code generation step is required

if(MSVC)
  add_compile_options(/Zc:preprocessor)
endif()

file(GLOB_RECURSE GNODEGUI_GUI_INCLUDES
     ${CMAKE_CURRENT_SOURCE_DIR}/include/gnodegui/*.hpp)

file(GLOB_RECURSE GNODEGUI_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_library(${PROJECT_NAME} STATIC ${GNODEGUI_SOURCES} ${GNODEGUI_GUI_INCLUDES})

target_include_directories(${PROJECT_NAME}
                           PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Link libraries (public: the installed headers expose these dependencies)
target_link_libraries(${PROJECT_NAME} PUBLIC CopperSpice::CsCore
                                             CopperSpice::CsGui)
