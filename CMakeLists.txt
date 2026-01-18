cmake_minimum_required(VERSION 3.16)
project(CryptoApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)

# ---- Project structure ----
set(OPENFHE_DIR "${CMAKE_SOURCE_DIR}/openfhe-development")
set(LIBOQS_DIR "${CMAKE_SOURCE_DIR}/liboqs")

# ---- Include directories ----
include_directories(
    ${OPENFHE_DIR}/src/pke
    ${OPENFHE_DIR}/src/pke/include
    ${OPENFHE_DIR}/src/binfhe/include
    ${OPENFHE_DIR}/src/core/include
    ${OPENFHE_DIR}/build/include
    ${OPENFHE_DIR}/build/src/core
    ${LIBOQS_DIR}/include
    /opt/homebrew/opt/openssl@3/include
)

# ---- Library directories ----
link_directories(
    ${OPENFHE_DIR}/build/lib
    ${LIBOQS_DIR}/build/lib
    /opt/homebrew/opt/openssl@3/lib
    /usr/local/lib
)

# ---- Source files ----
set(SOURCES
    main_client.cpp
    server.cpp
    participant.cpp
    participant.h
    server.h
)

# ---- Executable ----
add_executable(crypto_app ${SOURCES})

# ---- Link libraries ----
# NOTE: The library names must match EXACTLY what’s inside your lib folder.
#       Since your files are named libOPENFHEpke.dylib, etc., you link them as "OPENFHEpke" (without "lib" prefix or extension)
target_link_libraries(crypto_app
    OPENFHEpke
    OPENFHEcore
    OPENFHEbinfhe
    oqs
    ssl
    crypto      # <-- Add this (libcrypto.dylib provides missing OpenSSL symbols)
    pthread
)

# ---- Runtime search path (so macOS finds the .dylibs when you run the app)
set_target_properties(crypto_app PROPERTIES
    BUILD_RPATH "/opt/homebrew/opt/openssl@3/lib;${OPENFHE_DIR}/build/lib;${LIBOQS_DIR}/build/lib"
)
