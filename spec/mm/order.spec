# What a litmus test may say that the IR ladders do not cover. The ordering and
# scope ladders themselves live in spec/ir/ops.spec, because a host has to read
# them and a host may not read anything under spec/mm.

isa     mm
format  litmus
source  latimer

space   global    0
space   shared    1

place   samewave    0
place   samegroup   1
place   crossgroup  2
