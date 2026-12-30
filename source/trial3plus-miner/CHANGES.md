# Changes to qubitcoin-miner in Trial 3+

Copyright (c) 2026 Mr. Bone. GNU GPL version 2. All changes were made in 2026. `build.sh` adds a notice to every changed C file.

1. `linux-core-first.patch`: CPU placement on Linux uses the physical cores first.
2. `deqode-cpu-performance.patch`: saved SHA-256 tag state and faster witness encoding.
3. `deqode-paired.patch`: the solver prefers independent X/Z column pairs of the same qubit.
4. `trial2-on-paired.patch` and `trial3-on-trial2.patch`: larger batches, a wider collision window and a faster join.
5. `trial3-plus.patch`: builds the lookup tables faster and with a better memory order.
6. `measure52.patch` and `witness52.h`: count attempts and report found solutions to Studio, which checks each one independently. They do not change the search.

`driver.c` and `bounds3.c` are offline test programs. The network rules, the weight limit and the acceptance target are unchanged.
