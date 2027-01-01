#include "glint/placeholder.hpp"

#include <cstring>
#include <iostream>

int main() {
    const char* id = glint::placeholder_id();
    if (id == nullptr || std::strcmp(id, "glint-placeholder") != 0) {
        std::cerr << "placeholder_id returned an unexpected value\n";
        return 1;
    }
    return 0;
}
