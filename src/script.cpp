#include "../include/mbs/script.hpp"

#include "evaluator.hpp"
#include "parser.hpp"

#include <algorithm>
#include <limits>

namespace mbs {

namespace {

Options with_source_limit(Options o, std::size_t max_source_length) {
  if (max_source_length > 0) o.max_source_length = max_source_length;
  return o;
}

ast::ExprPtr build(std::string_view source, const Program& p) {
  const auto limit = std::min<std::size_t>(p.options->max_source_length, std::numeric_limits<std::uint32_t>::max());
  if (source.size() > limit) throw std::runtime_error("source exceeds maximum length");
  auto root = parse(source, *p.options);
  resolve(*root, p);
  fold_constants(root, p);
  return root;
}

EvalErr to_err(const std::exception& ex, std::string_view source) {
  if (const auto* pe = dynamic_cast<const ParseError*>(&ex)) return EvalErr{pe->what(), locate(source, pe->begin)};
  if (const auto* ee = dynamic_cast<const EvalError*>(&ex)) return EvalErr{ee->what(), locate(source, ee->span.begin)};
  return EvalErr{ex.what(), std::nullopt};
}

EvalValueResult run(std::string_view source, const json& context, const Program& p) {
  try {
    const auto root = build(source, p);
    return EvalOk{evaluate(*root, context, p)};
  } catch (const std::exception& ex) {
    return to_err(ex, source);
  }
}

EvalBoolResult to_bool(const EvalValueResult& r) {
  if (const auto* err = std::get_if<EvalErr>(&r)) return EvalBoolResult{false, false, err->error, err->loc};
  return EvalBoolResult{true, json_truthy(std::get<EvalOk>(r).value), {}, std::nullopt};
}

}  // namespace

TestResult test(std::string_view source, std::size_t max_source_length) {
  const Options o = with_source_limit(Options{}, max_source_length);
  try {
    build(source, Program{&o, nullptr});
    return TestResult{true, {}, std::nullopt};
  } catch (const std::exception& ex) {
    auto err = to_err(ex, source);
    return TestResult{false, std::move(err.error), err.loc};
  }
}

EvalValueResult eval_val(std::string_view source, const json& context, std::size_t max_source_length) {
  const Options o = with_source_limit(Options{}, max_source_length);
  return run(source, context, Program{&o, nullptr});
}

EvalBoolResult eval_true(std::string_view source, const json& context, std::size_t max_source_length) {
  return to_bool(eval_val(source, context, max_source_length));
}

CompiledExpr Script::compile(std::string_view source, std::size_t max_source_length) const {
  const Options o = with_source_limit(options_, max_source_length);
  CompiledExpr compiled;
  compiled.ast_ = build(source, Program{&o, &functions_});
  compiled.source_ = std::string(source);
  return compiled;
}

EvalValueResult Script::eval_val(const CompiledExpr& compiled, const json& context) const {
  if (!compiled.ast_) return EvalErr{"expression not compiled", std::nullopt};
  try {
    return EvalOk{evaluate(*compiled.ast_, context, Program{&options_, &functions_})};
  } catch (const std::exception& ex) {
    return to_err(ex, compiled.source_);
  }
}

EvalBoolResult Script::eval_true(const CompiledExpr& compiled, const json& context) const {
  return to_bool(eval_val(compiled, context));
}

EvalValueResult Script::eval_val(std::string_view source, const json& context, std::size_t max_source_length) const {
  const Options o = with_source_limit(options_, max_source_length);
  return run(source, context, Program{&o, &functions_});
}

EvalBoolResult Script::eval_true(std::string_view source, const json& context, std::size_t max_source_length) const {
  return to_bool(eval_val(source, context, max_source_length));
}

void Script::register_function(std::string name, FunctionDef fn) { functions_[std::move(name)] = std::move(fn); }

}  // namespace mbs
