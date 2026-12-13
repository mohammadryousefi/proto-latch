import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class WireExchangeTests(unittest.TestCase):
    def run_exchange(self, executable, command, path):
        result = subprocess.run(
            [str(executable), command, path.name], cwd=str(path.parent),
            capture_output=True, text=True, timeout=10,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        return result.stdout

    def test_cpp_python_round_trip(self):
        executable_path = os.environ.get("PROTOLATCH_CPP_EXCHANGE")
        if not executable_path:
            self.skipTest("Set PROTOLATCH_CPP_EXCHANGE to the C++ wire exchange executable")
        executable = Path(executable_path).resolve()

        from example import ApplicationMessage, Reading, codec

        with tempfile.TemporaryDirectory() as directory:
            request = Path(directory) / "cpp.pb"
            self.run_exchange(executable, "write", request)
            envelope = ApplicationMessage.FromString(request.read_bytes())
            self.assertEqual(envelope.WhichOneof("payload"), "reading")
            reading = codec.convert(envelope, Reading)
            self.assertEqual(reading, Reading(731, -28))

            reply = Reading(reading.sensor_id, reading.value + 1)
            response = Path(directory) / "python.pb"
            response.write_bytes(codec.convert(reply, ApplicationMessage).SerializeToString())
            output = self.run_exchange(executable, "read", response)
            self.assertEqual(output, "731 -27\n")
