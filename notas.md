gamescogcc test.c gamescope-control-client-protocol.c     -o test     $(pkg-config --cflags --libs wayland-client)

WAYLAND_DISPLAY=gamescope-0 ./test

gamescope --mangoapp -- konsole