# PTX names for the two IR ladders. A scope or ordering qualifier is an
# annotation on an instruction rather than a choice of instruction, so it is
# matched here and not in lower.spec, which would need one rule per pair.
#
# The warp is deliberately absent. PTX 9.2 section 8.5 says outright that it is
# not a scope and that the CTA is the smallest collection of threads that is
# one, so lane and wave have no name on this guest.

isa     ptx
format  memmap
source  ptx-isa

scp     cta       group
scp     cluster   cluster
scp     gl        agent
scp     gpu       agent
scp     sys       system

ord     weak      weak
ord     relaxed   relaxed
ord     acquire   acquire
ord     release   release
ord     acq_rel   acqrel
ord     sc        sc

# membar names a level and no ordering, so the annotation has to come from
# somewhere. sc is the strongest the ladder has and therefore the one value
# that cannot be too weak. A decision, not a reading.
#
# The scope default is the same decision made the same way. A fence whose
# scope no modifier names reaches the whole system, because the two halves of
# a default have to point one way: a bare fence defaulting to sc at lane would
# be the strongest ordering over the narrowest reach, which is weaker than
# either half reads. A host that honours a narrow scope faithfully then has to
# floor it to stay safe, and the SPIR-V host did.

fdflt   sc      system
