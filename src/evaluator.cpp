#include "evaluator.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <sstream>
#include <string>

namespace mbs {

namespace {

thread_local int t_eval_depth = 0;

struct DepthGuard {
  DepthGuard() {
    if (++t_eval_depth > MAX_EVAL_DEPTH) {
      --t_eval_depth;
      throw EvalError("evaluation depth exceeded (limit 512)");
    }
  }
  ~DepthGuard() { --t_eval_depth; }
  DepthGuard(const DepthGuard&) = delete;
  DepthGuard& operator=(const DepthGuard&) = delete;
};

bool is_integral_number(const nlohmann::json& j, std::int64_t* out) {
  if (!j.is_number()) {
    return false;
  }
  double d = j.get<double>();
  if (std::isnan(d) || std::isinf(d)) {
    return false;
  }
  double intpart = 0;
  if (std::modf(d, &intpart) != 0.0) {
    return false;
  }
  if (intpart < static_cast<double>(std::numeric_limits<std::int64_t>::min()) ||
      intpart >= static_cast<double>(std::numeric_limits<std::int64_t>::max()) + 1.0) {
    return false;
  }
  *out = static_cast<std::int64_t>(intpart);
  return true;
}

std::optional<std::int64_t> repeat_count(const nlohmann::json& j) {
  std::int64_t v = 0;
  if (!is_integral_number(j, &v)) {
    return std::nullopt;
  }
  return v;
}

nlohmann::json repeat_string(const std::string& s, std::int64_t c) {
  if (c <= 0) {
    return std::string();
  }
  if (s.empty()) {
    return std::string();
  }
  if (c > 0 && s.size() > MAX_STRING_SIZE / static_cast<std::size_t>(c)) {
    return nullptr;
  }
  std::string out;
  out.reserve(s.size() * static_cast<std::size_t>(c));
  for (std::int64_t i = 0; i < c; ++i) {
    out += s;
  }
  return out;
}

nlohmann::json json_empty_prop(const nlohmann::json& v) {
  if (v.is_null()) {
    return true;
  }
  if (v.is_boolean()) {
    return false;
  }
  if (v.is_number()) {
    return false;
  }
  if (v.is_string()) {
    return v.get_ref<const std::string&>().empty();
  }
  if (v.is_array()) {
    return v.empty();
  }
  if (v.is_object()) {
    return v.empty();
  }
  return nullptr;
}

nlohmann::json builtin_len(const nlohmann::json& v) {
  if (v.is_string()) {
    return static_cast<nlohmann::json::number_unsigned_t>(v.get_ref<const std::string&>().size());
  }
  if (v.is_array()) {
    return static_cast<nlohmann::json::number_unsigned_t>(v.size());
  }
  if (v.is_number()) {
    return v;
  }
  return nullptr;
}

nlohmann::json builtin_size(const nlohmann::json& v) {
  if (v.is_object() || v.is_array()) {
    return static_cast<nlohmann::json::number_unsigned_t>(v.size());
  }
  if (v.is_string()) {
    return static_cast<nlohmann::json::number_unsigned_t>(v.get_ref<const std::string&>().size());
  }
  return nullptr;
}

nlohmann::json builtin_has(const nlohmann::json& v, const nlohmann::json& arg) {
  if (v.is_object()) {
    if (!arg.is_string()) {
      return nullptr;
    }
    const std::string& k = arg.get_ref<const std::string&>();
    return v.contains(k);
  }
  if (v.is_array()) {
    for (const auto& el : v) {
      if (el == arg) {
        return true;
      }
    }
    return false;
  }
  return nullptr;
}

nlohmann::json call_method(const nlohmann::json& v, const std::string& name,
                           const std::vector<nlohmann::json>& args) {
  if (name == "has") {
    if (args.size() != 1U) {
      return nullptr;
    }
    return builtin_has(v, args[0]);
  }
  if (name == "size") {
    if (args.size() != 0U) {
      return nullptr;
    }
    return builtin_size(v);
  }
  if (name == "len") {
    if (args.size() != 0U) {
      return nullptr;
    }
    return builtin_len(v);
  }
  if (name == "type") {
    if (args.size() != 0U) {
      return nullptr;
    }
    if (v.is_null()) return std::string("null");
    if (v.is_boolean()) return std::string("boolean");
    if (v.is_number()) return std::string("number");
    if (v.is_string()) return std::string("string");
    if (v.is_array()) return std::string("array");
    if (v.is_object()) return std::string("object");
    return nullptr;
  }
  return nullptr;
}

nlohmann::json member_access(const nlohmann::json& v, const std::string& name) {
  if (v.is_null()) {
    return nullptr;
  }
  if (name == "empty") {
    return json_empty_prop(v);
  }
  if (v.is_object()) {
    if (!v.contains(name)) {
      return nullptr;
    }
    return v.at(name);
  }
  return nullptr;
}

nlohmann::json index_access(const nlohmann::json& v, const nlohmann::json& key) {
  if (v.is_null()) {
    return nullptr;
  }
  if (v.is_array()) {
    std::int64_t i = 0;
    if (!is_integral_number(key, &i)) {
      return nullptr;
    }
    if (i < 0) {
      i = static_cast<std::int64_t>(v.size()) + i;
    }
    if (i < 0 || static_cast<std::size_t>(i) >= v.size()) {
      return nullptr;
    }
    return v[static_cast<nlohmann::json::size_type>(i)];
  }
  if (v.is_string()) {
    std::int64_t i = 0;
    if (!is_integral_number(key, &i)) {
      return nullptr;
    }
    const std::string& s = v.get_ref<const std::string&>();
    if (i < 0) {
      i = static_cast<std::int64_t>(s.size()) + i;
    }
    if (i < 0 || static_cast<std::size_t>(i) >= s.size()) {
      return nullptr;
    }
    return std::string(1, s[static_cast<std::size_t>(i)]);
  }
  if (v.is_object() && key.is_string()) {
    const std::string& k = key.get_ref<const std::string&>();
    if (!v.contains(k)) {
      return nullptr;
    }
    return v.at(k);
  }
  return nullptr;
}

nlohmann::json eval_chain(const ast::Expr& expr, const nlohmann::json& context) {
  nlohmann::json v = eval_expr(*expr.chainBase, context);
  for (const ast::Segment& seg : expr.segments) {
    if (seg.kind == ast::Segment::Kind::Member) {
      v = member_access(v, seg.name);
    } else if (seg.kind == ast::Segment::Kind::Method) {
      std::vector<nlohmann::json> args;
      args.reserve(seg.args.size());
      for (const auto& a : seg.args) {
        args.push_back(eval_expr(*a, context));
      }
      v = call_method(v, seg.name, args);
    } else if (seg.kind == ast::Segment::Kind::Index) {
      nlohmann::json key = eval_expr(*seg.indexExpr, context);
      v = index_access(v, key);
    }
  }
  return v;
}

nlohmann::json eval_binary_shortcircuit(ast::BinOp op, const ast::Expr& expr, const nlohmann::json& context) {
  nlohmann::json l = eval_expr(*expr.left, context);
  if (op == ast::BinOp::And) {
    if (!json_truthy(l)) {
      return false;
    }
    return nlohmann::json(json_truthy(eval_expr(*expr.right, context)));
  }
  if (op == ast::BinOp::Or) {
    if (json_truthy(l)) {
      return true;
    }
    return nlohmann::json(json_truthy(eval_expr(*expr.right, context)));
  }
  if (op == ast::BinOp::NullCoalesce) {
    if (!l.is_null()) {
      return l;
    }
    return eval_expr(*expr.right, context);
  }
  nlohmann::json r = eval_expr(*expr.right, context);
  switch (op) {
    case ast::BinOp::Eq:
      return l == r;
    case ast::BinOp::Ne:
      return l != r;
    case ast::BinOp::Lt:
      if (l.is_number() && r.is_number()) {
        return l.get<double>() < r.get<double>();
      }
      if (l.is_string() && r.is_string()) {
        return l.get_ref<const std::string&>() < r.get_ref<const std::string&>();
      }
      return nullptr;
    case ast::BinOp::Le:
      if (l.is_number() && r.is_number()) {
        return l.get<double>() <= r.get<double>();
      }
      if (l.is_string() && r.is_string()) {
        return l.get_ref<const std::string&>() <= r.get_ref<const std::string&>();
      }
      return nullptr;
    case ast::BinOp::Gt:
      if (l.is_number() && r.is_number()) {
        return l.get<double>() > r.get<double>();
      }
      if (l.is_string() && r.is_string()) {
        return l.get_ref<const std::string&>() > r.get_ref<const std::string&>();
      }
      return nullptr;
    case ast::BinOp::Ge:
      if (l.is_number() && r.is_number()) {
        return l.get<double>() >= r.get<double>();
      }
      if (l.is_string() && r.is_string()) {
        return l.get_ref<const std::string&>() >= r.get_ref<const std::string&>();
      }
      return nullptr;
    case ast::BinOp::Add:
      if (l.is_number() && r.is_number()) {
        double result = l.get<double>() + r.get<double>();
        if (!std::isfinite(result)) return nullptr;
        return result;
      }
      if (l.is_string() && r.is_string()) {
        std::string result = l.get_ref<const std::string&>() + r.get_ref<const std::string&>();
        if (result.size() > MAX_STRING_SIZE) return nullptr;
        return result;
      }
      return nullptr;
    case ast::BinOp::Sub:
      if (l.is_number() && r.is_number()) {
        double result = l.get<double>() - r.get<double>();
        if (!std::isfinite(result)) return nullptr;
        return result;
      }
      return nullptr;
    case ast::BinOp::Mul: {
      if (l.is_number() && r.is_number()) {
        double result = l.get<double>() * r.get<double>();
        if (!std::isfinite(result)) return nullptr;
        return result;
      }
      if (l.is_string() && r.is_number()) {
        auto n = repeat_count(r);
        if (!n.has_value()) return nullptr;
        return repeat_string(l.get_ref<const std::string&>(), *n);
      }
      if (l.is_number() && r.is_string()) {
        auto n = repeat_count(l);
        if (!n.has_value()) return nullptr;
        return repeat_string(r.get_ref<const std::string&>(), *n);
      }
      return nullptr;
    }
    case ast::BinOp::Div:
      if (l.is_number() && r.is_number()) {
        double rd = r.get<double>();
        if (rd == 0.0) {
          return nullptr;
        }
        double result = l.get<double>() / rd;
        if (!std::isfinite(result)) return nullptr;
        return result;
      }
      return nullptr;
    case ast::BinOp::Mod:
      if (l.is_number() && r.is_number()) {
        double rd = r.get<double>();
        if (rd == 0.0) {
          return nullptr;
        }
        double result = std::fmod(l.get<double>(), rd);
        if (!std::isfinite(result)) return nullptr;
        return result;
      }
      return nullptr;
    case ast::BinOp::Pow:
      if (l.is_number() && r.is_number()) {
        double result = std::pow(l.get<double>(), r.get<double>());
        if (!std::isfinite(result)) return nullptr;
        return result;
      }
      return nullptr;
    default:
      return nullptr;
  }
}

}  // namespace

bool json_truthy(const nlohmann::json& j) {
  if (j.is_null()) {
    return false;
  }
  if (j.is_boolean()) {
    return j.get<bool>();
  }
  if (j.is_number()) {
    return j.get<double>() != 0.0;
  }
  if (j.is_string()) {
    return !j.get_ref<const std::string&>().empty();
  }
  if (j.is_array()) {
    return !j.empty();
  }
  if (j.is_object()) {
    return !j.empty();
  }
  return false;
}

nlohmann::json eval_expr(const ast::Expr& expr, const nlohmann::json& context) {
  DepthGuard dg;
  switch (expr.kind) {
    case ast::Expr::Kind::Literal:
      return expr.literal;
    case ast::Expr::Kind::ContextVar: {
      if (!context.is_object()) {
        return nullptr;
      }
      if (!context.contains(expr.ctxName)) {
        return nullptr;
      }
      return context.at(expr.ctxName);
    }
    case ast::Expr::Kind::Unary: {
      nlohmann::json c = eval_expr(*expr.child, context);
      if (expr.unOp == ast::UnOp::Not) {
        return !json_truthy(c);
      }
      if (expr.unOp == ast::UnOp::Neg) {
        if (!c.is_number()) {
          return nullptr;
        }
        double result = -c.get<double>();
        if (!std::isfinite(result)) return nullptr;
        return result;
      }
      return nullptr;
    }
    case ast::Expr::Kind::Binary:
      return eval_binary_shortcircuit(expr.binOp, expr, context);
    case ast::Expr::Kind::Chain:
      return eval_chain(expr, context);
    case ast::Expr::Kind::Array: {
      nlohmann::json arr = nlohmann::json::array();
      for (const auto& el : expr.arrayElems) {
        arr.push_back(eval_expr(*el, context));
      }
      return arr;
    }
    case ast::Expr::Kind::Object: {
      nlohmann::json obj = nlohmann::json::object();
      for (const auto& p : expr.objectPairs) {
        obj[p.key] = eval_expr(*p.value, context);
      }
      return obj;
    }
    default:
      return nullptr;
  }
}

namespace {

std::optional<std::string> semantic_check_impl(const ast::Expr& expr) {
  switch (expr.kind) {
    case ast::Expr::Kind::Literal:
    case ast::Expr::Kind::ContextVar:
      return std::nullopt;
    case ast::Expr::Kind::Unary: {
      return semantic_check_impl(*expr.child);
    }
    case ast::Expr::Kind::Binary: {
      auto a = semantic_check_impl(*expr.left);
      if (a.has_value()) {
        return a;
      }
      return semantic_check_impl(*expr.right);
    }
    case ast::Expr::Kind::Chain: {
      if (expr.chainBase) {
        auto b = semantic_check_impl(*expr.chainBase);
        if (b.has_value()) {
          return b;
        }
      }
      for (const ast::Segment& seg : expr.segments) {
        if (seg.kind == ast::Segment::Kind::Method) {
          if (seg.name != "has" && seg.name != "size" && seg.name != "len" && seg.name != "type") {
            return std::string("unknown method: ") + seg.name;
          }
          if (seg.name == "has" && seg.args.size() != 1U) {
            return std::string("has() expects 1 argument, got ") + std::to_string(seg.args.size());
          }
          if ((seg.name == "size" || seg.name == "len" || seg.name == "type") && seg.args.size() != 0U) {
            return seg.name + "() expects no arguments";
          }
          for (const auto& a : seg.args) {
            auto e = semantic_check_impl(*a);
            if (e.has_value()) {
              return e;
            }
          }
        } else if (seg.kind == ast::Segment::Kind::Index) {
          return semantic_check_impl(*seg.indexExpr);
        }
      }
      return std::nullopt;
    }
    case ast::Expr::Kind::Array: {
      for (const auto& el : expr.arrayElems) {
        auto e = semantic_check_impl(*el);
        if (e.has_value()) {
          return e;
        }
      }
      return std::nullopt;
    }
    case ast::Expr::Kind::Object: {
      for (const auto& p : expr.objectPairs) {
        auto e = semantic_check_impl(*p.value);
        if (e.has_value()) {
          return e;
        }
      }
      return std::nullopt;
    }
    default:
      return std::nullopt;
  }
}

}  // namespace

std::optional<std::string> semantic_check(const ast::Expr& expr) { return semantic_check_impl(expr); }

}  // namespace mbs
