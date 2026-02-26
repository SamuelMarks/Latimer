# The abend completion codes, one per band of spec/why/codes.spec.
# Booth owns A0xx, Latimer owns A1xx, and the two never collide.

isa     why
format  abend
source  latimer

abend A101 image     1   19  THE GUEST IMAGE WAS REFUSED
abend A102 block     20  39  THE IR BLOCK COULD NOT BE BUILT
abend A103 decode    40  59  THE ENCODING WAS NOT DECODED
abend A104 lowering  60  99  NO LOWERING COVERS THE INSTRUCTION
abend A105 host      100 139 THE HOST CANNOT RUN THE BLOCK
abend A106 runtime   140 149 THE CALL NAMED NOTHING THIS BUILD HAS
abend A107 library   150 199 NO SUBSTITUTE STANDS BEHIND THE CALL
abend A108 device    200 249 THE DEVICE REFUSED THE CALL
abend A109 register  250 299 THE REGISTER FILE REFUSED THE ACCESS
abend A10A pcie      300 349 THE PCI EXPRESS FUNCTION REFUSED THE ACCESS
abend A10B payload   350 379 THE KERNEL PAYLOAD WAS NOT UNPACKED
abend A10C measure   380 399 THE MEASUREMENT WAS NOT TRUSTED
abend A10D fault     400 419 THE KERNEL FAULTED WHILE IT RAN
abend A1FF unknown   0   0   REFUSED FOR A REASON THIS BUILD CANNOT NAME
