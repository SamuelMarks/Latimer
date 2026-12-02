#define T 16

__kernel void tsgemm(__global const float *a, __global const float *b,
                     __global float *c, int n)
{
    __local float as[T][T];
    __local float bs[T][T];
    int t  = (int)__builtin_amdgcn_workitem_id_x();
    int br = (int)__builtin_amdgcn_workgroup_id_y();
    int bc = (int)__builtin_amdgcn_workgroup_id_x();
    int lr = t >> 4, lc = t & 15;
    int r = br * T + lr, cc = bc * T + lc;
    float s = 0.0f;

    for (int k = 0; k < n; k += T) {
        as[lr][lc] = a[r * n + k + lc];
        bs[lr][lc] = b[(k + lr) * n + cc];
        __builtin_amdgcn_s_barrier();
        for (int i = 0; i < T; i++) s += as[lr][i] * bs[i][lc];
        __builtin_amdgcn_s_barrier();
    }
    c[r * n + cc] = s;
}
