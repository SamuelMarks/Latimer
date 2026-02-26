/* Generated from spec/why/abend.spec by gen/ltgen.ml. Do not edit. */
/* Hand-editing a completion code is how a manual stops matching a dump. */

#include "lt_abd.h"

const lt_amsg_t lt_abd_msg[] = {
    { 0x101u, "A101", "image",      1u,  19u, "THE GUEST IMAGE WAS REFUSED" },
    { 0x102u, "A102", "block",     20u,  39u, "THE IR BLOCK COULD NOT BE BUILT" },
    { 0x103u, "A103", "decode",    40u,  59u, "THE ENCODING WAS NOT DECODED" },
    { 0x104u, "A104", "lowering",  60u,  99u, "NO LOWERING COVERS THE INSTRUCTION" },
    { 0x105u, "A105", "host",     100u, 139u, "THE HOST CANNOT RUN THE BLOCK" },
    { 0x106u, "A106", "runtime",  140u, 149u, "THE CALL NAMED NOTHING THIS BUILD HAS" },
    { 0x107u, "A107", "library",  150u, 199u, "NO SUBSTITUTE STANDS BEHIND THE CALL" },
    { 0x108u, "A108", "device",   200u, 249u, "THE DEVICE REFUSED THE CALL" },
    { 0x109u, "A109", "register", 250u, 299u, "THE REGISTER FILE REFUSED THE ACCESS" },
    { 0x10Au, "A10A", "pcie",     300u, 349u, "THE PCI EXPRESS FUNCTION REFUSED THE ACCESS" },
    { 0x10Bu, "A10B", "payload",  350u, 379u, "THE KERNEL PAYLOAD WAS NOT UNPACKED" },
    { 0x10Cu, "A10C", "measure",  380u, 399u, "THE MEASUREMENT WAS NOT TRUSTED" },
    { 0x10Du, "A10D", "fault",    400u, 419u, "THE KERNEL FAULTED WHILE IT RAN" },
    { 0x1FFu, "A1FF", "unknown",    0u,   0u, "REFUSED FOR A REASON THIS BUILD CANNOT NAME" },
};

const uint32_t lt_abd_msgn =
    (uint32_t)(sizeof lt_abd_msg / sizeof lt_abd_msg[0]);

const char *const lt_abd_src = "latimer";
