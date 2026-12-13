#include <protolatch/codec.hpp>

#include <cstdlib>

int main() {
    const int input = 42;
    return protolatch::convert<int, long>(input) == input
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
