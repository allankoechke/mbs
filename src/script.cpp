#include "mantis/script.hpp"

#include "evaluator.hpp"
#include "parser.hpp"

#include <exception>

namespace mantis {

TestResult test(std::string_view source) {
  try {
    auto ast = parse(source);
    auto err = semantic_check(*ast);
    if (err.has_value()) {
      return TestResult{false, *err, std::nullopt};
    }
    return TestResult{true, {}, std::nullopt};
  } catch (const ParseError& ex) {
    return TestResult{false, ex.what(), ex.loc};
  } catch (const std::exception& ex) {
    return TestResult{false, ex.what(), std::nullopt};
  }
}

EvalValueResult eval_val(std::string_view source, const nlohmann::json& context) {
  try {
    auto ast = parse(source);
    auto err = semantic_check(*ast);
    if (err.has_value()) {
      return EvalErr{*err, std::nullopt};
    }
    return EvalOk{eval_expr(*ast, context)};
  } catch (const ParseError& ex) {
    return EvalErr{ex.what(), ex.loc};
  } catch (const std::exception& ex) {
    return EvalErr{ex.what(), std::nullopt};
  }
}

EvalBoolResult eval_true(std::string_view source, const nlohmann::json& context) {
  auto r = eval_val(source, context);
  if (std::holds_alternative<EvalErr>(r)) {
    const auto& e = std::get<EvalErr>(r);
    return EvalBoolResult{false, false, e.error, e.loc};
  }
  const auto& ok = std::get<EvalOk>(r);
  return EvalBoolResult{true, json_truthy(ok.value), {}, std::nullopt};
}

}  // namespace mantis
