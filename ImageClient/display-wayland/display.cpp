// this should be restructed into an actual class

// would like to make note, wayland shells are depricated.
// We use xdg desktop shell (x desktop group)
// this is standard among linux desktops, but requires extra bullshit
#include <stdio.h>
#include <string.h>


#include <syscall.h>
#include <unistd.h>
#include <sys/mman.h>
#include <linux/input-event-codes.h>
#include <wayland-client.h>
#include "xdg-shell-client-protocol.h"
#include "display.h"


// dont worry about this.
// we gotta play ping pong with xdg so it knows we exist.
void sh_ping(void* data, struct xdg_wm_base* sh, uint32_t ser) {
    xdg_wm_base_pong(sh, ser);
}

struct xdg_wm_base_listener sh_list = {
    .ping = sh_ping
};

// this is the window itself.
// this allows us to set properties, like title and such.
// we could add listeners to it, like when the window is opened or closed, or when a keyboard input happens
// for what we want to do (display image), we dont need that
// nvm we need the listeners.
// look here: https://wayland-book.com/xdg-shell-basics.html
struct xdg_toplevel* top;



struct wl_compositor *compositor;
struct wl_shm *shm;
struct xdg_wm_base* shell;

// input devices
struct wl_seat* seat;
struct wl_keyboard* keyboard;

// global so the configure listener can attach the buffer
struct wl_surface *surface;
struct wl_buffer *buffer;

bool fullscreen = false;
bool running = true; // set to false to close the window


void minimize_window() {
    xdg_toplevel_set_minimized(top);
}

void toggle_fullscreen() {
    if (fullscreen) {
        xdg_toplevel_unset_fullscreen(top);
    } else {
        xdg_toplevel_set_fullscreen(top, NULL); // NULL lets the compositor pick the monitor
    }
}

void close_window() {
    running = false;
}


// the compositor sends this when the window should change
// we have to ack it before attaching a buffer or else we'll have a protocol error
void xdg_surface_configure(void* data, struct xdg_surface* xdgsurface, uint32_t serial) {
    xdg_surface_ack_configure(xdgsurface, serial);
    wl_surface_attach(surface, buffer, 0, 0);
    wl_surface_commit(surface);
}

struct xdg_surface_listener xdg_surface_list = {
    .configure = xdg_surface_configure
};

// states what the current window is in
void toplevel_configure(void* data, struct xdg_toplevel* toplevel, int32_t width, int32_t height, struct wl_array* states) {
    fullscreen = false;
    uint32_t* state = static_cast<uint32_t*>(states->data);
    for (size_t i = 0; i < states->size / sizeof(uint32_t); i++) {
        if (state[i] == XDG_TOPLEVEL_STATE_FULLSCREEN) {
            fullscreen = true;
        }
    }
}

// alt+f4
void toplevel_close(void* data, struct xdg_toplevel* toplevel) {
    close_window();
}

struct xdg_toplevel_listener top_list = {
    .configure = toplevel_configure,
    .close = toplevel_close
};


// the keymap turns key codes into letters and has to be closed after we get it to prevent memory leaks
void keyboard_keymap(void* data, struct wl_keyboard* kb, uint32_t format, int32_t fd, uint32_t size) {
    close(fd);
}

void keyboard_enter(void* data, struct wl_keyboard* kb, uint32_t serial, struct wl_surface* srfc, struct wl_array* keys) {}
void keyboard_leave(void* data, struct wl_keyboard* kb, uint32_t serial, struct wl_surface* srfc) {}
void keyboard_key(void* data, struct wl_keyboard* kb, uint32_t serial, uint32_t time, uint32_t key, uint32_t state) {
    if (state != WL_KEYBOARD_KEY_STATE_PRESSED) {
        return;
    }
    if (key == KEY_F11 || key == KEY_F) {
        toggle_fullscreen();
    } else if (key == KEY_ESC && fullscreen) {
        toggle_fullscreen();
    } else if (key == KEY_M) {
        minimize_window();
    } else if (key == KEY_Q) {
        close_window();
    }
}

void keyboard_modifiers(void* data, struct wl_keyboard* kb, uint32_t serial, uint32_t depressed, uint32_t latched, uint32_t locked, uint32_t group) {}

struct wl_keyboard_listener kb_list = {
    .keymap = keyboard_keymap,
    .enter = keyboard_enter,
    .leave = keyboard_leave,
    .key = keyboard_key,
    .modifiers = keyboard_modifiers
};

// tells us which input devices the seat has
void seat_capabilities(void* data, struct wl_seat* seat, uint32_t capabilities) {
    if ((capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && !keyboard) {
        keyboard = wl_seat_get_keyboard(seat);
        wl_keyboard_add_listener(keyboard, &kb_list, 0);
    }
}

struct wl_seat_listener seat_list = {
    .capabilities = seat_capabilities
};


void registry_global_handler
(
    void *data,
    struct wl_registry *registry,
    uint32_t name,
    const char *interface,
    uint32_t version
) {
    if (strcmp(interface, "wl_compositor") == 0) {
        compositor = static_cast<wl_compositor*>(wl_registry_bind(registry, name,
            &wl_compositor_interface, 3));
    } else if (strcmp(interface, "wl_shm") == 0) {
        shm = static_cast<wl_shm*>(wl_registry_bind(registry, name,
            &wl_shm_interface, 1));
    } else if (strcmp(interface, "xdg_wm_base") == 0) {
        shell = static_cast<xdg_wm_base*>(wl_registry_bind(registry, name, &xdg_wm_base_interface, 1));
        xdg_wm_base_add_listener(shell, &sh_list, 0);
    } else if (strcmp(interface, "wl_seat") == 0) {
        seat = static_cast<wl_seat*>(wl_registry_bind(registry, name, &wl_seat_interface, 1));
        wl_seat_add_listener(seat, &seat_list, 0);
    }
}


void registry_global_remove_handler
(
    void *data,
    struct wl_registry *registry,
    uint32_t name
) {}

const struct wl_registry_listener registry_listener = {
    .global = registry_global_handler,
    .global_remove = registry_global_remove_handler
};


/**
Displays a color, given a width and height
*/
void display_window_buffer(
    int32_t width,
    int32_t height,
    int bpp,
    int fd
)
{
    int stride = width * bpp; // ARGB8888 uses 4 bytes per pixel; Wayland stride is bytes per row.
    int size = stride * height;  // bytes
    // The core global object. This is a special singleton object. It is used for internal Wayland protocol features.
    // 0 is the display. Usually set by the WAYLAND_DISPLAY env var.
    // 0 means it will display on your current WAYLAND environment.
    struct wl_display *display = wl_display_connect(0);
    struct wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_listener, NULL);

    // wait for the "initial" set of globals to appear
    wl_display_roundtrip(display);

    // This is a surface.
    // A surface is just a bunch of pixels
    // it has many requests it can do to the server, like destroy, and damage
    surface = wl_compositor_create_surface(compositor);
    

    // turn it into a shared memory pool
    // This takes in FD, which we can write to by modifying data itself.
    struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, size);

    // allocate the buffer in that pool
    // this is where we can draw pixels to the screen!
    // Changing A to X makes it a black window!
    buffer = wl_shm_pool_create_buffer(pool,
        0, width, height, stride, WL_SHM_FORMAT_ARGB8888);
        
    // all the XDG specific stuff
    struct xdg_surface* xdgsurface = xdg_wm_base_get_xdg_surface(shell, surface);
    xdg_surface_add_listener(xdgsurface, &xdg_surface_list, 0);
    top = xdg_surface_get_toplevel(xdgsurface);
    xdg_toplevel_add_listener(top, &top_list, 0);
    xdg_toplevel_set_title(top, "Hello Worl");


    wl_surface_attach(surface, buffer, 0, 0); 
    wl_surface_commit(surface); // commit to the wayland compositr

    while (running && wl_display_dispatch(display) != -1) {
    /* This space deliberately left blank */
    }

    wl_display_disconnect(display);
}

