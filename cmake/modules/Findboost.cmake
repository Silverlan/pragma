set(PCK "boost")

if (${PCK}_FOUND)
  return()
endif()

find_path(${PCK}_INCLUDE_DIR
  NAMES boost/config.hpp
  HINTS ${PRAGMA_DEPS_DIR}/boost/include
)

function(find_boost_lib var name)
  set(libdir "${PRAGMA_DEPS_DIR}/boost/lib")

  # Find boost by plain name (e.g. linux)
  find_library(${var} NAMES boost_${name} libboost_${name} HINTS ${libdir})
  if(${var})
    return()
  endif()

  # Find boost with toolset or version suffix
  file(GLOB candidates
    "${libdir}/boost_${name}-*.lib"
    "${libdir}/libboost_${name}-*.lib")

  # Prefer release variants
  set(release ${candidates})
  list(FILTER release EXCLUDE REGEX "-mt-s?gd-")
  if(release)
    set(candidates ${release})
  endif()

  if(candidates)
    list(SORT candidates)
    list(LENGTH candidates count)
    if(count GREATER 1)
      message(WARNING "boost_${name}: multiple candidates found: ${candidates}")
    endif()
    list(GET candidates 0 best)
    set(${var} "${best}" CACHE FILEPATH "Boost ${name} library" FORCE)
  endif()
endfunction()

find_boost_lib(${PCK}_LIB_DATE_TIME date_time)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(${PCK} REQUIRED_VARS ${PCK}_LIB_DATE_TIME ${PCK}_INCLUDE_DIR)

if(${PCK}_FOUND)
  set(${PCK}_LIBRARIES    ${${PCK}_LIB_DATE_TIME})
  set(${PCK}_INCLUDE_DIRS ${${PCK}_INCLUDE_DIR})
endif()
