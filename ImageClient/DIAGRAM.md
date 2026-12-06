```mermaid
classDiagram
direction TB

class main {
    <<application>>
    +main(...)
}

class Image {
    -width : int
    -height : int
    -channels : int
    -image_bytes : uint8_t*
    +Image(file_path: string&)
    +get_width() int
    +get_height() int
    +get_shared_memory() int
    +modify_pixel(...)
}

class Filters {
    <<namespace>>
    +RedFilter(image: Image&) Image&
    +GreenFilter(image: Image&) Image&
    +BlueFilter(image: Image&) Image&
    +BlurFilter(image: Image&) Image&
}

class display_wayland {
    <<C API>>
    +display_window_buffer(...)
}

main ..> Image : creates
main ..> Filters : applies
main ..> display_wayland : displays
Filters ..> Image : modifies
display_wayland ..> Image : receives pixels
```
