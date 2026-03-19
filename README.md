# mbs-script

Small expression language evaluated against a `nlohmann::json` context (`@vars`, literals, `^` power, Python-style `"x" * n` string repeat, `//` comments).

## Build

```bash
cmake -B build -S .
cmake --build build --config Release
cd build && ctest -C Release --output-on-failure
```

Or run the test binary: `build/Release/mbs_tests.exe` (MSVC) or `build/mbs_tests` (single-config generators).

## API

- `mbs::test(source)` — parse + semantic validation (unknown methods, arity).
- `mbs::eval_val(source, context)` — full `json` result; invalid operand combinations yield JSON `null`.
- `mbs::eval_true(source, context)` — boolean via truthiness rules.

## Examples
