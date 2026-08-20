#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace mbs {
    struct SourceLocation {
        std::size_t line{1};
        std::size_t column{1};
    };

    struct TestResult {
        bool ok{false};
        std::string error;
        std::optional<SourceLocation> loc;
    };

    /// Lex + parse + static checks (unknown methods / bad arity).
    TestResult test(std::string_view source, std::size_t max_source_length = 0);

    struct EvalOk {
        nlohmann::json value;
    };

    struct EvalErr {
        std::string error;
        std::optional<SourceLocation> loc;
    };

    using EvalValueResult = std::variant<EvalOk, EvalErr>;

    EvalValueResult eval_val(std::string_view source, const nlohmann::json &context,
                             std::size_t max_source_length = 0);

    struct EvalBoolResult {
        bool ok{false};
        bool value{false};
        std::string error;
        std::optional<SourceLocation> loc;
    };

    EvalBoolResult eval_true(std::string_view source, const nlohmann::json &context,
                             std::size_t max_source_length = 0);
} // namespace mbs
