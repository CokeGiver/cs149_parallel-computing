#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <cmath>

#include "/home/coke/cs149/asst1/common/CycleTimer.h"
using namespace std;

static float
toBW(int bytes, float sec) {
    return static_cast<float>(bytes) / (1024. * 1024. * 1024.) / sec;
}

static float
toGFLOPS(int ops, float sec) {
    return static_cast<float>(ops) / 1e9 / sec;
}



int main(void){
    const unsigned int N = 20 * 1000 * 1000; // 20 M element vectors (~80 MB)
    const unsigned int TOTAL_BYTES = 3 * N * sizeof(float);
    const unsigned int TOTAL_FLOPS = 2 * N;

    float* arrayX = (float*) aligned_alloc(32, N * sizeof(float));
    float* arrayY = (float*) aligned_alloc(32, N * sizeof(float));
    float* result = (float*) aligned_alloc(32, N * sizeof(float));
    for (unsigned int i=0; i<N; i++)
    {
        arrayX[i] = i;
        arrayY[i] = i;
        result[i] = 0.f;
    }

    float* i = arrayX;
    float* j = arrayY;
    float* ri = result;
    float* ptr = arrayX + N;

    __m256 scale = _mm256_set1_ps(2.f);

    double minSerial = 1e30;
    double startTime =CycleTimer::currentSeconds();
    while(i != ptr){
        __m256 datax = _mm256_loadu_ps(i);
        __m256 datay = _mm256_loadu_ps(j);

        __m256 middle = _mm256_mul_ps(scale, datax);
        __m256 output = _mm256_add_ps(middle, datay);

        _mm256_stream_ps(ri , output);

        i += 8;
        j += 8;
        ri += 8;

    }
    _mm_sfence();

    double endTime = CycleTimer::currentSeconds();
    minSerial = std::min(minSerial, endTime - startTime);
    printf("[saxpy avx2]:\t\t[%.3f] ms\t[%.3f] GB/s\t[%.3f] GFLOPS\n",
          minSerial * 1000,
          toBW(TOTAL_BYTES, minSerial),
          toGFLOPS(TOTAL_FLOPS, minSerial));

    delete[] arrayX;
    delete[] arrayY;
    delete[] result;
    return 0;
}
