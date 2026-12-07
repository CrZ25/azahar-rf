#!/usr/bin/env python3
"""Compile both stages of both bundled Slang shaders with system libshaderc."""
import ctypes as c
from pathlib import Path

lib = c.CDLL("libshaderc.so.1")

def bind(name, result, arguments):
    function = getattr(lib, name)
    function.restype = result
    function.argtypes = arguments
    return function

ptr, st, integer = c.c_void_p, c.c_char_p, c.c_int
init = bind("shaderc_compiler_initialize", ptr, [])
compile_spv = bind("shaderc_compile_into_spv", ptr,
                   [ptr, st, c.c_size_t, integer, st, st, ptr])
status = bind("shaderc_result_get_compilation_status", integer, [ptr])
message = bind("shaderc_result_get_error_message", st, [ptr])
release = bind("shaderc_result_release", None, [ptr])
close = bind("shaderc_compiler_release", None, [ptr])

root = Path(__file__).resolve().parents[2]
assets = root / "src/android/app/src/main/assets/mm3d-interpolation"
compiler = init()
assert compiler
try:
    for file in sorted(assets.glob("*.slang")):
        common, rest = file.read_text().split("#pragma stage vertex")
        vertex, fragment = rest.split("#pragma stage fragment")
        for stage, code in enumerate((vertex, fragment)):
            source = (common + code).encode()
            result = compile_spv(compiler, source, len(source), stage,
                                 str(file).encode(), b"main", None)
            try:
                assert status(result) == 0, message(result).decode()
                print(f"{file.name}: stage {stage} passed")
            finally:
                release(result)
finally:
    close(compiler)
