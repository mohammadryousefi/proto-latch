#include <wireflow/codec.hpp>

#include <cstdlib>

int main() {
    const int input = 42;
    return wireflow::convert<int, long>(input) == input
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
