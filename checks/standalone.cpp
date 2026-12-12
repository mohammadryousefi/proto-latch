#include <protobuf_templates/codec.hpp>
#include <protobuf_templates/comms.hpp>
#include <protobuf_templates/serialization.hpp>
#include <send.hpp>

#include <cstdlib>

int main() {
    const int input = 42;
    return protobuf_templates::convert<int, long>(input) == input
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
