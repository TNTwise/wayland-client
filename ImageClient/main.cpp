#include <iostream>
#include "Image/Image.h"
#include "display-wayland/display.h"
#include "Image/filter.h"
#define STB_IMAGE_IMPLEMENTATION

using namespace std;

int main(int argc, char* argv[]) {
    const std::string path = argc > 1 ? argv[1] : "website.jpg";

    // added try catch to handle image loading errors since I'm 
    // lowk slow and constantly try to run from root
    try {
        Image image = Image(path);
        // image = RedFilter(image);

        // cout << image.get_height() << endl;
        // draw_color();
        // int fd = image.get_shared_memory();

        display_window_buffer(
            image.get_width(),
            image.get_height(),
            image.get_channels(),
            image.get_shared_memory()
        );
    } catch (const std::exception& e) {
        cerr << "error: " << e.what() << endl;
        return 1;
    }

    return 0;

}