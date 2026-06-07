#!/bin/bash

# Lanzamos el cubo normalmente por Xwayland
vkcube &
CUBE_PID=$!

# Dejamos que gire suave a 60+ FPS un par de segundos
sleep 3

# Le metemos el hachazo a los 15 FPS
./test

# Esperamos 10 segundos para que te dé tiempo a disfrutar de los tirones
sleep 10

# Limpiamos todo al terminar
kill $CUBE_PID