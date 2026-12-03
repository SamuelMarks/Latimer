<div align="center">
  <img src="assets/latimer-logo.png" alt="Latimer" width="720">
  <h1>LATIMER</h1>
</div>

Latimer is a dynamic binary translator that allows a user to run already compiled programs on multiple different GPUs as well as CPUs. 

## Getting started

There are prebuilt binaries on the [releases page](https://github.com/Zaneham/Latimer/releases) if you'd rather not build it and just want to work with the thing. Unpack one and run the same commands from inside it, without the `make`.

You need a C compiler (most will do please check below), NASM and make. You don't need a GPU, and you only need OCaml if you change something under `spec/`, because the generated tables are checked in.

    make
    ./ltrun --host cpu tests/kernels/tri_vadd.hsaco
    ./ltrun --host cpu tests/kernels/tri_vadd.cubin
    ./ltrun --host cpu tests/kernels/tri_vadd.ptx

That's one kernel compiled three ways for two vendors. Each run translates it for the machine you're on, runs it, and prints a digest at the end, and all three digests match.

To see what Latimer can use on your machine, run the doctor:

    ./ltrun --check

To run a whole program that expects a card:

    make latimer ltdemo
    ./latimer ./ltdemo tests/kernels/tri_vadd.cubin

`ltdemo` is a small CUDA program that adds two vectors. `latimer` starts it with Latimer's shim in place of the vendor's library, so the kernel gets translated and run here, and afterwards it tells you which library the program really loaded and anything it refused. Swap `./ltdemo` for your own program and its arguments.

If you have a card, `make check` works out what's in the machine and runs a kernel on each host it finds. `make run RUN=<kernel>` runs one kernel on the best host, and `LT_HOST=cpu`, `nv` or `amd` picks one yourself.

## Using it

    make quick                              run everything under Getting started for you
    make latimer ltrace ltdbg ltas scan     build the launcher and the tools its words call
    ./latimer doctor                        what this machine can use
    ./latimer list kernel.cubin             list the kernels in a file
    ./latimer run --host cpu kernel.cubin   run it on cpu, nv or amd
    ./latimer ./program                     run a whole program
    ./latimer -n ./program                  say what would happen, don't run it
    ./latimer trace kernel.ptx name         print everything that happened
    ./latimer debug kernel.ptx name         step through one operation at a time
    ./latimer scan kernel.cubin             lower it and tally what refused
    ./latimer asm -p kernel.cubin           every SASS instruction as source
    ./latimer env                           every setting you can change

Each word hands on to a tool that still works by itself: `ltrun`, `ltrace`, `ltdbg`, `scan` and `ltas`.

If a kernel crashes, Latimer replays it on the CPU and writes a dump saying exactly where and why. Yes this has saved me an unholy amount of time.

## Features

- Runs kernels compiled for one vendor on another vendor's card, or on a CPU with no card at all. Ollama with qwen2.5, built for NVIDIA, has run on an AMD machine.
- Four guests: AMDGCN, PTX, SASS and Tenstorrent Tensix.
- Eight hosts: x86-64, aarch64, RV64, z/Architecture, SPIR-V through Vulkan, AMD cards, NVIDIA cards and the Tensix SFPU.
- Every hardware fact says where it was read. Opcodes are never typed from memory, and every encoding table is checked against a real assembler.
- A memory model checked with litmus tests across x86, aarch64, RISC-V, z/Architecture (don't ask, or do!), AMDGCN and PTX.
- No CUDA toolkit anywhere. PTX is a published grammar, and what's known about SASS comes from [Mesa NAK](https://gitlab.freedesktop.org/mesa/mesa/-/tree/main/src/nouveau/compiler), [SASS King](https://github.com/florianmattana/sass-king) and from asking the card.

Please do note with Ollama. For now those runs use ggml's kernels compiled by [Booth](https://github.com/Zaneham/Booth) which is currently the suggested compiler of choice, with Ollama itself unchanged. A downloaded Ollama finds the fake Latimer card and loads a model onto it and as of writing stops at `cudaFuncGetAttributes`, which the shim doesn't answer yet. That one is next.

## Status

Where it builds:

| Platform | State |
|---|---|
| Windows x86-64, gcc (MinGW) | Built and tested |
| Linux x86-64, aarch64 and RV64, gcc | Built and tested on cfarm |
| Linux x86-64, clang 18 | Built and tested |
| Linux x86-64 and aarch64, gcc 13 | Built and tested on every push, in CI |
| Windows x86-64, gcc 16 (MSYS2) | Built and tested on every push, in CI |
| musl, the BSDs | Should compile, untested |
| macOS, MSVC | Not supported |

Hosts, where a kernel can end up. Ops is how many of Lingua's 183 operations the host emits, from `tests/mtx.want`.

| Host | Ops | Tests | Has run on |
|---|---|---|---|
| x86-64 | 175 | 74 | A Ryzen 5 7600X. Qwen answered on it |
| aarch64 | 175 | 41 | cfarm |
| RV64 | 175 | 44 | cfarm |
| z/Architecture | not in the matrix | 63 | z390, and briefly a real mainframe |
| SPIR-V through Vulkan | 163 | 35 | An RTX 4060 Ti and a Radeon (gfx1036) |
| NVIDIA SASS, sm_89 | 162 | 50 | An RTX 4060 Ti |
| AMD, gfx942 and gfx1100 | 163 | 32 | An MI300X (gfx942) |
| Tensix SFPU | not in the matrix | 30 | A Blackhole. Wormhole is checked against what Tenstorrent publishes |

Guests, what it can read:

| Guest | Tests | Against a real corpus |
|---|---|---|
| SASS | 184 | Ollama's ggml at sm_89, where 3669 of 6714 kernels refuse nothing and 97.6% of instructions lower |
| PTX | 93 | Booth's output lowers, including all twelve BLAS kernels. ggml's own PTX mostly stops on nested scopes and `vprintf` |
| AMDGCN, gfx900 to gfx1200 | 109 | 1866 of 2138 kernels over eight targets refuse nothing |
| Tensix, Wormhole B0 and Blackhole | 53 | Checked against tt-llk |

## Subsystems

- The shim answers the CUDA driver and runtime APIs, HSA and cuBLAS, so programs run unmodified.
- Lingua is the one IR in the middle. It never learns which vendor is on either side, and the build fails if anything tries to.
- Palare is a virtual device deep enough for ROCm's own runtime and the real amdgpu driver to run against it. See [PALARE.md](PALARE.md).
- Laene is for programs that want more than one device, with each device backed by whatever engine you configure.
- Pythia probes the vendor's own stack instead of trusting anyone's notes about it. Its Nvidia mega guzzler 3000 is the Extractor 3000, the Sifter 4000 and the NVIDIA Annihilator 5000. See [pythia/readme.md](pythia/readme.md).
- why gives every refusal one of 318 numbered reasons and writes the abend dump.

## Documentation

- [PALARE.md](PALARE.md), the virtual device and how deep it goes
- [agents.md](agents.md), a tour of the codebase
- [FINDINGS.md](FINDINGS.md), everything probing the hardware turned up
- [BENCHMARK.md](BENCHMARK.md), how long translation and running take
- [pythia/readme.md](pythia/readme.md), the probes
- [blas/README.md](blas/README.md), the cuBLAS calls Latimer answers itself
- [spec/SOURCES.md](spec/SOURCES.md), every document the specs cite
- [src/as/amd](src/as/amd/README.md) and [src/as/sass](src/as/sass/README.md), the assemblers

## Working on Latimer itself

The translator itself is a bit of a doozy but not too large all things considered. It's around 37,340 semicolons of C in `src/`, with about as much again in `tests/`, and [agents.md](agents.md) has a key to every file.

If you feel like editing Latimer in any way the below is quite useful:

    make test       every test, each in its own process
    make assay      every encoding table against its assembler
    make layers     who may name whom
    make rules      the rules, as far as a script can check
    make cites      every hardware fact says where it was read
    make sources    every document the specs cite is where they say
    make gen        regenerate tables/ from spec/, needs OCaml
    make regen      every generated spec file is what its generator makes
    make help       everything else

## Etymology

A latimer was a medieval interpreter, from *latiner*, someone who knew Latin and could speak to foreigners on your behalf. Which I think fits rather well for a binary translator of all things.

The logo itself contains poems in two old languages. Isidore of Seville asked *ubi sunt reges?* Where are the kings? Centuries later an unknown Anglo-Saxon poet, writing about a man who had buried his lord and outlived everyone he loved, asked that same question again: *hwær cwom mearg? hwær cwom mago?* Where is the horse? Where is the young man? When you're trying to convey emotions as profound as grief you can't just copy Isidore or someone else. Kings and emperors meant little to him, so he grieved in horses and friends and empty benches, and it still reaches us a thousand years on.

## Acknowledgements 

- The people behind [Mesa's NAK](https://gitlab.freedesktop.org/mesa/mesa/-/tree/main/src/nouveau/compiler). Most of what Latimer knows about SASS comes from NAK, and they also pointed me at sources I'd never have found on my own.
- Florian Mattana's [SASS King](https://github.com/florianmattana/sass-king), and the write-ups behind it ([part one](https://florianmattana.com/posts/sass_king/), [part two](https://florianmattana.com/posts/sass-king-part-2-reading-the-compiler-mind/)).
- Various wonderful people who have emailed in about my GPU compiler [Booth](https://github.com/Zaneham/Booth)
- [Hot Aisle](https://hotaisle.xyz/) who has been helping with Booth and this project by extension by providing access to the MI300X I have been testing on
- Tenstorrent who provided a Blackhole accelerator 
- My friends, family and wonderful colleagues who cared about me enough to listen to me rambling on about sweeping opcode lists.

## Where this is going

- Palare all the way down, with an unmodified ROCm stack running ggml on it with no AMD card in the machine.
- Level four in front of the real amdgpu driver. Config space, BARs and MSI-X are modelled and tested, and next they get presented to the driver.
- Whole waves in vector registers by default. `LT_OPT=wide` already does it on x86-64 with AVX-512, and the other hosts are next.
- Proper abend dumps for real GPU faults, by replaying the faulting launch on the CPU and stopping at the exact lane and instruction.

## On Reverse Engineering

None of NVIDIA's tooling has been used during this project (nvcc, nvdisasm, cuobjdump). It all had to be painfully done myself unfortunately and several of the tools I made and used exist within this repository (please mind the names, my flatmate introduced white rum to me that day)

NVIDIA doesn't document SASS (unfortunately), so there was no manual to read and nothing to disassemble with. Instead I asked my own card. Latimer's own subsystem Pythia writes a small kernel, sets one bit of an instruction at a time, runs it, and watches what changes. The NVIDIA Extractor 3000 maps what each bit of an instruction word does, and the Sifter 4000 sweeps the whole opcode space looking for instructions nobody names. Everything Latimer knows about SASS comes from that, from Mesa's NAK and SASS King, and from PTX, which NVIDIA does publish. Each fact says where it came from, and you can trace it back in [FINDINGS.md](FINDINGS.md) and [spec/SOURCES.md](spec/SOURCES.md).

What Latimer never does is take apart NVIDIA's own software to read the answers out of it. Running somebody's compiled program through a translator is a different thing, and that's the whole point of Latimer, the same as QEMU or Rosetta. Give it a cubin and it'll translate it, whoever compiled it.

Throughout my project if I had to use a compiler to test I used my own which is called Booth.

## License

Apache 2.0, see [LICENSE](LICENSE).

## Contact

Feel free to contact me on the email attached to my GitHub, LinkedIn or you're more than welcome to visit my [website](https://zanehambly.com). 
