#include "stb_image.h"
#include "Image.h"
#include <string>
#include <syscall.h>
#include <unistd.h>
#include <sys/mman.h>
#include <array>
#include <stdexcept>
using namespace std;

Image::Image(const string &file_path) : file_path{file_path} {
    int width, height, source_channels;
    this->image_bytes = stbi_load(file_path.c_str(), &width, &height, &source_channels, 4);
    if (this->image_bytes == nullptr) {
        throw runtime_error("could not load '" + file_path + "': " + stbi_failure_reason());
    }
    this->width = width;
    this->height = height;
    this->channels = 4;
    this->contains_alpha = source_channels == 2 || source_channels == 4;
}
Image::Image(const Image& image) : Image{image.file_path} {}

Image& Image::operator=(const Image& other){
    return *this;
}

int Image::get_height() const {
    return this->height;
}

int Image::get_width() const {
    return this->width;
}

int Image::get_channels() const {
    return this->channels;
}

bool Image::has_alpha() const {
    return this->contains_alpha;
}

u_int8_t* Image::get_pixel_location(int x, int y) const {
    return this->image_bytes + (x + get_width() * y) * get_channels();
}

int Image::get_shared_memory() const {
    // open an anonymous file and write some zero bytes to it
    int fd = syscall(SYS_memfd_create, "buffer", 0);
    constexpr int bytes_per_pixel = 4;
    int stride = get_width() * bytes_per_pixel;
    int size = stride * get_height();  // bytes
    ftruncate(fd, size);

    // map it to the memory
    unsigned char *data = static_cast<unsigned char*>(mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));

    // we need to make this into a function to write pixel data.
    // write to that memory.
    for (int y = 0; y < get_height(); y++) {
    for (int x = 0; x < get_width(); x++) {

        struct pixel {
            // little-endian ARGB
            unsigned char blue;
            unsigned char green;
            unsigned char red;
            unsigned char alpha;
        } *px = (struct pixel *) (data + y * stride + x * bytes_per_pixel);
        
        px->alpha = 255;
        px->red = get_red_value(x,y);
        px->green = get_green_value(x,y);
        px->blue = get_blue_value(x,y);
        }
    }

    return fd;
}

Image::~Image() {
    stbi_image_free(this->image_bytes);
}





void Image::validate_x_y(int x, int y) const {
    assert(x < width && x >= 0);
    assert(y < height && y >= 0);
}

void Image::validate_c(int c) const {
    assert (c <= channels && c >= 0);
}

void Image::validate_v(int v) const {
    assert (v <= 255 && v >= 0);
}

int Image::get_pixel_value(int x, int y, int c) const {
    validate_x_y(x, y);
    validate_c(c);
    return get_pixel_location(x, y)[c];
}

int Image::get_red_value(int x, int y) const {
    validate_x_y(x, y);
    return get_pixel_location(x, y)[0];
}

int Image::get_green_value(int x, int y) const {
    validate_x_y(x, y);
    return get_pixel_location(x, y)[1];
}

int Image::get_blue_value(int x, int y) const {
   validate_x_y(x, y);
    return get_pixel_location(x, y)[2]; 
}

int Image::get_alpha_value(int x, int y) const {
    assert(contains_alpha == true);
    validate_x_y(x, y);
    return get_pixel_location(x, y)[3];
}



void Image::modify_pixel(int x, int y, int r, int g, int b) {
    validate_x_y(x, y);
    validate_v(r);
    validate_v(g);
    validate_v(b);
    u_int8_t* pxl_offset = get_pixel_location(x, y);
    pxl_offset[0] = r;
    pxl_offset[1] = g;
    pxl_offset[2] = b;
}

void Image::modify_pixel(int x, int y, int c, int v) {
    validate_x_y(x, y);
    validate_c(c);
    validate_v(v);
    u_int8_t* pxl_offset = get_pixel_location(x, y);
    pxl_offset[c] = v;
}