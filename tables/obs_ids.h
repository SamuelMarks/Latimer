/* Generated from spec/obs/events.spec by gen/ltgen.ml. Do not edit. */
/* Every byte came from somewhere, and not from you. */

#ifndef LT_OBS_IDS_H
#define LT_OBS_IDS_H

#define LT_OC_MOD           1u
#define LT_OC_MEM           2u
#define LT_OC_RUN           4u
#define LT_OC_LANE          8u
#define LT_OC_WHY          16u
#define LT_OC_BLAS         32u
#define LT_OC_REG          64u
#define LT_OC_ALL         127u

#define LT_O_LOAD          1u
#define LT_O_XLATE         2u
#define LT_O_DROP          3u
#define LT_O_CARRY         4u
#define LT_O_ALLOC        10u
#define LT_O_RELEASE      11u
#define LT_O_COPYIN       12u
#define LT_O_COPYOUT      13u
#define LT_O_LAUNCH       20u
#define LT_O_GROUP        21u
#define LT_O_RETIRE       22u
#define LT_O_STEP         30u
#define LT_O_READ         31u
#define LT_O_WRITE        32u
#define LT_O_BARRIER      33u
#define LT_O_BRANCH       34u
#define LT_O_FINISH       35u
#define LT_O_REFUSE       40u
#define LT_O_TRAP         41u
#define LT_O_BLSUB        50u
#define LT_O_BLREJ        51u
#define LT_O_MMIO         60u
#define LT_O_DBELL        61u
#define LT_O_IRQ          62u
#define LT_O_PM4          63u
#define LT_O_MES          64u

#endif
