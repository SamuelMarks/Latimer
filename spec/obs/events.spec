# What Latimer saw while it ran. The number cannot change and must always be stable.

isa     obs
format  events
source  latimer

class mod
class mem
class run
class lane
class why
class blas
class reg

event 1   load     mod   a module image arrived
event 2   xlate    mod   a kernel was translated
event 3   drop     mod   a module was unloaded
event 4   carry    mod   which front end carried a kernel

event 10  alloc    mem   device memory was reserved
event 11  release  mem   device memory was released
event 12  copyin   mem   memory was copied to the device
event 13  copyout  mem   memory was copied from the device

event 20  launch   run   a kernel launch began
event 21  group    run   one group of the grid started
event 22  retire   run   the launch finished

event 30  step     lane  one operation retired
event 31  read     lane  a lane read memory
event 32  write    lane  a lane wrote memory
event 33  barrier  lane  a lane reached a barrier
event 34  branch   lane  a branch was taken
event 35  finish   lane  a lane finished

event 40  refuse   why   a layer refused to go on
event 41  trap     why   an observation point stopped the run

event 50  blsub    blas  a BLAS call was answered by a substitute kernel
event 51  blrej    blas  a BLAS call found no substitute and refused

event 60  mmio     reg   a register was written
event 61  dbell    reg   a doorbell was rung
event 62  irq      reg   an interrupt entry was written
event 63  pm4      reg   a PM4 packet was consumed
event 64  mes      reg   a MES packet was consumed
