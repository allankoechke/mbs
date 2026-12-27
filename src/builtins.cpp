#include "builtins.hpp"

#include "text.hpp"

#include <algorithm>
#include <unordered_map>

namespace mbs {

namespace {

const std::string& str(const json& j) { return j.get_ref<const std::string&>(); }
const json& arg(const Args& a, std::size_t i) { return a[i].get(); }

json make_string(EvalCtx& ctx, std::string s) {
  ctx.check_string(s.size());
  return json(std::move(s));
}

bool str_args(EvalCtx& ctx, const json& self, const Args& a) {
  if (!self.is_string()) return false;
  ctx.work(str(self).size() / 8 + 1);
  for (const auto& v : a)
    if (!v.get().is_string()) return false;
  return true;
}

std::int64_t clamp_index(std::int64_t i, std::int64_t len) { return std::clamp<std::int64_t>(i, 0, len); }
std::int64_t rel_index(std::int64_t i, std::int64_t len) {
  return i < 0 ? std::max<std::int64_t>(len + i, 0) : std::min(i, len);
}

json b_has(EvalCtx& ctx, const json& self, const Args& a) {
  const json& x = arg(a, 0);
  if (self.is_object()) {
    if (!x.is_string()) return ctx.invalid("has() expects a string key");
    return self.contains(str(x));
  }
  if (self.is_array()) {
    for (const auto& el : self)
      if (json_equal(ctx, el, x)) return true;
    return false;
  }
  return ctx.invalid("has() expects an array or object");
}

json b_size(EvalCtx& ctx, const json& self, const Args&) {
  if (self.is_string()) {
    ctx.work(str(self).size() / 8 + 1);
    return static_cast<std::int64_t>(text::length(str(self)));
  }
  if (self.is_array() || self.is_object()) return static_cast<std::int64_t>(self.size());
  return ctx.invalid("size() expects a string, array or object");
}

json b_is_empty(EvalCtx& ctx, const json& self, const Args&) {
  if (self.is_null()) return true;
  if (self.is_string()) return str(self).empty();
  if (self.is_array() || self.is_object()) return self.empty();
  return ctx.invalid("isEmpty() expects a string, array, object or null");
}

json b_type(EvalCtx&, const json& self, const Args&) { return std::string(type_name(self)); }

json b_contains(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("contains() expects strings");
  return text::find(str(self), str(arg(a, 0))) != std::string_view::npos;
}

json b_starts(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("startsWith() expects strings");
  const std::string_view s = str(self), p = str(arg(a, 0));
  return s.substr(0, p.size()) == p;
}

json b_ends(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("endsWith() expects strings");
  const std::string_view s = str(self), p = str(arg(a, 0));
  return s.size() >= p.size() && s.substr(s.size() - p.size()) == p;
}

json b_lower(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("toLowerCase() expects a string");
  if (str(self).size() > ctx.options().max_string_size) ctx.fail_limit("string size limit exceeded");
  return make_string(ctx, text::to_lower(str(self)));
}

json b_upper(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("toUpperCase() expects a string");
  if (str(self).size() > ctx.options().max_string_size) ctx.fail_limit("string size limit exceeded");
  return make_string(ctx, text::to_upper(str(self)));
}

json b_trim(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("trim() expects a string");
  const auto t = text::trim(str(self), true, true);
  ctx.check_string(t.size());
  return std::string(t);
}

json b_index_of(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("indexOf() expects strings");
  const auto pos = text::find(str(self), str(arg(a, 0)));
  if (pos == std::string_view::npos) return std::int64_t{-1};
  return static_cast<std::int64_t>(text::index_of(str(self), pos));
}

json b_replace(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("replace() expects strings");
  const std::string_view s = str(self), from = str(arg(a, 0)), to = str(arg(a, 1));
  const auto pos = text::find(s, from);
  if (pos == std::string_view::npos) {
    ctx.check_string(s.size());
    return std::string(s);
  }
  const std::size_t size = s.size() - from.size() + to.size();
  ctx.check_string(size);
  std::string out;
  out.reserve(size);
  out.append(s.substr(0, pos));
  out.append(to);
  out.append(s.substr(pos + from.size()));
  return out;
}

enum class SliceMode { Substring, Substr, Slice };

json do_slice(EvalCtx& ctx, const json& self, const Args& a, SliceMode mode, const char* err) {
  const bool is_str = self.is_string();
  if (!is_str && !(mode == SliceMode::Slice && self.is_array())) return ctx.invalid(err);
  std::int64_t start = 0, second = 0;
  if (!is_integral(arg(a, 0), start)) return ctx.invalid(err);
  const bool has_second = a.size() == 2;
  if (has_second && !is_integral(arg(a, 1), second)) return ctx.invalid(err);
  if (is_str) ctx.work(str(self).size() / 8 + 1);
  const auto len = static_cast<std::int64_t>(is_str ? text::length(str(self)) : self.size());

  std::int64_t from = 0, to = len;
  switch (mode) {
    case SliceMode::Substring:
      from = clamp_index(start, len);
      if (has_second) to = clamp_index(second, len);
      if (from > to) std::swap(from, to);
      break;
    case SliceMode::Substr:
      from = rel_index(start, len);
      if (has_second) to = from + clamp_index(second, len - from);
      break;
    case SliceMode::Slice:
      from = rel_index(start, len);
      if (has_second) to = rel_index(second, len);
      if (to < from) to = from;
      break;
  }
  if (is_str) {
    const std::string_view s = str(self);
    const auto b = text::offset_of(s, static_cast<std::size_t>(from));
    const auto e = b + text::offset_of(s.substr(b), static_cast<std::size_t>(to - from));
    ctx.check_string(e - b);
    return std::string(s.substr(b, e - b));
  }
  json out = json::array();
  for (auto i = from; i < to; ++i) out.push_back(ctx.copy(self[static_cast<std::size_t>(i)]));
  return out;
}

json b_substring(EvalCtx& ctx, const json& self, const Args& a) {
  return do_slice(ctx, self, a, SliceMode::Substring, "substring() expects a string and integer indices");
}
json b_substr(EvalCtx& ctx, const json& self, const Args& a) {
  return do_slice(ctx, self, a, SliceMode::Substr, "substr() expects a string and integer indices");
}
json b_slice(EvalCtx& ctx, const json& self, const Args& a) {
  return do_slice(ctx, self, a, SliceMode::Slice, "slice() expects a string or array and integer indices");
}

json b_split(EvalCtx& ctx, const json& self, const Args& a) {
  if (!str_args(ctx, self, a)) return ctx.invalid("split() expects strings");
  const std::string_view s = str(self), d = str(arg(a, 0));
  json out = json::array();
  auto push = [&](std::string_view part) {
    ctx.check_string(part.size());
    ctx.work();
    out.push_back(std::string(part));
  };
  if (d.empty()) {
    for (std::size_t pos = 0; pos < s.size();) {
      const auto u = text::decode(s, pos);
      push(s.substr(pos, u.len));
      pos += u.len;
    }
    return out;
  }
  const text::Searcher searcher(d);
  std::size_t pos = 0;
  for (std::size_t f; (f = searcher.find(s, pos)) != std::string_view::npos; pos = f + d.size())
    push(s.substr(pos, f - pos));
  push(s.substr(pos));
  return out;
}

json b_keys(EvalCtx& ctx, const json& self, const Args&) {
  if (!self.is_object()) return ctx.invalid("keys() expects an object");
  json out = json::array();
  for (auto it = self.begin(); it != self.end(); ++it) {
    ctx.check_string(it.key().size());
    out.push_back(it.key());
  }
  return out;
}

json b_values(EvalCtx& ctx, const json& self, const Args&) {
  if (!self.is_object()) return ctx.invalid("values() expects an object");
  json out = json::array();
  for (const auto& v : self) out.push_back(ctx.copy(v));
  return out;
}

}  // namespace

const std::vector<Builtin>& builtins() {
  static const std::vector<Builtin> table = {
      {"has", 1, 1, b_has},
      {"size", 0, 0, b_size},
      {"len", 0, 0, b_size},
      {"isEmpty", 0, 0, b_is_empty},
      {"type", 0, 0, b_type},
      {"contains", 1, 1, b_contains},
      {"startsWith", 1, 1, b_starts},
      {"endsWith", 1, 1, b_ends},
      {"toLowerCase", 0, 0, b_lower},
      {"toUpperCase", 0, 0, b_upper},
      {"trim", 0, 0, b_trim},
      {"indexOf", 1, 1, b_index_of},
      {"replace", 2, 2, b_replace},
      {"substring", 1, 2, b_substring},
      {"substr", 1, 2, b_substr},
      {"slice", 1, 2, b_slice},
      {"split", 1, 1, b_split},
      {"keys", 0, 0, b_keys},
      {"values", 0, 0, b_values},
  };
  return table;
}

int find_builtin(std::string_view name) {
  static const auto index = [] {
    std::unordered_map<std::string_view, int> m;
    const auto& t = builtins();
    for (std::size_t i = 0; i < t.size(); ++i) m.emplace(t[i].name, static_cast<int>(i));
    return m;
  }();
  const auto it = index.find(name);
  return it == index.end() ? -1 : it->second;
}

}  // namespace mbs
