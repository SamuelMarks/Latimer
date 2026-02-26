# The AMDGCN assembler

G'day, Kia ora and Hello!

Text to bytes, using the same tables `src/fe/gcn` decodes with. There's no IR
in the middle, no host and no container. It writes the words, and
`src/be/amd/lt_ahsa.c` or a rig puts them in a file.

It has no command of its own. `make gas` and `make assay` are what run it.

A line is a spec entry read out loud.

    global_store_b32 vdst=0x0 sve=0x0 saddr=0x0 vdata=0x0 vaddr=0x1
        seg=0x2 slc=0x0 glc=0x0 dlc=0x0 offset=0x0

That's the mnemonic, then every field the format has at the target you're
assembling for, apart from the opcode, which the mnemonic already gave. The
order doesn't matter, but every field has to be there, because a bit nobody
mentioned is a bit somebody guessed.

There's no second copy of the encoding in here. The format's mask, where its
opcode sits, its field layout per target and the rule for when a literal dword
follows all come out of `tables/gcn_tab.c`, the same table the decoder reads.
`lt_gxlit` and `lt_gxsrc` are the front end's own, made external instead of
copied.

When two formats claim the same mnemonic, it takes `@fmt` after it. 246 do,
across the eight targets. Seventeen of those are the no-operand instructions
that VOP1 and VOP3 both spell. The rest are DPP, where llvm-mc tells the
sixteen-lane form from the eight-lane one by the operand syntax and not the
name, so `v_mov_b32_dpp` is two entries and you have to say which.

    v_nop@vop1 vdst=0x0 src0=s0
    v_mov_b32_dpp@vop1dpp8 vdst=0x0 dppsel=0xfac688 vsrc0=0x1

The target isn't in the line. It's one per file and the caller says what it
is, because SOP1 has three numberings and `s_mov_b32` is opcode 0x00 on gfx900
and gfx1100 but 0x03 on gfx1030.

## What the values are called

`spec/gcn/opnd.spec` is what each source operand value is called, and
`gen/mkopnd.py` got it by asking llvm-mc instead of reading it out of a book.
It ran `s_mov_b32` over all 256 values of the 8-bit SOP1 source and
`v_mov_b32_e64` over all 512 of the 9-bit VOP3 one, at every target. That's
where the scalar file ending at s101 before gfx1030 and s105 after comes from,
and the `m0` and `null` swap at gfx1100, which is exactly the kind of thing
memory gets wrong.

Only the five fields the front end already treats as sources get names.
`src0`, `src1`, `src2`, `ssrc0` and `ssrc1` print as `s5`, `v3`, `vcc_lo`,
`1.0`, `-4` or `literal`. Everything else prints as a plain number, because
nothing on disk says which of the other fields is a register, and guessing
from the first letter of a field's name isn't a source.

`literal` is this directory's own word for the value the spec's `lit` line
names, and a line that uses it gives `lit=` as well.

## When it refuses

The bytes get decoded again before they're handed back, and anything that
reads back as a different instruction, a different length or a different field
value is refused by name instead of written. That catches a value in a field
the format's own match bits also cover, and an operand that breaks an entry's
`pin`.

`spec/why/codes.spec` numbers the rest. `nomnem`, `nofield`, `fldwide`,
`badsyn` and `nodecode` belong to this layer.

## The escape hatch, which belongs to the rigs

`bits HI:LO=V` sets a range after the line is encoded. `lt_gastr` takes those
out of a line and `lt_gaput` puts them into the words, and `lt_gasm` can't
reach either of them. The assembler writes what the tables name and refuses
what they don't, which is the right rule for an assembler and the wrong one
for a probe. `pythia/asm/lt_sc1.amd` is why it exists, where the whole
question is whether the field the table just grew really describes that bit.
