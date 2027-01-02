#include <jsonui/detail/FastHash.hpp>
#include <jsonui/detail/UiExpr.hpp>
#include <chrono>
#include <iostream>
#include <string>
#include <type_traits>
using namespace jsonui::engine;
using jsonui::json::Value;
int main() {
    // libstdc++ stores the hashes of a table only if computing one may throw.
    using jsonui::detail::fast_string_hash;
    using jsonui::detail::hashed_view_hash;
    static_assert(!std::is_nothrow_invocable_v<const fast_string_hash&, const std::string&>);
    static_assert(!std::is_nothrow_invocable_v<const hashed_view_hash&, const std::string&>);
    using jsonui::detail::fingerprint;
    if (fingerprint("a binding") != fingerprint(std::string("a binding")) ||
        fingerprint("a binding") == fingerprint("another binding") || fingerprint("").size() != 16)
        return 7;

    ExprEnv env;
    env.binding=[](const std::string& n,Value& v){if(n!="#a") return false; v=Value(3);return true;};
    Value v;
    const std::string expr="((#a + 2) * (#a + 7))";
    if (!EvalExpression(expr,env,v) || v.NumberOr()!=50) return 1;
    std::string deep="#a";
    for(int i=0;i<24;++i) deep="(#a + "+deep+")";
    if(!EvalExpression(deep,env,v) || v.NumberOr()!=75) return 2;
    if(EvalExpression("(3 + )",env,v) || EvalExpression("(#missing + 1)",env,v)) return 3;
    env.variable=[&](const std::string& n,Value& out){return n=="$nested" && EvalExpression(expr,env,out);};
    if(!EvalExpression("($nested + 1)",env,v) || v.NumberOr()!=51) return 4;
    constexpr int count=500000;
    auto start=std::chrono::steady_clock::now();
    double sum=0;
    for(int i=0;i<count;++i){if(!EvalExpression(expr,env,v))return 5;sum+=v.NumberOr();}
    if(sum!=50.0*count) return 6;
    std::cout<<"Expression regression passed; "<<count<<" evaluations: "
             <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
}
