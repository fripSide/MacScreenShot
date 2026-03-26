gcc -Wall hello.c -o hello

# build a dynamic library for the screencapture function
gcc -Wall -shared -o libsc.dylib libsc.c \
    -framework CoreFoundation \
    -framework CoreGraphics \
    -framework ImageIO
