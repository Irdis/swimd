#include <stdio.h>

#include "swimd_cunit.h"
#include "swimd_scenarios_watch.c"
#include "swimd_scenarios_scanner.c"

#define NOB_IMPLEMENTATION
#undef ERROR
#include "../nob.h"

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

static SwimdCunitTest swimd_tests[] = {
    { .name = "swimd_scenarios_watch", .fn = &swimd_scenarios_watch },
    { .name = "swimd_scenarios_file_scanning", .fn = &swimd_scenarios_file_scanning },
    // todo: need to make max name limit a configurable parameter in order not to run into the actual limits
    // { .name = "swimd_scenarios_long_name", .fn = &swimd_scenarios_long_name }
};

int main() {
    nob_set_log_handler(nob_null_log_handler);
    if (!swimd_cunit_run(swimd_tests, ARRAY_SIZE(swimd_tests))) {
        return 1;
    }
    return 0;
}
