#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <cmath>

using namespace std;

int main(void){
    const unsigned int N = 20 * 1000 * 1000;
    const float initialGuess = 1.0f;

    float* values = new float[N];
    float* output = new float[N];

    for (unsigned int i=0; i<N; i++)
    {
        values[i] = .001f + 2.998f * static_cast<float>(rand()) / RAND_MAX;

    }

    float* ptr = values + N;

    __m256 one = _mm256_set1_ps(1.0f);
    __m256 sign_mask = _mm256_set1_ps(-0.0f);
    __m256 threshold = _mm256_set1_ps(0.00001f);
    __m256 three = _mm256_set1_ps(3.0f);
    __m256 midone = _mm256_set1_ps(0.5f);

    for(float* i  = values; i != ptr ; i = i + 8){
        __m256 data = _mm256_loadu_ps(i);
        __m256 guess = _mm256_set1_ps(1.0f);

        __m256 middle = _mm256_mul_ps(guess, guess);
        middle = _mm256_mul_ps(middle, data);
        middle = _mm256_sub_ps(middle, one);

        __m256 pred = _mm256_andnot_ps(sign_mask, middle);
        __m256 mask = _mm256_cmp_ps(pred, threshold,_CMP_GT_OQ);
        int condition  = _mm256_movemask_ps(mask);

        while(condition != 0){
            __m256 A1 = _mm256_mul_ps(three, guess);
            __m256 B1 = _mm256_mul_ps(data, guess);
            B1 = _mm256_mul_ps(B1, guess);
            B1 = _mm256_mul_ps(B1, guess);
            __m256 C1 = _mm256_sub_ps(A1, B1);
            guess = _mm256_blendv_ps(C1, midone, mask);

            middle = _mm256_mul_ps(guess, guess);
            middle = _mm256_mul_ps(middle, data);
            middle = _mm256_sub_ps(middle, one);
            pred = _mm256_andnot_ps(sign_mask, middle);

            mask = _mm256_cmp_ps(pred, threshold,_CMP_GT_OQ);
            condition  = _mm256_movemask_ps(mask);
        }

        __m256 result = _mm256_mul_ps(guess, data);
        _mm256_store_ps(output + (i - values),result);
        
    }

    delete[] values;
    delete[] output;
    return 0;
}