clang -Wall hello.c -o hello

# build a dynamic library for the native screenshot function
clang -Wall -shared -fobjc-arc -fblocks -x objective-c \
    -o libsc.dylib libsc.c \
    -framework Foundation \
    -framework ScreenCaptureKit \
    -framework CoreFoundation \
    -framework CoreGraphics \
    -framework ImageIO
