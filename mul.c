/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, r, u;
    int a[8], c[8]; // 正好16个int，分别存A和C的一行(8个数=32B)

    if (M == 32 && N == 32) {
        // B按8x8分块留在cache里(8行分在8个组)，外层扫完一遍i再换下一块
        for (j = 0; j < 32; j += 8) {
            for (k = 0; k < 32; k += 8) {
                for (i = 0; i < 32; i++) {
                    // C[i]和B子块里 (i-k)&7 这一行同组，先读出来算掉，后面写C就不会被顶
                    for (u = 0; u < 8; u++)
                        c[u] = B[k + ((i - k) & 7)][j + u];
                    for (r = 0; r < 8; r++)
                        a[r] = A[i][k + r];
                    for (u = 0; u < 8; u++)
                        c[u] *= a[(i - k) & 7];

                    // k==0时C里是随机初值不能读，k>0再读旧值累加
                    if (k > 0) {
                        for (u = 0; u < 8; u++)
                            c[u] += C[i][j + u];
                    }

                    // 剩下7行不在C[i]那个组，随便读不会把C[i]踢走
                    for (r = 0; r < 8; r++) {
                        if (r == ((i - k) & 7))
                            continue;
                        for (u = 0; u < 8; u++)
                            c[u] += a[r] * B[k + r][j + u];
                    }
                    for (u = 0; u < 8; u++)
                        C[i][j + u] = c[u];
                }
            }
        }
    } else {
        for (i = 0; i < N; i++) {
            for (j = 0; j < N; j++) {
                c[0] = 0;
                for (k = 0; k < M; k++)
                    c[0] += A[i][k] * B[k][j];
                C[i][j] = c[0];
            }
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
