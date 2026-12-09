#include <cstdlib>


int main() {
    // Test 1. Loading normally
    std::system("./ImageViewer");

    // Test 2. Filters 
    // Each render, the image should display with a different filter.
    std::system("./ImageViewer -f red");
    std::system("./ImageViewer -f blue");
    std::system("./ImageViewer -f green");
    std::system("./ImageViewer -f blur");


    // Test 3 Invalid Input
    std::system("./ImageViewer fdsfsd");

    // Test 4 Unsupported File type
    std::system("./ImageViewer unsupported_image.webp");
    
    // Test 5: Corrupted File
    std::system("./ImageViewer corrupted_file.png");
}