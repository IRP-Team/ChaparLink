cmake_minimum_required(VERSION 3.10)
project(ChaparLink VERSION 1.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 11)
include(GNUInstallDirs)

add_library(chaparlink src/Chapar.cpp src/internal/protocol.cpp src/internal/linux_driver.cpp)
target_include_directories(chaparlink PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/chaparlink>)
target_link_libraries(chaparlink PUBLIC pthread)

add_executable(chaparlink-demo examples/linux/main.cpp)
target_link_libraries(chaparlink-demo chaparlink)

install(TARGETS chaparlink EXPORT ChaparLinkTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY src/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/chaparlink
        FILES_MATCHING PATTERN "*.h" PATTERN "lite" EXCLUDE)
install(EXPORT ChaparLinkTargets FILE ChaparLinkConfig.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ChaparLink)

set(CPACK_GENERATOR DEB)
set(CPACK_PACKAGE_NAME libchaparlink-dev)
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_CONTACT "shantiya.amiri.official@gmail.com")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
include(CPack)
