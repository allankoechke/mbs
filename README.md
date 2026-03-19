# mantis-script

Small expression language evaluated against a `nlohmann::json` context (`@vars`, literals, `^` power, Python-style `"x" * n` string repeat, `//` comments).

## Build

```bash
cmake -B build -S .
cmake --build build --config Release
cd build && ctest -C Release --output-on-failure
```

Or run the test binary: `build/Release/mantis_tests.exe` (MSVC) or `build/mantis_tests` (single-config generators).

## Tests

- [`tests/test_script.cpp`](tests/test_script.cpp) — core language behavior.
- [`tests/test_extended.cpp`](tests/test_extended.cpp) — cparse-style numeric/boolean/string/map cases (adapted for `@` context and `^` = power), multiline/`//` comments, and `test()` syntax/semantic checks. See [cparse `test-shunting-yard.cpp`](https://github.com/cparse/cparse/blob/master/test-shunting-yard.cpp) for the original reference (many operators differ, e.g. no `<<`, `&`, `|`; no string+number).

## API

- `mantis::test(source)` — parse + semantic validation (unknown methods, arity).
- `mantis::eval_val(source, context)` — full `json` result; invalid operand combinations yield JSON `null`.
- `mantis::eval_true(source, context)` — boolean via truthiness rules.

## Operators

- `^` — power; **both operands must be numbers**, else `null` (e.g. `"a" ^ 2` → `null`).
- `*` — number×number; or **string×integer** / **integer×string** replication (non-integral multiplier → `null`).
