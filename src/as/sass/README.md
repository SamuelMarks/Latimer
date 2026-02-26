# The SASS assembler

G'day, Kia ora and Hello!

Text to bytes, using the same tables `src/fe/sass` decodes with. There's no IR
in the middle, no host and no container. It writes the sixteen bytes, and
`pythia/tools/mkcub` or a later wrapper puts them in a file.

    make ltas
    ./ltas file.sass out.bin    one 128-bit word per line, raw
    ./ltas -p kernel.cubin      every instruction as a line of source
    ./ltas -r kernel.cubin      decode, print, assemble back, compare

A line is a spec entry read out loud.

    @PT iadd3.f1 R6, R7, RZ dst=R5 x0=PT xn0=0x1 x1=PT xn1=0x1 pov0=PT
        pov1=PT {delay=0x1 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}

That's the predicate the format declares, the mnemonic, the slots the form
fills, every field the entry names, and the scheduling control in braces.

`.f1` is the form. It's bits 11:9 of the opcode, and it picks what slot b
holds and which source each slot feeds. Every ALU-shaped instruction has one,
because the operands alone don't always settle it, and nine entries allow two
forms that print the same operands. A second suffix, `.o381`, gives the opcode
outright. You only need it when a mnemonic covers more than one opcode at the
target, which twenty-one of them do.

The braces are required and have no default. Get a stall count or a barrier
index wrong and a warp hangs instead of giving a wrong answer, so you write
all six every time, and a line without them is refused rather than given a
guess.

Everything else is `name=value`, because that's what the spec says those bits
are. A register that comes in as a field rather than a slot prints as a field,
so `stg` writes `ra=R2 rb=R5` where `iadd3` writes `R6, R7`. That's decided by
`spec/sass/sm70.spec`, not by anything in here.

## What the values are called

`spec/sass/sm70.spec` has a `vals` line for every field wider than one bit,
and that's the whole list of what the tables know. It says whether a field is
a register, a uniform register, a predicate, a plain number, a mode with
names, or a mode nobody anywhere has named. That last kind prints and parses
as a bare number, and there are twenty-eight of them.

## When it refuses

`spec/why/codes.spec` numbers the refusals. `nomnem`, `nofield`, `fldwide`,
`noctl` and `badsyn` belong to this layer.

Good lord, are you reading this? You must be a fan!
