#pragma once

#include "evaluator.hpp"

#include <string_view>

namespace mbs {

using Args = std::vector<Value>;
using BuiltinFn = json (*)(EvalCtx& ctx, const json& self, const Args& args);

struct Builtin {
  const char* name;
  int min_args;
  int max_args;
  BuiltinFn fn;
};

const std::vector<Builtin>& builtins();
int find_builtin(std::string_view name);

}  // namespace mbs
