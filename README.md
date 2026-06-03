# ASM vs C

```
make clean && make run
rm -rf build
mkdir -p build
cc -O3 -Wall -Wextra -Wpedantic -std=c11 -DNDEBUG -c src/main.c -o build/main.o
cc -O3 -Wall -Wextra -Wpedantic -std=c11 -DNDEBUG -c src/kernels.c -o build/kernels.o
cc -c src/kernels_arm64.S -o build/kernels_arm64.o
cc  build/main.o build/kernels.o build/kernels_arm64.o -o build/asm-vs-c
build/asm-vs-c
input: 0.062 MiB (16384 floats, 65536 bytes)

correctness (ref = 16446.478516):
  C -O3              16446.478516  rel_err 0.00e+00
  C NEON dep         16446.480469  rel_err 1.19e-07
  C NEON tuned       16446.482422  rel_err 2.38e-07
  asm fadd           16446.484375  rel_err 3.56e-07

throughput:
C -O3                5.47 GiB/s   0.1701 ns/byte  (32768 iters, best 365.331 ms)
C NEON dep          22.53 GiB/s   0.0413 ns/byte  (131072 iters, best 355.085 ms)
C NEON tuned        86.79 GiB/s   0.0107 ns/byte  (524288 iters, best 368.694 ms)
asm fadd           147.54 GiB/s   0.0063 ns/byte  (524288 iters, best 216.891 ms)

speedup:
  asm / C:          26.950x
  asm / NEON dep:    6.549x
  asm / NEON tuned:  1.700x
```