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

**Run the sample program** — target `mbs-example`, source [`examples/main.cpp`](examples/main.cpp). After a normal build:

```bash
./build/mbs-example
# MSVC multi-config:  build/Release/mbs-example.exe
```

**Expression snippets** (evaluated with a JSON context object for `@` names):

| Expression | Notes |
|------------|--------|
| `1 + 2 * 3` | Arithmetic precedence. |
| `2 ^ 10` | Power; **both** operands must be numbers or the result is JSON `null`. |
| `@count > 0` | Context field `count` from the JSON object. |
| `"hi" * 3` | String repeat (integer multiplier). |
| `// comment` | Line comments. |

**Minimal C++** (`#include <mbs/script.hpp>`, link library `mbs`, and `nlohmann_json`):

```cpp
#include <mbs/script.hpp>
#include <nlohmann/json.hpp>
#include <variant>

nlohmann::json ctx = {{"pi", 3.14}, {"ok", true}};
auto r = mbs::eval_val("1 + 1 + @pi", ctx);
if (std::holds_alternative<mbs::EvalOk>(r)) {
    // std::get<mbs::EvalOk>(r).value  →  json number ~7.14
} else {
    const auto& err = std::get<mbs::EvalErr>(r);
    // err.error, err.loc (line/column when available)
}

mbs::TestResult t = mbs::test("@missing.method()");   // parse + semantic checks only
mbs::EvalBoolResult b = mbs::eval_true("@ok", ctx);   // b.ok, b.value, b.error
```

More behavior is covered in [`tests/test_script.cpp`](tests/test_script.cpp) and [`tests/test_extended.cpp`](tests/test_extended.cpp).
