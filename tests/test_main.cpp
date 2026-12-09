#include "variant_tests.hpp"
#include <iostream>
int main(){ int fail=0, total=0; for(auto& t:TaskVariant::run_tests()){
    std::cout << (t.ok?"PASS":"FAIL") << " | " << t.name << '\n'; fail+=!t.ok; ++total;
} std::cout << total-fail << "/" << total << " passed\n"; return fail?1:0; }
