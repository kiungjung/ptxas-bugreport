# Suspected ptxas miscompilation of loop-carried reg values at -O3
### [(NVIDIA Bug #7354614)](https://developer.nvidia.com/bugs/7354614)

On CUDA 13.0, `ptxas V13.0.88 -O3 -arch=sm_100a` emits a single
16-bit load from input offset 2 and stores that value twice.
The test uses one thread and separate four-byte input and output buffers.

## OS details

| Component | Version |
| --- | --- |
| Distribution | Ubuntu 24.04.3 LTS |
| Kernel | Linux 6.8.0-100-generic |
| Architecture | x86_64 |

## System details

| Component | Configuration |
| --- | --- |
| CPU | 2 × AMD EPYC 9365 (36 cores each) |
| GPU | 8 × NVIDIA B200, tested individually |
| NVIDIA driver | 580.95.05 |
| CUDA Toolkit | 13.0 |
| `ptxas` | V13.0.88 (build 36424714) |
| PTX version and target | 9.0, `sm_100a` |

## Reproduce

On Linux with the CUDA Toolkit installed, run

```sh
./run.sh --offline     # assemble and inspect SASS, no GPU required
./run.sh               # also run all three cubins on a compatible GPU
```

Set `CUDA_HOME` if the toolkit is outside `/usr/local/cuda`. The runtime
check uses a C++17 compiler and the CUDA Driver API. It returns 1 for a
data mismatch and 2 for a CUDA error.

## Observed results

The two iterations in [copy.ptx](copy.ptx) save the previous value of
`curr` before loading the next input. After the second iteration, `prev`
should contain 17 and `curr` should contain 93. The first iteration copies
`curr` before it has been initialized. The control adds `mov.b16 curr, 0;`
before the loop.

Each GPU ran all three builds once. All eight GPUs produced the same
output for each build.

| Build | Input | Expected | Observed on B200 |
| --- | --- | --- | --- |
| `-O0` | [17, 93] | [17, 93] | [17, 93] |
| `-O3` | [17, 93] | [17, 93] | [93, 93] |
| `-O3` with explicit initialization | [17, 93] | [17, 93] | [17, 93] |
