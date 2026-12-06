#include <iostream>
#include <string>
#include <vector>
#include <getopt.h>
#include "Image/Image.h"
#include "display-wayland/display.h"
#include "Image/filter.h"
#define STB_IMAGE_IMPLEMENTATION

using namespace std;
using filter_function = Image& (*)(Image&);

filter_function find_filter(const string& name) {
    if (name == "red")   return RedFilter;
    if (name == "green") return GreenFilter;
    if (name == "blue")  return BlueFilter;
    if (name == "blur")  return BlurFilter;
    return nullptr;
}

void print_help(const char* program) {
    cout << "usage: " << program << " [options] [image]\n"
            "\n"
            "Shows an image in a Wayland window.\n"
            "\n"
            "options:\n"
            "  -f, --filter NAME   apply a filter: red, green, blue or blur\n"
            "                      can be repeated\n"
            "  -t, --title TEXT    window title (default: the image's file name)\n"
            "      --fullscreen    start in fullscreen\n"
            "  -i, --info          print the image's size and exit, without opening a window\n"
            "  -h, --help          show this help and exit\n"
            "\n"
            "keys: F/F11 fullscreen, Esc leave fullscreen, M minimize, Q close\n";
}

constexpr int OPTION_FULLSCREEN = 256;

int main(int argc, char* argv[]) {
    vector<filter_function> filters;
    string title;
    bool fullscreen = false;
    bool info = false;

    // getopt_long reads the options
    const struct option long_options[] = {
        {"filter",     required_argument, nullptr, 'f'},
        {"title",      required_argument, nullptr, 't'},
        {"fullscreen", no_argument,       nullptr, OPTION_FULLSCREEN},
        {"info",       no_argument,       nullptr, 'i'},
        {"help",       no_argument,       nullptr, 'h'},
        {nullptr,      0,                 nullptr, 0}
    };

    int option;
    while ((option = getopt_long(argc, argv, "f:t:ih", long_options, nullptr)) != -1) {
        switch (option) {
        case 'f': {
            filter_function filter = find_filter(optarg); // optarg is the options value
            if (!filter) {
                cerr << "error: unknown filter '" << optarg << "' (use red, green, blue or blur)" << endl;
                return 1;
            }
            filters.push_back(filter);
            break;
        }
        case 't':
            title = optarg;
            break;
        case OPTION_FULLSCREEN:
            fullscreen = true;
            break;
        case 'i':
            info = true;
            break;
        case 'h':
            print_help(argv[0]);
            return 0;
        default:
            // unknown option or missing value
            cerr << "run '" << argv[0] << " --help' for usage" << endl;
            return 1;
        }
    }

    // whatever is left after the options is the image path
    if (argc - optind > 1) {
        cerr << "error: only one image can be shown at a time" << endl;
        return 1;
    }
    const std::string path = optind < argc ? argv[optind] : "website.jpg";

    // default title is the file name
    if (title.empty()) {
        title = path.substr(path.find_last_of('/') + 1);
    }

    // added try catch to handle image loading errors since I'm 
    // lowk slow and constantly try to run from root
    try {
        Image image = Image(path);
        if (info) {
            cout << path << ": " << image.get_width() << "x" << image.get_height() << ", " << (image.has_alpha() ? "has" : "no") << " alpha" << endl;
            
            return 0;
        }

        for (filter_function filter : filters) {
            filter(image);
        }

        struct display_options options = {
            .title = title.c_str(),
            .fullscreen = fullscreen
        };

        display_window_buffer(
            image.get_width(),
            image.get_height(),
            image.get_channels(),
            image.get_shared_memory(),
            &options
        );
    } catch (const std::exception& e) {
        cerr << "error: " << e.what() << endl;
        return 1;
    }

    return 0;

}