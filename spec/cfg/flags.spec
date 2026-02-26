# Every switch Latimer reads out of its environment. The number cannot change and must always be stable.

isa     cfg
format  flags
source  latimer

# LT_OPT is a level, not a set of switches. Nought is the default and turns
# nothing on. Each level takes in the one below it, so three is everything.
#
#     LT_OPT=2            level two
#     LT_OPT=1,+name      level one and one more
#     LT_OPT=2,-name      level two less one
#
# The level is what an optimisation owes as much as when it comes on, and the
# three obligations are not the same obligation.
#
#     1  it emits the same bytes, and tests/optchk.sh holds the digest
#        tests/bench keeps over every emitted byte equal with it on and off
#     2  it emits different bytes and computes the same answers, so the digest
#        is expected to move and ltx, ltrt and ltblas are not, and it says
#        below itself what makes that a claim rather than a hope
#     3  it may change an answer, and it states its bound below itself
#
# What a level two row owes depends on what it touches. A change to a fence, a
# barrier, or the ordering or scope of a memory operation names a model under
# spec/mm, because a test not catching a reordering is not a model permitting
# one and no amount of running will make it one. Anything else names the
# differential runners instead, because it is deterministic and surviving ltx,
# ltrt and ltblas is evidence rather than luck.
#
# So a level two row carries a model line or a runners line and not both, and a
# level three row carries a bound line. Generation fails on a row carrying the
# wrong one, or neither.
#
# There is no syntax for an optimisation that is on by default.

level 0  nothing, the default
level 1  it emits the same bytes
level 2  it emits different bytes and computes the same answers
level 3  it may change an answer, and it states its bound

opt 1 nought 1  nothing reads it, and it is here so the check has a flag to run before the first optimisation does

opt 2 regpack 2  the scratch registers sit above the values rather than below them, and only as many of them as the lowerings reached
runners ltx ltrt ltblas

opt 3 spvflow 2  the SPIR-V host emits structured control flow where the segment graph proves it safe, and the state machine where it does not
runners ltx ltrt ltblas spvd

opt 4 valmaj 2  the frame holds a value's copies across the lanes of a wave next to each other rather than one lane's values next to each other
runners ltx ltrt ltblas

# Wide execution is the first optimisation a level does not switch on. It owes
# the same runners a level-two row owes and it keeps the same promise, so it is
# level two, but a whole wave in a vector register is a different enough shape
# that turning it on is a decision and not a default. It rests on valmaj, since
# a lane's copies must lie next to each other before a single load can gather
# the wave, so it names that as what it needs.

opt 5 wide 2  a wave's lanes run together in AVX-512 registers rather than one after another, with EXEC in a k mask, and any operation not yet vectorised falls back to the lane-at-a-time path
runners ltx ltrt ltblas
optin
need valmaj

# What changes what runs. None of these is an optimisation, since there is no
# faster or slower about any of them and none has a sensible default. The five that
# name a path on this machine are deliberately not here, because where a file
# lives is a different question from what Latimer does.

knob 20 LT_TRACE  every KFD ioctl the device serves is printed as it is served
knob 21 LT_TOPO   fields of the device's sysfs topology, named k=v and separated by commas
knob 22 LT_VKDEV  which Vulkan device the SPIR-V host runs on, matched by name
knob 23 LT_LAENE  the agent set the HSA surface presents, each agent target:engine, separated by commas
knob 24 LT_NVS    which of the probes in pythia/spec/probe.spec the nvs test puts to the driver
