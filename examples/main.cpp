#include <iostream>
#include <mantis/script.hpp>

#include <nlohmann/json.hpp>

using mantis::EvalErr;
using mantis::EvalOk;
using mantis::eval_true;
using mantis::eval_val;
using mantis::test;
using nlohmann::json;

int main() {
    const std::string src = "1+1+@pi";
    json ctx = json::object();
    ctx["pi"] = 3.14;
    const auto r = eval_val(src, ctx);
    std::cout << "Res: " << std::holds_alternative<EvalOk>(r) << std::endl;
    std::cout << "Res: " << std::get<EvalOk>(r).value << std::endl;
    std::cout << "@pi = " << std::get<EvalOk>(eval_val("@pi", json::object())).value << std::endl;
    std::cout << "@pi = " << eval_true("@pi", json::object()).value << std::endl;
    return 0;
}