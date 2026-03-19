#pragma once

#include "ast.hpp"

#include <nlohmann/json.hpp>
#include <memory>
#include <optional>
#include <string>

namespace mantis {

/// Error message if invalid, else empty.
std::optional<std::string> semantic_check(const ast::Expr& expr);

nlohmann::json eval_expr(const ast::Expr& expr, const nlohmann::json& context);

bool json_truthy(const nlohmann::json& j);

}  // namespace mantis
