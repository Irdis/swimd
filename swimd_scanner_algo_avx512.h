#ifndef SWIMD_SCANNER_SMITHWATERMAN_AVX512_H
#define SWIMD_SCANNER_SMITHWATERMAN_AVX512_H

#include "swimd_bitset.h"

void swimd_scanner_simd_haystack_scores_avx512(short *d,
    short *h,
    char *needle,
    char *inverse_case_needle,
    int needle_length,
    short *haystack_vec,
    int haystack_vec_length,
    int haystack_index,
    short *scores,
    short *gap_distr_fun,
    short *gap_distr_sum,
    int files_length,
    short *files_name_lengths
);

void swimd_scanner_simd_haystack_prefilter_avx512(
    uchar *needle_diff_chars,
    short *needle_diff_chars_frequency,
    int needle_diff_chars_length,
    int needle_length,
    short *haystack_profile_vec,
    int haystack_profile_char_vec_length,
    int haystack_vec_index,
    SwimdBitset *scores_prefiltering,
    int files_length,
    bool *all_filtered_out
);

#endif // SWIMD_SCANNER_SMITHWATERMAN_AVX512_H
