#include <immintrin.h>
#include <string.h>

#include "swimd_scanner.h"

#define sse2   1
#define avx2   2
#define avx512 3

#if SIMD_LVL == sse2

#define FN_SUFF           _sse2
#define LANES_COUNT_SHORT 8
#define Vector            __m128i
#define MaskShort         __m128i

#define vec_set1_epi16      _mm_set1_epi16
#define vec_setzero         _mm_setzero_si128
#define vec_cmpgt_epi16     _mm_cmpgt_epi16
#define vec_cmpeq_epi16     _mm_cmpeq_epi16
#define vec_and_vec         _mm_and_si128
#define vec_and_vec_mask    _mm_and_si128
#define vec_andnot_vec      _mm_andnot_si128
#define vec_or_vec          _mm_or_si128
#define vec_or_vec_mask     _mm_or_si128
#define vec_xor_vec         _mm_xor_si128
#define vec_loadu_vec       _mm_loadu_si128
#define vec_storeu_vec      _mm_storeu_si128
#define vec_add_epi16       _mm_add_epi16
#define vec_sub_epi16       _mm_sub_epi16
#define vec_max_epi16       _mm_max_epi16
#define vec_mask_move16     _mm_and_si128
#define vec_not_mask_move16 _mm_andnot_si128

#elif SIMD_LVL == avx2

#define FN_SUFF           _avx2
#define LANES_COUNT_SHORT 16
#define Vector            __m256i
#define MaskShort         __m256i

#define vec_set1_epi16      _mm256_set1_epi16
#define vec_setzero         _mm256_setzero_si256
#define vec_cmpgt_epi16     _mm256_cmpgt_epi16
#define vec_cmpeq_epi16     _mm256_cmpeq_epi16
#define vec_and_vec         _mm256_and_si256
#define vec_and_vec_mask    _mm256_and_si256
#define vec_andnot_vec      _mm256_andnot_si256
#define vec_or_vec          _mm256_or_si256
#define vec_or_vec_mask     _mm256_or_si256
#define vec_xor_vec         _mm256_xor_si256
#define vec_loadu_vec       _mm256_loadu_si256
#define vec_storeu_vec      _mm256_storeu_si256
#define vec_add_epi16       _mm256_add_epi16
#define vec_sub_epi16       _mm256_sub_epi16
#define vec_max_epi16       _mm256_max_epi16
#define vec_mask_move16     _mm256_and_si256
#define vec_not_mask_move16 _mm256_andnot_si256

#elif SIMD_LVL == avx512

#define FN_SUFF           _avx512
#define LANES_COUNT_SHORT 32
#define Vector            __m512i
#define MaskShort         __mmask32

#define vec_set1_epi16            _mm512_set1_epi16
#define vec_setzero               _mm512_setzero_si512
#define vec_cmpgt_epi16           _mm512_cmpgt_epi16_mask
#define vec_cmpeq_epi16           _mm512_cmpeq_epi16_mask
#define vec_and_vec               _mm512_and_si512
#define vec_and_vec_mask(a, b)    ((a) & (b))
#define vec_andnot_vec            _mm512_andnot_si512
#define vec_or_vec                _mm512_or_si512
#define vec_or_vec_mask(a, b)     ((a) | (b))
#define vec_xor_vec               _mm512_xor_si512
#define vec_loadu_vec             _mm512_loadu_si512
#define vec_storeu_vec            _mm512_storeu_si512
#define vec_add_epi16             _mm512_add_epi16
#define vec_sub_epi16             _mm512_sub_epi16
#define vec_max_epi16             _mm512_max_epi16
#define vec_mask_move16           _mm512_maskz_mov_epi16
#define vec_not_mask_move16(m, a) _mm512_maskz_mov_epi16(~m, a)

#else
    #error "Unsupported SIMD_LVL"
#endif

#define D_IND(j) (LANES_COUNT_SHORT * (j))
#define ABS(x) ((x) < 0 ? -(x) : (x))

#define FUNC_IMPL(a, b) a##b
#define FUNC(a, b) FUNC_IMPL(a, b)

static inline Vector swimd_scanner_simd_filter_az(Vector x) {
    Vector va = vec_set1_epi16('a' - 1);
    Vector vz = vec_set1_epi16('z' + 1);
    Vector vA = vec_set1_epi16('A' - 1);
    Vector vZ = vec_set1_epi16('Z' + 1);

    MaskShort gea = vec_cmpgt_epi16(x, va);
    MaskShort lez = vec_cmpgt_epi16(vz, x);
    MaskShort in_a_z = vec_and_vec_mask(gea, lez);

    MaskShort geA = vec_cmpgt_epi16(x, vA);
    MaskShort leZ = vec_cmpgt_epi16(vZ, x);
    MaskShort in_A_Z = vec_and_vec_mask(geA, leZ);

    MaskShort mask = vec_or_vec_mask(in_a_z, in_A_Z);
    return vec_mask_move16(mask, x); // for full register just AND
}

static inline Vector swimd_scanner_simd_az_inverse_case(Vector x) {
    Vector zero = vec_setzero();
    Vector az = swimd_scanner_simd_filter_az(x);
    MaskShort mask = vec_cmpeq_epi16(az, zero);
    Vector sign = vec_set1_epi16('a' ^ 'A');
    Vector flipped = vec_xor_vec(az, sign);
    Vector clear = vec_not_mask_move16(mask, flipped);
    return clear;
}

void FUNC(swimd_scanner_simd_haystack_scores, FN_SUFF)(short *d,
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
    int haystack_max_length = haystack_vec_length / LANES_COUNT_SHORT;

    Vector sub_pen = vec_set1_epi16(SUB_PENALTY);
    Vector eq_reward = vec_set1_epi16(MATCH_STRICT_REWARD);
    Vector cis_reward = vec_set1_epi16(MATCH_CASE_INSENSITIVE_REWARD);
    Vector two = vec_set1_epi16(2);
    Vector one = vec_set1_epi16(1);
    Vector zero = vec_setzero();

    for (int i = 0; i < haystack_max_length + 1; i++) {
        vec_storeu_vec((Vector*)&d[D_IND(i)], vec_set1_epi16(gap_distr_sum[i]));
        vec_storeu_vec((Vector*)&h[D_IND(i)], zero);
    }

    Vector ddiag = vec_setzero();
    Vector dleft = vec_setzero();
    Vector dup = vec_setzero();
    Vector dcur = vec_setzero();

    Vector hdiag = vec_setzero();
    Vector hup = vec_setzero();
    Vector hcur = vec_setzero();

    for (int i = 1; i <= needle_length; i++) {
        dup = vec_set1_epi16(gap_distr_sum[i - 1]);
        dcur = vec_set1_epi16(gap_distr_sum[i]);

        Vector gap_pen_i = vec_set1_epi16(gap_distr_fun[i - 1]);
        Vector va = vec_set1_epi16(needle[i - 1]);
        Vector vca = swimd_scanner_simd_az_inverse_case(va);
        for (int j = 1; j <= haystack_max_length; j++) {
            Vector gap_pen_j = vec_set1_epi16(gap_distr_fun[j - 1]);
            Vector vb = vec_loadu_vec((Vector const*)&haystack_vec[LANES_COUNT_SHORT * (j - 1)]);

            ddiag = dup;
            hdiag = hup;
            dleft = dcur;

            dup = vec_loadu_vec((Vector const*)&d[D_IND(j)]);
            hup = vec_loadu_vec((Vector const*)&h[D_IND(j)]);

            MaskShort strict_eq = vec_cmpeq_epi16(va, vb);
            MaskShort caseinsensitive_eq = vec_cmpeq_epi16(vca, vb);
            MaskShort hit_mask = vec_or_vec_mask(strict_eq, caseinsensitive_eq);
            Vector streak_bonus = vec_mask_move16(hit_mask, hdiag);
            Vector c1 = vec_mask_move16(strict_eq, eq_reward);
            Vector c2 = vec_mask_move16(caseinsensitive_eq, cis_reward);
            Vector c3 = vec_not_mask_move16(hit_mask, sub_pen);
            Vector o1 = vec_add_epi16(c1, c2);
            o1 = vec_add_epi16(o1, streak_bonus);
            o1 = vec_add_epi16(o1, c3);
            o1 = vec_add_epi16(o1, ddiag);

            Vector o2 = vec_add_epi16(dup, gap_pen_i);
            Vector o3 = vec_add_epi16(dleft, gap_pen_j);

            Vector o = vec_max_epi16(o2, o3);
            dcur = vec_max_epi16(o, o1);
            vec_storeu_vec((Vector*)&d[D_IND(j)], dcur);

            o = vec_sub_epi16(o, one);
            MaskShort diag_mask = vec_cmpgt_epi16(o1, o);

            MaskShort continue_streak = vec_and_vec_mask(diag_mask, hit_mask);
            streak_bonus = vec_add_epi16(streak_bonus, two);
            hcur = vec_mask_move16(continue_streak, streak_bonus);
            vec_storeu_vec((Vector*)&h[D_IND(j)], hcur);
        }
    }
    for (int i = 0; i < LANES_COUNT_SHORT; i++) {
        int file_index = haystack_index * LANES_COUNT_SHORT + i;
        if (file_index >= files_length)
            break;
        short file_name_length = files_name_lengths[file_index];
        scores[file_index] = d[D_IND(file_name_length) + i];
    }
}

void FUNC(swimd_scanner_simd_haystack_prefilter, FN_SUFF)(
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
    int haystack_index = LANES_COUNT_SHORT * haystack_vec_index;
    Vector res = vec_setzero();
    Vector zero = vec_setzero();

    for (int i = 0; i < needle_diff_chars_length; i++) {
        uchar needle_char = needle_diff_chars[i];
        short needle_char_frequency = needle_diff_chars_frequency[i];

        Vector va = vec_set1_epi16(needle_char_frequency);
        Vector vb = vec_loadu_vec((Vector const*)&haystack_profile_vec[
                needle_char * haystack_profile_char_vec_length + haystack_index]);

        Vector diff = vec_sub_epi16(vb, va);
        MaskShort mask = vec_cmpgt_epi16(zero, diff);
        diff = vec_mask_move16(mask, diff);
        res = vec_add_epi16(res, diff);
    }
    short buf[LANES_COUNT_SHORT];
    vec_storeu_vec((Vector*)buf, res);
    for (int i = 0; i < LANES_COUNT_SHORT; i++) {
        if (haystack_index + i >= files_length)
            break;

        bool keep_candidate = (float)ABS(buf[i]) / needle_length <
            PREFILTER_THRESHOLD;
        if (keep_candidate)
            *all_filtered_out = false;

        swimd_bitset_set(scores_prefiltering,
                haystack_index + i,
                keep_candidate);
    }
}
