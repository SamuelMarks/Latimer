#!/usr/bin/env python3
# mkspv.py -- cut the SPIR-V numbers the back end uses out of the Khronos
# machine-readable grammar, so none of them is ever typed from memory.
#
#   python gen/mkspv.py path-to-SPIRV-Headers

import json
import os
import sys

if len(sys.argv) < 2:
    sys.exit("usage: python gen/mkspv.py path-to-SPIRV-Headers")
HDR = sys.argv[1]
U1  = os.path.join(HDR, "include", "spirv", "unified1")
VER = (1, 5)

OPS = """
ExtInstImport ExtInst MemoryModel EntryPoint ExecutionMode Capability
TypeVoid TypeBool TypeInt TypeFloat TypeVector TypeArray TypeStruct
TypePointer TypeFunction ConstantTrue ConstantFalse Constant
ConstantComposite ConstantNull Function FunctionEnd Variable Load Store
AccessChain
Decorate MemberDecorate CompositeExtract ConvertFToU ConvertFToS
ConvertSToF ConvertUToF UConvert SConvert FConvert ConvertUToPtr Bitcast
SNegate FNegate IAdd FAdd ISub FSub IMul FMul UDiv SDiv FDiv UMod SRem
UMulExtended SMulExtended IsNan IsInf LogicalNotEqual LogicalOr LogicalAnd
LogicalNot Select IEqual INotEqual UGreaterThan SGreaterThan
UGreaterThanEqual SGreaterThanEqual ULessThan SLessThan ULessThanEqual
SLessThanEqual FOrdEqual FUnordEqual FOrdNotEqual FUnordNotEqual
FOrdLessThan FUnordLessThan FOrdGreaterThan FUnordGreaterThan
FOrdLessThanEqual FUnordLessThanEqual FOrdGreaterThanEqual
FUnordGreaterThanEqual ShiftRightLogical ShiftRightArithmetic
ShiftLeftLogical BitwiseOr BitwiseXor BitwiseAnd Not BitReverse BitCount
AtomicExchange AtomicCompareExchange AtomicIAdd AtomicISub AtomicSMin
AtomicUMin AtomicSMax AtomicUMax AtomicAnd AtomicOr AtomicXor LoopMerge
SelectionMerge Label Branch BranchConditional Switch Return
ControlBarrier MemoryBarrier
GroupNonUniformAll GroupNonUniformAny GroupNonUniformBroadcastFirst
GroupNonUniformBallot GroupNonUniformShuffle
GroupNonUniformIAdd GroupNonUniformSMin GroupNonUniformUMin
GroupNonUniformSMax GroupNonUniformUMax GroupNonUniformBitwiseAnd
GroupNonUniformBitwiseOr GroupNonUniformBitwiseXor
GroupNonUniformLogicalAnd GroupNonUniformLogicalOr
GroupNonUniformLogicalXor
""".split()

ENUMS = [
 ("Capability", """Shader Int8 Int16 Int64 Float16 Float64 Int64Atomics
                   GroupNonUniform GroupNonUniformVote
                   GroupNonUniformBallot GroupNonUniformShuffle
                   GroupNonUniformArithmetic
                   StorageBuffer8BitAccess
                   StorageBuffer16BitAccess RoundingModeRTZ
                   PhysicalStorageBufferAddresses"""),
 ("ExecutionModel",   "GLCompute"),
 ("AddressingModel",  "PhysicalStorageBuffer64"),
 ("MemoryModel",      "GLSL450"),
 ("ExecutionMode",    "LocalSize RoundingModeRTZ"),
 ("StorageClass",     "Input Function Workgroup StorageBuffer PhysicalStorageBuffer"),
 ("Decoration",       "Block BuiltIn ArrayStride Offset DescriptorSet Binding"),
 ("BuiltIn",          """LocalInvocationId WorkgroupSize WorkgroupId NumWorkgroups
                         SubgroupLocalInvocationId"""),
 ("FunctionControl",  "None"),
 ("MemoryAccess",     "Aligned"),
 ("MemorySemantics",  """Relaxed Acquire Release AcquireRelease UniformMemory
                         SequentiallyConsistent WorkgroupMemory"""),
 ("Scope",            "CrossDevice Device Workgroup Subgroup"),
 ("GroupOperation",   "Reduce"),
 ("SelectionControl", "None"),
 ("LoopControl",      "None"),
]

GLSL = """
Fma Sqrt Log2 Exp2 Sin Cos Tanh Floor Ceil RoundEven Trunc FAbs FMin FMax
SMin SMax UMin UMax FindUMsb Ldexp FrexpStruct
""".split()


def load(name):
    with open(os.path.join(U1, name), encoding="utf-8") as f:
        return json.load(f)


def value(v):
    return int(v, 16) if isinstance(v, str) else int(v)


def main():
    core = load("spirv.core.grammar.json")
    glsl = load("extinst.glsl.std.450.grammar.json")
    with open(os.path.join(HDR, "COMMIT"), encoding="utf-8") as f:
        commit = f.read().strip()

    ops = {i["opname"]: i["opcode"] for i in core["instructions"]}
    kinds = {k["kind"]: {e["enumerant"]: value(e["value"]) for e in k["enumerants"]}
             for k in core["operand_kinds"] if "enumerants" in k}
    ext = {i["opname"]: i["opcode"] for i in glsl["instructions"]}

    out = ["# Generated from the Khronos SPIR-V grammar by gen/mkspv.py. Do not edit.",
           "# SPIR-V opcodes and enumerants, and the GLSL.std.450 instructions.",
           "",
           "isa      spv",
           "format   ops",
           "source   KhronosGroup/SPIRV-Headers@%s" % commit,
           "version  %d %d" % VER,
           "magic    %s" % core["magic_number"],
           ""]
    for o in OPS:
        out.append("op    %-26s %d" % (o, ops["Op" + o]))
    out.append("")
    for kind, names in ENUMS:
        for n in names.split():
            out.append("enum  %-18s %-30s %d" % (kind, n, kinds[kind][n]))
    out.append("")
    for g in GLSL:
        out.append("ext   GLSL.std.450 %-26s %d" % (g, ext[g]))
    out.append("")

    with open("spec/spv/ops.spec", "w", newline="\n", encoding="utf-8") as f:
        f.write("\n".join(out))
    print("mkspv: %d ops, %d enumerants, %d GLSL.std.450 instructions from %s"
          % (len(OPS), sum(len(n.split()) for _, n in ENUMS), len(GLSL), commit))


main()
