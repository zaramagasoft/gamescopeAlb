#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <wayland-client.h>

#include "gamescope-control-client-protocol.h"

static struct gamescope_control *gamescope = NULL;

/* Funciones que reaccionan a los eventos de Gamescope */

static void handle_feature_support(void *data, struct gamescope_control *gamescope_control, uint32_t feature, uint32_t version, uint32_t flags) {
    // Aquí Gamescope te dice qué características soporta al conectarte
}

static void handle_active_display_info(void *data, struct gamescope_control *gamescope_control, const char *connector_name, const char *display_make, const char *display_model, uint32_t display_flags, struct wl_array *valid_refresh_rates) {
    // Información sobre la pantalla activa
}

static void handle_screenshot_taken(void *data, struct gamescope_control *gamescope_control, const char *path) {
    printf("📸 ¡Éxito! Captura guardada en: %s\n", path);
}

static void handle_app_performance_stats(void *data, struct gamescope_control *gamescope_control, uint32_t app_id, uint32_t frametime_ns_lo, uint32_t frametime_ns_hi) {
    // Convertimos los nanosegundos a milisegundos para que sea más legible
    double frametime_ms = frametime_ns_lo / 1000000.0;
    printf("📊 Rendimiento App ID [%u]: Frametime = %.2f ms\n", app_id, frametime_ms);
}

/* Agrupamos las funciones en el listener oficial del protocolo */
static const struct gamescope_control_listener gamescope_listener = {
    .feature_support = handle_feature_support,
    .active_display_info = handle_active_display_info,
    .screenshot_taken = handle_screenshot_taken,
    .app_performance_stats = handle_app_performance_stats,
};

static void
registry_global(void *data,
                struct wl_registry *registry,
                uint32_t name,
                const char *interface,
                uint32_t version)
{
    printf("[%u] %s v%u\n",
           name,
           interface,
           version);

    /* Añade esta comprobación para enlazar la interfaz a tu variable */
    if (strcmp(interface, "gamescope_control") == 0)
    {
        gamescope = wl_registry_bind(registry, 
                                     name, 
                                     &gamescope_control_interface, 
                                     version);

        gamescope_control_add_listener(gamescope, &gamescope_listener, NULL);                             
    }
}

static void
registry_remove(void *data,
                struct wl_registry *registry,
                uint32_t name)
{
}

static const struct wl_registry_listener registry_listener =
{
    .global = registry_global,
    .global_remove = registry_remove
};

int main(void)
{
    struct wl_display *display;
    struct wl_registry *registry;

    display = wl_display_connect(NULL);

    if (!display)
    {
        fprintf(stderr,
                "No se pudo conectar a Wayland\n");
        return 1;
    }

    printf("Conectado a Wayland\n");

    registry = wl_display_get_registry(display);

    wl_registry_add_listener(
        registry,
        &registry_listener,
        NULL);

    wl_display_roundtrip(display);

    if (gamescope)
    {
        printf("\nOK: gamescope_control registrado\n");
        printf("\n--- Pidiendo captura de pantalla ---\n");
        // Tipo 3 = GAMESCOPE_CONTROL_SCREENSHOT_TYPE_FULL_COMPOSITION (Todo lo que se ve en pantalla)
        // Flag 1 = GAMESCOPE_CONTROL_SCREENSHOT_FLAGS_DUMMY
        gamescope_control_take_screenshot(
            gamescope, 
            "./captura_gamescope.png", 
            GAMESCOPE_CONTROL_SCREENSHOT_TYPE_FULL_COMPOSITION, 
            GAMESCOPE_CONTROL_SCREENSHOT_FLAGS_DUMMY
        );
        printf("--- Cambiando límite de FPS a 100 ---\n");
        // Limitamos a 100 FPS
        // Flag 1 = Comportamiento normal
        gamescope_control_set_app_target_refresh_cycle(
            gamescope, 
            100, 
            1
        );
        // Enviamos la petición
        wl_display_flush(display);
        wl_display_roundtrip(display);

        // ¡EL TRUCO! Pausamos el programa 15 segundos antes de salir
        printf("Manteniendo el límite durante 15 segundos...\n");
        sleep(15);
        
        printf("Fin del límite. Cerrando programa.\n");
        printf("--- Solicitando estadísticas de rendimiento ---\n");
        // El App ID suele depender de la ventana, si pasamos 0 suele dar la general o la enfocada.
        gamescope_control_request_app_performance_stats(gamescope, 0);
        // Enviamos todas nuestras peticiones al servidor Wayland
        wl_display_flush(display);

        // Esperamos a recibir los eventos (bloquea hasta recibir algo)
        // Lo ejecutamos un par de veces para asegurar que llegan las respuestas
        wl_display_roundtrip(display);
        wl_display_roundtrip(display);
    }
    else
    {
        printf("\nERROR: gamescope_control NO encontrado\n");
    }

    wl_registry_destroy(registry);
    wl_display_disconnect(display);

    return 0;
}