# ctest kurrent-update-flag: the update check is OFF unless asked, only the release tarball
# asks for it, and the generated DevBuildMarker.qml follows the option.
# Usage: cmake -DROOT=<src> -DMARKER=<path> -DEXPECTED=true|false -P check_update_flag.cmake
file(READ "${MARKER}" marker)
if(NOT marker MATCHES "updateCheck: ${EXPECTED}\n")
    message(FATAL_ERROR "DevBuildMarker.qml: expected updateCheck: ${EXPECTED}, got:\n${marker}")
endif()

file(READ "${ROOT}/CMakeLists.txt" lists)
if(NOT lists MATCHES "option\\(KURRENT_UPDATE_CHECK \"[^\"]*\" OFF\\)")
    message(FATAL_ERROR "CMakeLists.txt: KURRENT_UPDATE_CHECK must default to OFF")
endif()

file(READ "${ROOT}/scripts/package-linux-bin.sh" tarball)
if(NOT tarball MATCHES "-DKURRENT_UPDATE_CHECK=ON")
    message(FATAL_ERROR "package-linux-bin.sh: the release tarball must build the update check")
endif()

foreach(script install.sh install-linux.sh scripts/package-plasmoid.sh)
    file(READ "${ROOT}/${script}" content)
    if(content MATCHES "KURRENT_UPDATE_CHECK=")
        message(FATAL_ERROR "${script} must not set KURRENT_UPDATE_CHECK")
    endif()
endforeach()
