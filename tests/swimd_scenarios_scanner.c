#include "swimd_cunit.h"
#include "../nob.h"
#include "../swimd_log.h"
#include "../swimd_scanner.h"

#define TEST_OUT SWIMD_CUNIT_TEST_OUT
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

typedef struct {
    const char *str;
    int score;
} SwimdScannerScores;

typedef struct {
    const char *request;
    SwimdScannerScores *results;
    int results_length;
} SwimdScannerScoresRequestResult;

typedef struct {
    const char **file_names;
    int file_names_length;
    SwimdScannerScoresRequestResult *request_results;
    int request_results_length;
} SwimdScannerScoresCase;

static const char *rand_file_names[] = {
    "f8a2c91d.tmp",
    "nebula_4729.dat",
    "config_b71e4f.json",
    "temp_20261110_0142.log",
    "x9m3k7p2.bin",
    "cache_5d8a2c1e.db",
    "swimd_test_6381.c",
    "report_a4f92d.txt",
    "v2n8q5w3.data",
    "session_e7c31b9a.xml",
    "delta_8391.tmp",
    "deLta_13.tmp",
    "DeLta_131.tmp",
    "XeXta_13.tmp",
    "worker_4f2a8d.c",
    "index_91b7e3.db",
    "omega_5726.json",
    "buffer_c8d3a1.bin",
    "trace_2048.log",
    "parser_6e9f2b.c",
    "snapshot_7314.dat",
    "runtime_a2d8f5.xml",
    "module_49c7e1.h"
};

static const char delta_request[] = "delta";
static SwimdScannerScores delta_expected[] = {
    { .score = 81, .str = "delta_8391.tmp" },
    { .score = 81, .str = "deLta_13.tmp" },
    { .score = 80, .str = "DeLta_131.tmp" },
    { .score = 48, .str = "XeXta_13.tmp" },
    { .score = 43, .str = "nebula_4729.dat" },
    { .score = 42, .str = "report_a4f92d.txt" },
    { .score = 40, .str = "swimd_test_6381.c" },
    { .score = 31, .str = "v2n8q5w3.data" },
    { .score = 29, .str = "index_91b7e3.db" },
    { .score = 28, .str = "session_e7c31b9a.xml" },

    { .score = 28, .str = "runtime_a2d8f5.xml" },
};

static const char snap_request[] = "snapshot_7314";
static SwimdScannerScores snap_expected[] = {
    { .score = 93, .str = "snapshot_7314.dat" },
    { .score = 40, .str = "session_e7c31b9a.xml" },
    { .score = 33, .str = "swimd_test_6381.c" },
    { .score = 22, .str = "temp_20261110_0142.log" },
    { .score = 20, .str = "index_91b7e3.db" },
};

static const char suff_request[] = "a2d8f5";
static SwimdScannerScores suff_expected[] = {
    { .score = 76, .str = "runtime_a2d8f5.xml" },
    { .score = 38, .str = "v2n8q5w3.data" },
    { .score = 38, .str = "f8a2c91d.tmp" },
    { .score = 36, .str = "cache_5d8a2c1e.db" },
    { .score = 34, .str = "trace_2048.log" },
    { .score = 34, .str = "report_a4f92d.txt" },
    { .score = 26, .str = "nebula_4729.dat" },
    { .score = 23, .str = "parser_6e9f2b.c" },
    { .score = 23, .str = "swimd_test_6381.c" },
    { .score = 23, .str = "worker_4f2a8d.c" },
};

static const char ffff_request[] = "ffffffffffff";

static SwimdScannerScoresRequestResult rand_request_result[] = {
    { .request = delta_request, .results = delta_expected, .results_length = ARRAY_SIZE(delta_expected) },
    { .request = snap_request, .results = snap_expected, .results_length = ARRAY_SIZE(snap_expected) },
    { .request = suff_request, .results = suff_expected, .results_length = ARRAY_SIZE(suff_expected) },
    { .request = ffff_request, .results = NULL, .results_length = 0 },
};

static const char *bonus_file_names[] = {
    "___t__e_s__t.cs",
    "___t__est.tmp",
    "___tes____t.db",
    "___te_st.aa",
    "___test.bb",
    "___Test.bb",
};

static const char test_bonus_request[] = "test";
static SwimdScannerScores test_bonus_expected[] = {
    { .score = 79, .str = "___test.bb" },
    { .score = 78, .str = "___Test.bb" },
    { .score = 76, .str = "___te_st.aa" },
    { .score = 74, .str = "___tes____t.db" },
    { .score = 73, .str = "___t__est.tmp" },
    { .score = 68, .str = "___t__e_s__t.cs" },
};

static SwimdScannerScoresRequestResult bonus_request_result[] = {
    { .request = test_bonus_request, .results = test_bonus_expected, .results_length = ARRAY_SIZE(test_bonus_expected) }
};

static SwimdScannerScoresCase scores_cases[] = {
    {
        .file_names = rand_file_names,
        .file_names_length = ARRAY_SIZE(rand_file_names),
        .request_results = rand_request_result,
        .request_results_length = ARRAY_SIZE(rand_request_result)
    },
    {
        .file_names = bonus_file_names,
        .file_names_length = ARRAY_SIZE(bonus_file_names),
        .request_results = bonus_request_result,
        .request_results_length = ARRAY_SIZE(bonus_request_result)
    },
};

static void swimd_scenarios_print_input_result(const char *request,
        SwimdScannerProcessInputResult *input_result) {
    printf("Result for: %s\n", request);
    printf("Actual result:\n");
    for (int i = 0; i < input_result->items_length; i++) {
        SwimdScannerProcessInputResultItem item = input_result->items[i];
        printf("    { .score = %d, .str = \"%s\" },\n",
                item.score,
                item.name);
    }
}

static void swimd_scenarios_fail_input(const char *request,
        SwimdScannerProcessInputResult *input_result,
        const char *reason,
        SwimdCunitTestResult *test_result) {
    swimd_scenarios_print_input_result(request, input_result);
    swimd_cunit_fail(test_result, reason);
}

static bool swimd_scenarios_check_scores(const char *request,
        SwimdScannerProcessInputResult *input_result,
        SwimdScannerScores *expected_scores,
        int expected_scores_length,
        SwimdCunitTestResult *test_result) {

    if (expected_scores_length < input_result->items_length) {
        swimd_scenarios_fail_input(request,
                input_result,
                "Mismatched result length, expected output should always contain more or equal number of elements than the actual result",
                test_result);
        return false;
    }

    for (int i = 0; i < input_result->items_length; i++) {
        bool score_mismatched = false;
        bool item_missing = true;

        SwimdScannerProcessInputResultItem item = input_result->items[i];
        for (int j = 0; j < expected_scores_length; j++) {
            SwimdScannerScores item_exp = expected_scores[j];
            if (strcmp(item.name, item_exp.str) == 0) {
                item_missing = false;
                score_mismatched = item.score != item_exp.score;
                break;
            }
        }
        if (score_mismatched) {
            swimd_scenarios_fail_input(request,
                    input_result,
                    "Mismatched item score of result output",
                    test_result);
            return false;
        }
        if (item_missing) {
            swimd_scenarios_fail_input(request,
                    input_result,
                    "Expected item is missing from result output",
                    test_result);
            return false;
        }
    }
    return true;
}

#define FILE_SCORE_FOLDER TEST_OUT"swimd_scenarios_file_scanning"

static bool swimd_scenarios_file_scanning_case(SwimdCunitTestResult *test_result,
        SwimdScannerScoresCase *scores_case) {
    bool success = true;

    swimd_scanner_global_init("swimd.log");
    swimd_scanner_scanners_glob_init();

    nob_mkdir_if_not_exists(FILE_SCORE_FOLDER);

    int files_length = scores_case->file_names_length;

    Nob_String_Builder sb = {0};
    for (int i = 0; i < files_length; i++) {
        const char *file_name = scores_case->file_names[i];
        nob_sb_appendf(&sb, FILE_SCORE_FOLDER"/%s", file_name);
        nob_sb_append_null(&sb);
        nob_write_entire_file(sb.items, NULL, 0);
        sb.count = 0;
    }
    swimd_scanner_scanners_setup_path(FILE_SCORE_FOLDER);
    SwimdScanner *scanner = &swimd_scanner_scanners[SCANNER_FILES];
    swimd_mre_wait(&scanner->scan_finished);

    SwimdScannerProcessInputResult input_result = {0};

    for (int i = 0; i < scores_case->request_results_length; i++) {
        SwimdScannerScoresRequestResult request_results = scores_case->request_results[i];
        const char *request = request_results.request;
        SwimdScannerScores *expected_results = request_results.results;
        int expected_results_length = request_results.results_length;

        swimd_scanner_scan_process_input(request, 10, &input_result, scanner);
        success = swimd_scenarios_check_scores(request,
                &input_result,
                expected_results,
                expected_results_length,
                test_result);
        swimd_scanner_scan_process_input_free(&input_result);

        if (!success)
            break;
    }

    swimd_scanner_shutdown();

    for (int i = 0; i < files_length; i++) {
        const char *file_name = scores_case->file_names[i];
        nob_sb_appendf(&sb, FILE_SCORE_FOLDER"/%s", file_name);
        nob_sb_append_null(&sb);
        nob_delete_file(sb.items);
        sb.count = 0;
    }
    nob_delete_file(FILE_SCORE_FOLDER);

    nob_sb_free(sb);
    return success;
}

static void swimd_scenarios_file_scanning(SwimdCunitTestResult *test_result) {
    for (int i = 0; i < ARRAY_SIZE(scores_cases); i++) {
        SwimdScannerScoresCase *score_case = &scores_cases[i];
        bool success = swimd_scenarios_file_scanning_case(test_result, score_case);
        if (!success)
            break;
    }
}
