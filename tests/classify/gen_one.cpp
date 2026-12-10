#include "stress/gen.hpp"
// n だけの入力（cap を変えたときの重複の消え方を見る）
STRESS_GEN(one) { g.out(g.size(1, 100)); }
STRESS_GEN(two) { g.out(g.size(1, 100)); }
