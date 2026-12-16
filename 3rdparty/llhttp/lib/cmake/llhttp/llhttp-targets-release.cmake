#----------------------------------------------------------------
# Generated CMake target import file for configuration "RELEASE".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "llhttp::llhttp_shared" for configuration "RELEASE"
set_property(TARGET llhttp::llhttp_shared APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(llhttp::llhttp_shared PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libllhttp.so.9.5.0"
  IMPORTED_SONAME_RELEASE "libllhttp.so.9.5"
  )

list(APPEND _cmake_import_check_targets llhttp::llhttp_shared )
list(APPEND _cmake_import_check_files_for_llhttp::llhttp_shared "${_IMPORT_PREFIX}/lib/libllhttp.so.9.5.0" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
