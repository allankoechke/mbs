#pragma once

#include "ast.hpp"

#include <nlohmann/json.hpp>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace mbs {

inline constexpr std::size_t MAX_STRING_SIZE = 1 * 1024 * 1024;
inline constexpr int MAX_EVAL_DEPTH = 512;

struct EvalError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

/// Error message if invalid, else empty.
std::optional<std::string> semantic_check(const ast::Expr& expr);

nlohmann::json eval_expr(const ast::Expr& expr, const nlohmann::json& context);

bool json_truthy(const nlohmann::json& j);

}  // namespace mbs
