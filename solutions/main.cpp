// Lib: https://github.com/quocbaodo205/cp_cpp_library

#include <algorithm>
#include <cstdlib>
#include <iostream>

#include "cp/io.hpp"
#include "cp/math/combinatorics.hpp"
#include "cp/math/modint.hpp"
#include "cp/types.hpp"

using namespace std;
using namespace cp;

using Mint = ModInt1000000007;

void solve() {
    int n, m;
    cin >> n >> m;
    Combinatorics<Mint> comb(max(n, m) + 1);

    Mint ans = 0;
    int sign = -1;
    for (int i = 0; i <= n; ++i) {
        sign = -sign;
        Mint fix_sol = comb.binomial(n, i) * comb.permutation(m, i);
        Mint free_sol = comb.permutation(m - i, n - i);
        ans += (fix_sol * free_sol * free_sol) * sign;
    }
    cout << ans.value() << "\n";
}

int main() {
    init_io();
    solve();
}
