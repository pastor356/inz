#----------------------------------------------------------------
# Generated CMake target import file for configuration "Debug".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "InfluxData::InfluxDB" for configuration "Debug"
set_property(TARGET InfluxData::InfluxDB APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
set_target_properties(InfluxData::InfluxDB PROPERTIES
  IMPORTED_LOCATION_DEBUG "${_IMPORT_PREFIX}/lib64/libInfluxDB.so.2.0.0"
  IMPORTED_SONAME_DEBUG "libInfluxDB.so.2"
  )

list(APPEND _cmake_import_check_targets InfluxData::InfluxDB )
list(APPEND _cmake_import_check_files_for_InfluxData::InfluxDB "${_IMPORT_PREFIX}/lib64/libInfluxDB.so.2.0.0" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
