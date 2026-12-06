#include "Image.h"
#include "filter.h"
#include <vector>

Image& RedFilter(Image& image) {
    for (int i = 0; i < image.get_width(); i++) {
        for (int j = 0; j < image.get_height(); j++) {
            image.modify_pixel(i, j, image.get_red_value(i, j), 0, 0);
        }
    }
    return image;
}

Image& GreenFilter(Image& image) {
    for (int i = 0; i < image.get_width(); i++) {
        for (int j = 0; j < image.get_height(); j++) {
            image.modify_pixel(i, j, 0, image.get_green_value(i, j), 0);
        }
    }
    return image;
}

Image& BlueFilter(Image& image) {
    for (int i = 0; i < image.get_width(); i++) {
        for (int j = 0; j < image.get_height(); j++) {
            image.modify_pixel(i, j, 0, 0, image.get_blue_value(i, j));
        }
    }
    return image;
}

Image& BlurFilter(Image& image) {
    int stride = 1;
    int width = image.get_width();
    int height = image.get_height();
    int channel_count = image.get_channels();
    std::vector<int> original(width * height * channel_count);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            for (int c = 0; c < channel_count; c++) {
                original[(y * width + x) * channel_count + c] = image.get_pixel_value(x, y, c);
            }
        }
    }

    for (int i = stride; i < width - stride; i++) {
        for (int j = stride; j < height - stride; j++) {

            for (int channels = 0; channels < channel_count; channels++) {
                int average = 0;
                for (int x = i-1; x <= i+1; x++) {
                    for (int y = j-1; y <= j+1; y++) {
                        average += original[(y * width + x) * channel_count + channels];
                    }
                }
                average = average / 9;

                image.modify_pixel(i, j, channels, average);
            }
        }
    }
    return image;
}
