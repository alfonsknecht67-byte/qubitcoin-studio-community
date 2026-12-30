# Trial 3+ source code

This folder is the complete corresponding source of `App/Trial/qubitcoin-deqode-trial3plus`, the CPU miner of Qubitcoin Studio Community 0.8.5.42.

It is based on the official [qubitcoin-miner](https://github.com/super-quantum/qubitcoin-miner), revision 62b3d51395ce2e2bda0d4ca56368842f4c11b6a9, which builds on cpuminer-opt and cpuminer. The original authors keep their copyright. See `LICENSE`, `COPYING` (GNU GPL version 2) and the notices in the files. The changes are Copyright (c) 2026 Mr. Bone and are also licensed under the GNU GPL version 2.

## Build

On Linux x86-64 (Ubuntu 24.04 or 26.04) with GCC, autoconf, automake, pkg-config, git, Python 3 and the development files of libcurl, OpenSSL, GMP, Jansson and zlib:

```bash
bash build.sh ./out
```

The script checks the input files, applies the patches in the right order, tests the CPU placement and the weight limits, and writes the miner to `out`. A different compiler version gives a different checksum.
