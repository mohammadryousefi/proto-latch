#include <example_project/messaging/application_message.hpp>

#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <variant>

namespace {

using example_project::messaging::decode;
using example_project::messaging::encode;
using example_project::telemetry::sensors::Reading;

void writeReading(const char* path) {
    const auto bytes = encode(Reading{731, -28});
    std::ofstream output(path, std::ios::binary);
    output << bytes;
    output.close();
    if (!output) {
        throw std::runtime_error("Could not write the Protobuf envelope");
    }
}

void readReading(const char* path) {
    std::ifstream input(path, std::ios::binary);
    std::ostringstream bytes;
    if (!input || !(bytes << input.rdbuf())) {
        throw std::runtime_error("Could not read the Protobuf envelope");
    }

    const auto payload = decode(bytes.str());
    const auto* reading = std::get_if<Reading>(&payload);
    if (reading == nullptr) {
        throw std::runtime_error("Expected a reading in the Protobuf envelope");
    }
    std::cout << reading->sensorId << ' ' << reading->value << '\n';
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: protolatch_example_wire_exchange <write|read> PATH\n";
        return EXIT_FAILURE;
    }

    try {
        const std::string_view operation(argv[1]);
        if (operation == "write") {
            writeReading(argv[2]);
        } else if (operation == "read") {
            readReading(argv[2]);
        } else {
            std::cerr << "Unknown operation " << operation << '\n';
            return EXIT_FAILURE;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
