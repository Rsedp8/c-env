#include "cli.h"
#include "sim.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    Config cfg;
    if (cli_parse(argc, argv, &cfg) != 0) {
        return EXIT_FAILURE;
    }

    Context ctx;
    if (sim_init(&ctx, &cfg) != 0) {
        fprintf(stderr, "Failed to initialize simulator\n");
        return EXIT_FAILURE;
    }

    sim_run(&ctx);
    sim_destroy(&ctx);
    return EXIT_SUCCESS;
}
