#include "stress/gen.hpp"
// 石の山が n 個（1 個あたり 0〜3 個）の Nim
STRESS_GEN(nim) {
    int n = g.size(1, 10);
    g.out(n);
    g.out(g.vec(n, 0, 3));
}
STRESS_BIG(big) {
    int n = 100000;
    g.out(n);
    g.out(g.vec(n, 0, 3));
}
