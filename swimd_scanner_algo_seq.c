#include <string.h>

#include "swimd_scanner.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define D_IND(i, j) (D_VEC_DIM * (i) + (j))

void swimd_scanner_simd_haystack_scores_seq(short *d,
    short *h,
    char *needle,
    int needle_length,
    short *haystack_vec,
    int haystack_vec_length,
    int haystack_index,
    short *scores,
    short *gap_distr_fun,
    short *gap_distr_sum,
    int files_length,
    short *files_name_lengths
) {
    (void)files_length;
    short sub_pen = SUB_PENALTY;
    short eq_reward = MATCH_STRICT_REWARD;
    short cis_reward = MATCH_CASE_INSENSITIVE_REWARD;
    short bonus = STREAK_BONUS;
    memcpy(d, gap_distr_sum, (haystack_vec_length + 1) * sizeof(short));
    memset(h, 0, (haystack_vec_length + 1) * sizeof(short));

    short ddiag = 0;
    short dleft = 0;
    short dup = 0;
    short dcur = 0;

    short hdiag = 0;
    short hup = 0;
    short hcur = 0;

    for (int i = 1; i <= needle_length; i++) {
        dup = gap_distr_sum[i - 1];
        dcur = gap_distr_sum[i];

        short gap_pen_i = gap_distr_fun[i - 1];
        short va = needle[i - 1];
        bool is_letter = ('a' <= va && va <= 'z')
            || ('A' <= va && va <= 'Z');
        short vca = is_letter ? va ^ 'a' ^ 'A' : 0;

        for (int j = 1; j <= haystack_vec_length; j++) {
            short gap_pen_j = gap_distr_fun[j - 1];
            short vb = haystack_vec[j - 1];
            ddiag = dup;
            hdiag = hup;
            dleft = dcur;
            dup = d[j];
            hup = h[j];

            bool strict_eq = va == vb;
            bool caseinsensitive_eq = vca == vb && is_letter;
            bool hit_mask = strict_eq || caseinsensitive_eq;
            short streak_bonus = hit_mask ? hdiag : 0;
            short c1 = strict_eq ? eq_reward : 0;
            short c2 = caseinsensitive_eq ? cis_reward : 0;
            short c3 = !hit_mask ? sub_pen : 0;
            short o1 = c1 + c2;
            o1 += streak_bonus;
            o1 += c3;
            o1 += ddiag;

            short o2 = dup + gap_pen_i;
            short o3 = dleft + gap_pen_j;

            short o = MAX(o2, o3);
            dcur = MAX(o, o1);
            d[j] = dcur;

            o--;
            bool diag_mask = o1 > o;

            bool continue_streak = diag_mask && hit_mask;
            streak_bonus = bonus;
            hcur = continue_streak ? streak_bonus : 0;
            h[j] = hcur;
        }
    }
    int file_index = haystack_index;
    short file_name_length = files_name_lengths[file_index];
    scores[file_index] = d[file_name_length];
}

void swimd_scanner_simd_haystack_prefilter_seq(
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
) {
    (void)files_length;
    int haystack_index = haystack_vec_index;
    short res = 0;
    short zero = 0;

    for (int i = 0; i < needle_diff_chars_length; i++) {
        uchar needle_char = needle_diff_chars[i];
        short needle_char_frequency = needle_diff_chars_frequency[i];

        short va = needle_char_frequency;
        short vb = haystack_profile_vec[needle_char * haystack_profile_char_vec_length + haystack_index];

        short diff = vb - va;
        bool mask = zero > diff;
        diff = mask ? diff : 0;
        res += diff;
    }
    bool keep_candidate = (float)ABS(res) / needle_length <
        PREFILTER_THRESHOLD;
    if (keep_candidate)
        *all_filtered_out = false;

    swimd_bitset_set(scores_prefiltering, haystack_index, keep_candidate);
}
