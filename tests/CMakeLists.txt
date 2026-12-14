# Copies the CopperSpice runtime libraries and the platform plugin next to the
# executable so that it can be started from the build tree
function(gnodegui_deploy_copperspice target)
  if(NOT WIN32)
    return()
  endif()

  string(REGEX MATCH "^[0-9]+\\.[0-9]+" cs_api "${CopperSpice_VERSION}")

  add_custom_command(
    TARGET ${target}
    POST_BUILD
    COMMAND
      ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:CopperSpice::CsCore> $<TARGET_FILE:CopperSpice::CsGui>
      $<TARGET_FILE_DIR:${target}>
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:${target}>/platforms
    COMMAND
      ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_LINKER_FILE_DIR:CopperSpice::CsGui>/CsGuiWin${cs_api}.dll
      $<TARGET_FILE_DIR:${target}>/platforms)
endfunction()

file(GLOB TESTS LIST_DIRECTORIES true "*")
foreach(item ${TESTS})
	if(IS_DIRECTORY ${item})
		add_subdirectory(${item})
	endif()
endforeach()
