#include <cuda.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

static void check(CUresult result) {
    if (result == CUDA_SUCCESS) return;
    const char *message = nullptr;
    cuGetErrorString(result, &message);
    std::fprintf(stderr, "CUDA error %d (%s)\n", int(result), message ? message : "unknown");
    std::exit(2);
}

int main(int argc, char **argv) {
    if (argc < 2) return 2;
    check(cuInit(0));
    CUdevice dev;
    CUcontext ctx;
    check(cuDeviceGet(&dev, 0));
    check(cuDevicePrimaryCtxRetain(&ctx, dev));
    check(cuCtxSetCurrent(ctx));

    const std::uint16_t input[] = {17, 93};
    CUdeviceptr src, dst;
    check(cuMemAlloc(&src, sizeof input));
    check(cuMemAlloc(&dst, sizeof input));
    check(cuMemcpyHtoD(src, input, sizeof input));
    bool failed = false;
    for (int i = 1; i < argc; ++i) {
        CUmodule mod;
        CUfunction fn;
        check(cuModuleLoad(&mod, argv[i]));
        check(cuModuleGetFunction(&fn, mod, "copy16"));
        check(cuMemsetD8(dst, 0xff, sizeof input));
        void *args[] = {&src, &dst};
        check(cuLaunchKernel(fn, 1, 1, 1, 1, 1, 1, 0, nullptr, args, nullptr));
        check(cuCtxSynchronize());
        std::uint16_t out[2];
        check(cuMemcpyDtoH(out, dst, sizeof out));
        bool ok = out[0] == input[0] && out[1] == input[1];
        std::printf("%s  [%u, %u]  %s\n", argv[i], unsigned(out[0]), unsigned(out[1]),
                    ok ? "PASS" : "MISMATCH");
        failed |= !ok;
        check(cuModuleUnload(mod));
    }
    check(cuMemFree(src));
    check(cuMemFree(dst));
    check(cuDevicePrimaryCtxRelease(dev));
    return failed ? 1 : 0;
}
