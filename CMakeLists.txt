# add_subdirectory(<this folder> frostface) sets precompiled FrostFace up as find_package(FrostFace)
# does: the imported target FrostFace::frostface_lib, and the FrostFace_* variables, in the calling
# directory. See FrostFaceConfig.cmake.
cmake_minimum_required(VERSION 3.16...3.31)

include("${CMAKE_CURRENT_LIST_DIR}/FrostFaceConfigVersion.cmake")
set(FrostFace_VERSION "${PACKAGE_VERSION}")
# The config sets FrostFace_FOUND to FALSE when it refuses the platform. TRUE first: the one this
# directory inherits may be FALSE, from a find_package(FrostFace QUIET) that did not find the
# package before the caller fell back to add_subdirectory.
set(FrostFace_FOUND TRUE)
include("${CMAKE_CURRENT_LIST_DIR}/FrostFaceConfig.cmake")
if(NOT FrostFace_FOUND)
    message(FATAL_ERROR "${FrostFace_NOT_FOUND_MESSAGE}")
endif()

foreach(_var FrostFace_FOUND FrostFace_VERSION FrostFace_PLATFORM FrostFace_LIBRARY FrostFace_LIBRARY_DEBUG FrostFace_INCLUDE_DIR)
    set(${_var} "${${_var}}" PARENT_SCOPE)
endforeach()
