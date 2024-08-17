#!/bin/sh -ex

# Download SDK
mkdir -p /Android/cmdline-tools
curl -O https://dl.google.com/android/repository/commandlinetools-linux-${SDK_CMDLINE_TOOLS}.zip && unzip commandlinetools-linux-${SDK_CMDLINE_TOOLS}.zip -d / && mv /cmdline-tools/ /Android/cmdline-tools/latest

ls && yes | ${ANDROID_SDK_ROOT}/sdkmanager --licenses > /dev/null

#Download NDK
${ANDROID_SDK_ROOT}/sdkmanager --install "ndk;${NDK_VERSION}" --channel=0
yes | ${ANDROID_SDK_ROOT}/sdkmanager --licenses > /dev/null

# Download Prebuilt Libraries and extract
curl -L https://gitlab.com/openmw/openmw-deps/-/raw/main/android/openmw-android-deps-${LIBRARIES_DATE}.tar.xz | tar -xJ -C ${TOOLCHAIN}/sysroot/usr/
