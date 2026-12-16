# API reference

Generate the reference from the ProtoLatch source checkout. The C++ reference
uses Doxygen comments in the public headers. The Python reference uses the
public `Codec` docstrings. The [CMake helper reference](cmake-api.md) describes
schema generation and codec source registration.

## C++ with Doxygen

Run this from the repository root with Doxygen on `PATH`.

```sh
doxygen docs/Doxyfile
```

Open `build-docs/cpp/html/index.html` for `Codec`, `protolatch::convert`,
`EnvelopeBinding`, `EnvelopeField`, `protolatch::to_envelope`,
`protolatch::from_envelope`, and the CMake helper reference.

## Python with pydoc

Python includes `pydoc`. To inspect the installed API in a terminal, run
`python -m pydoc protolatch.Codec`. In Python, the same information is available
with `help(Codec)` after importing it from `protolatch`.

To generate HTML from the checkout, use these PowerShell commands from the
repository root.

```powershell
$env:PYTHONPATH = (Resolve-Path python/src).Path
New-Item -ItemType Directory -Path build-docs/python -Force | Out-Null
Push-Location build-docs/python
try {
    python -m pydoc -w protolatch protolatch.codec protolatch._registration
} finally {
    Pop-Location
}
```

On a POSIX shell, run the same generator from the output directory.

```sh
root="$PWD"
mkdir -p build-docs/python
(cd build-docs/python && PYTHONPATH="$root/python/src" python -m pydoc -w protolatch protolatch.codec protolatch._registration)
```

Open `build-docs/python/protolatch.html`. The `protolatch.codec` page documents
the registration methods, conversions, and exceptions.
