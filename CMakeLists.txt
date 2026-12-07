# Deskflow -- mouse and keyboard sharing utility
# Copyright (C) 2024 - 2025 Symless Ltd.
#
# This package is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# found in the file LICENSE that should have accompanied this file.
#
# This package is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <http://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 3.22)

project(deskflow C CXX)

set(SYNERGY_EXTRA_ROOT "${CMAKE_SOURCE_DIR}/ext/synergy-extra")
set(SYNERGY_EXTRA_FILE "${SYNERGY_EXTRA_ROOT}/cmake/Extra.cmake")

# These options are needed before Definitions.cmake is evaluated so we can
# decide whether the private GUI extension is required. Definitions.cmake
# declares the same cache options later and preserves these values.
set(DEFAULT_BUILD_GUI ON)
if("$ENV{DESKFLOW_BUILD_MINIMAL}" STREQUAL "true")
  set(DEFAULT_BUILD_GUI OFF)
endif()
option(BUILD_GUI "Build GUI" ${DEFAULT_BUILD_GUI})
option(BUILD_MINIMAL_CLIENT "Build the Windows CLI without GUI or daemon dependencies" OFF)

if(EXISTS ${SYNERGY_EXTRA_FILE})
  # Include 'Synergy Extra' first to control the cached variables.
  include(${SYNERGY_EXTRA_FILE})
elseif(BUILD_GUI AND NOT BUILD_MINIMAL_CLIENT)
  message(FATAL_ERROR
    "ext/synergy-extra is required for GUI builds. Initialize the private "
    "synergy-extra checkout, or configure with -DBUILD_GUI=OFF (or "
    "-DBUILD_MINIMAL_CLIENT=ON) for a headless/CLI build.")
else()
  message(STATUS "Building headless/CLI Synergy without ext/synergy-extra")

  set(SYNERGY_PRODUCT_NAME "Synergy (developer build)" CACHE STRING "Product name")
  set(DESKFLOW_APP_ID "synergy" CACHE STRING "ID of the app for filenames, etc")
  set(DESKFLOW_APP_NAME "Synergy" CACHE STRING "Name of the app")
  set(DESKFLOW_DOMAIN "symless.com" CACHE STRING "Domain of the app maintainer")
  set(DESKFLOW_AUTHOR_NAME "Symless" CACHE STRING "Author name")
  set(DESKFLOW_MAINTAINER "Synergy <support@symless.com>" CACHE STRING "Maintainer")
  set(DESKFLOW_WEBSITE_URL "https://symless.com/synergy" CACHE STRING "App website")
  set(DESKFLOW_VERSION_URL "https://api.symless.com/version/synergy1" CACHE STRING "Version URL")
  set(DESKFLOW_HELP_TEXT "Get technical support" CACHE STRING "Help menu text")
  set(DESKFLOW_RES_DIR "${CMAKE_SOURCE_DIR}/res" CACHE STRING "Resource directory")
  set(DESKFLOW_SHOW_DEV_THANKS false CACHE BOOL "Show developer thanks message")

  set(GUI_BINARY_NAME "synergy" CACHE STRING "Filename of the GUI binary")
  set(SERVER_BINARY_NAME "synergy-server" CACHE STRING "Filename of the server binary")
  set(CLIENT_BINARY_NAME "synergy-client" CACHE STRING "Filename of the client binary")
  set(CORE_BINARY_NAME "synergy-core" CACHE STRING "Filename of the core binary")
  set(DAEMON_BINARY_NAME "synergy-daemon" CACHE STRING "Filename of the daemon binary")
  set(LEGACY_BINARY_NAME "synergy-legacy" CACHE STRING "Filename of the legacy binary")

  add_definitions(-DSYNERGY_PRODUCT_NAME="${SYNERGY_PRODUCT_NAME}")
  add_definitions(-DDESKFLOW_APP_ID="${DESKFLOW_APP_ID}")
  add_definitions(-DDESKFLOW_APP_NAME="${DESKFLOW_APP_NAME}")
endif()

include(cmake/Version.cmake)
include(cmake/Definitions.cmake)
include(cmake/Build.cmake)
include(cmake/Libraries.cmake)
include(cmake/Packaging.cmake)

set_version()
configure_definitions()
configure_build()
configure_libs()
configure_packaging()

if(EXISTS ${SYNERGY_EXTRA_FILE} AND BUILD_GUI AND NOT BUILD_MINIMAL_CLIENT)
  add_subdirectory(${SYNERGY_EXTRA_ROOT})
endif()
add_subdirectory(src)
