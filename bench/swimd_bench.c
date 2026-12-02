#include <stdbool.h>
#include <string.h>

#include <assert.h>
#include <stdio.h>

#include "../swimd_thread.h"
#include "../swimd_log.h"
#include "../swimd_scanner.h"

#define NOB_IMPLEMENTATION
#undef ERROR
#include "../nob.h"

static void swimd_bench_squash_times_unit(SwimdScannerPhaseTimesUnit *agg,
        SwimdScannerPhaseTimes *phase_times) {
    for (int i = 0; i < phase_times->units_count; i++) {
        SwimdScannerPhaseTimesUnit *unit = &phase_times->units[i];
        agg->prefilter_us += unit->prefilter_us;
        agg->prefilter_count += unit->prefilter_count;


        agg->score_us += unit->score_us;
        agg->top_us += unit->top_us;
        agg->score_and_top_count += unit->score_and_top_count;
    }
}

static void swimd_bench_print_times_units(SwimdScannerPhaseTimes *phase_times, int it_count) {
    for (int i = 0; i < phase_times->units_count; i++) {
        SwimdScannerPhaseTimesUnit *unit = &phase_times->units[i];
        printf("unit%d prefilter %.1fms, score %.1fms, top %.1fms\n",
                i,
                unit->prefilter_us / it_count / 1000,
                unit->score_us / it_count / 1000,
                unit->top_us / it_count / 1000);
    }
}

static void swimd_bench_times_clear(SwimdScannerPhaseTimes *phase_times) {
    for (int i = 0; i < phase_times->units_count; i++) {
        SwimdScannerPhaseTimesUnit *unit = &phase_times->units[i];
        unit->prefilter_us = 0;
        unit->prefilter_count = 0;


        unit->score_us = 0;
        unit->top_us = 0;
        unit->score_and_top_count = 0;
    }
}

static void swimd_scanner_scenario_bench(void) {
    const char *needle = "linux";
    swimd_scanner_global_init("swimd.log");
    swimd_scanner_scanners_glob_init();

#ifdef _WIN32
    swimd_scanner_scanners_setup_path("c:\\Projects\\chromium");
#else
    swimd_scanner_scanners_setup_path("/home/ivan/Projects/chromium");
#endif

    SwimdScanner *scanner = &swimd_scanner_scanners[SCANNER_FILES];
    printf("Scanning...\n");
    double begin = swimd_scanner_now_us();
    swimd_mre_wait(&scanner->scan_finished);
    double end = swimd_scanner_now_us();
    double time_spent_us = end - begin;
    printf("Scanning completed time spent %fms\n", time_spent_us / 1000);
    printf("Files count: %d\n", scanner->files->length);
    printf("\n");

    printf("Processing input\n", time_spent_us);

    SwimdScannerProcessInputResult input_result = {0};
    int it_count = 50;

    while(1) {

        begin = swimd_scanner_now_us();

        for (int i = 0; i < it_count; i++) {
            swimd_scanner_scan_process_input(needle, 100, &input_result, scanner);
            swimd_scanner_scan_process_input_free(&input_result);
        }

        end = swimd_scanner_now_us();
        time_spent_us = end - begin;
        printf("time spent %fms\n", time_spent_us / it_count / 1000);
        SwimdScannerPhaseTimesUnit agg_time = {0};
        SwimdScannerPhaseTimes *pt = &swimd_scanner_phase_times;
        swimd_bench_squash_times_unit(&agg_time, pt);
        swimd_bench_print_times_units(pt, it_count);
        printf("avg per call prefilter %.1fns, score %.1fns, top %.1fns\n",
                agg_time.prefilter_us / agg_time.prefilter_count / it_count * 1000,
                agg_time.score_us / agg_time.score_and_top_count / it_count * 1000,
                agg_time.top_us / agg_time.score_and_top_count / it_count * 1000);
        printf("prefilter count %d, score and top count %d\n",
                agg_time.prefilter_count / it_count,
                agg_time.score_and_top_count / it_count);
        swimd_bench_times_clear(pt);
        getchar();
    }
    swimd_scanner_shutdown();

    printf("Over\n");
}

int main() {
    swimd_scanner_scenario_bench();
    return 0;
}
