// this should be restructed into an actual class

// would like to make note, wayland shells are depricated.
// We use xdg desktop shell (x desktop group)
// this is standard among linux desktops, but requires extra bullshit
// libdecor is for titlebars/windows decor
#include <stdio.h>
#include <string.h>


#include <syscall.h>
#include <unistd.h>
#include <sys/mman.h>
#include <linux/input-event-codes.h>
#include <wayland-client.h>
#include <libdecor.h>
#include "display.h"


// this is the window itself.
// this allows us to set properties, like title and such.
// we could add listeners to it, like when the window is opened or closed, or when a keyboard input happens
// for what we want to do (display image), we dont need that
// nvm we need the listeners.
// look here: https://wayland-book.com/xdg-shell-basics.html
struct libdecor_frame* frame;

// libdecor's connection, it binds xdg_wm_base, basically what we had before with sh_ping and xdg_wm_base
struct libdecor* decor_context;



struct wl_compositor *compositor;
struct wl_shm *shm;

// input devices
struct wl_seat* seat;
struct wl_keyboard* keyboard;

// global so the configure listener can attach the buffer
struct wl_surface *surface;
struct wl_buffer *buffer;
int32_t buffer_width;
int32_t buffer_height;

bool fullscreen = false;
bool running = true; // set to false to close the window


void minimize_window() {
    libdecor_frame_set_minimized(frame);
}

void toggle_fullscreen() {
    if (fullscreen) {
        libdecor_frame_unset_fullscreen(frame);
    } else {
        libdecor_frame_set_fullscreen(frame, NULL); // NULL lets the compositor pick the monitor
    }
}

void close_window() {
    running = false;
}

// the compositor sends this when the window should change
void frame_configure(struct libdecor_frame* frame, struct libdecor_configuration* configuration, void* data) {
    // states what the current window is in
    enum libdecor_window_state window_state;
    if (libdecor_configuration_get_window_state(configuration, &window_state)) {
        fullscreen = window_state & LIBDECOR_WINDOW_STATE_FULLSCREEN;
    }

    // we always use the image's size. in fullscreen the compositor centers it
    struct libdecor_state* state = libdecor_state_new(buffer_width, buffer_height);
    libdecor_frame_commit(frame, state, configuration);
    libdecor_state_free(state);

    wl_surface_attach(surface, buffer, 0, 0);
    wl_surface_damage(surface, 0, 0, buffer_width, buffer_height);
    wl_surface_commit(surface);
}

// the close button or alt+f4
void frame_close(struct libdecor_frame* frame, void* data) {
    close_window();
}

// libdecor asks us to commit when it changes the title bar
void frame_commit(struct libdecor_frame* frame, void* data) {
    wl_surface_commit(surface);
}

void frame_dismiss_popup(struct libdecor_frame* frame, const char* seat_name, void* data) {}

struct libdecor_frame_interface frame_list = {
    .configure = frame_configure,
    .close = frame_close,
    .commit = frame_commit,
    .dismiss_popup = frame_dismiss_popup
};

// something went wrong in libdecor
void decor_error(struct libdecor* context, enum libdecor_error error, const char* message) {
    fprintf(stderr, "libdecor error %d: %s\n", error, message);
    close_window();
}

struct libdecor_interface decor_list = {
    .error = decor_error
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
    int fd,
    const struct display_options* options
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
    buffer = wl_shm_pool_create_buffer(pool, 0, width, height, stride, WL_SHM_FORMAT_ARGB8888);
    buffer_width = width;
    buffer_height = height;

    // all the XDG specific stuff, libdecor makes the xdg_surface/xdg_toplevel
    decor_context = libdecor_new(display, &decor_list);
    frame = libdecor_decorate(decor_context, surface, &frame_list, NULL);
    libdecor_frame_set_title(frame, options->title);
    libdecor_frame_set_app_id(frame, "image-viewer");

    // the image doesn't scale yet, so don't let the window be resized, once it's scaled we can do that
    libdecor_frame_unset_capabilities(frame, LIBDECOR_ACTION_RESIZE);

    // shows the window, the buffer gets attached in frame_configure
    libdecor_frame_map(frame);

    // --fullscreen, same as pressing F
    if (options->fullscreen) {
        libdecor_frame_set_fullscreen(frame, NULL);
    }

    // libdecor_dispatch is wl_display_dispatch, plus libdecor's own events
    while (running && libdecor_dispatch(decor_context, -1) >= 0) {
    /* This space deliberately left blank */
    }

    libdecor_frame_unref(frame);
    libdecor_unref(decor_context);
    wl_display_disconnect(display);
}

