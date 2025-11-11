#include <assert.h>
#include <stdio.h>

#include "config.h"
#include "rng.h"
#include "rules.h"

static void test_rng_determinism(void) {
    RNG a;
    RNG b;
    rng_seed(&a, 1234);
    rng_seed(&b, 1234);
    for (int i = 0; i < 1000; ++i) {
        assert(rng_next(&a) == rng_next(&b));
    }
}

static void test_config_parse(void) {
    Config cfg;
    config_set_defaults(&cfg);
    config_apply_key(&cfg, "grid_w", "42");
    config_apply_key(&cfg, "grid_h", "21");
    config_apply_key(&cfg, "herb_repro_prob", "0.55");
    assert(cfg.grid_w == 42);
    assert(cfg.grid_h == 21);
    assert(cfg.herb_repro_prob > 0.54 && cfg.herb_repro_prob < 0.56);
}

static void test_rules_copy(void) {
    Config cfg;
    config_set_defaults(&cfg);
    cfg.pred_eat_gain = 77;
    RuleSet rules;
    rules_from_config(&rules, &cfg);
    assert(rules.pred_eat_gain == 77);
    assert(rules.herb_move_cost == cfg.herb_move_cost);
}

int main(void) {
    test_rng_determinism();
    test_config_parse();
    test_rules_copy();
    puts("All tests passed");
    return 0;
}
