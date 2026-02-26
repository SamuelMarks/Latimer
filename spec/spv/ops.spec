# Generated from the Khronos SPIR-V grammar by gen/mkspv.py. Do not edit.
# SPIR-V opcodes and enumerants, and the GLSL.std.450 instructions.

isa      spv
format   ops
source   KhronosGroup/SPIRV-Headers@496543121ce6419f23d6fa5d7194ba66c36212d2
version  1 5
magic    0x07230203

op    ExtInstImport              11
op    ExtInst                    12
op    MemoryModel                14
op    EntryPoint                 15
op    ExecutionMode              16
op    Capability                 17
op    TypeVoid                   19
op    TypeBool                   20
op    TypeInt                    21
op    TypeFloat                  22
op    TypeVector                 23
op    TypeArray                  28
op    TypeStruct                 30
op    TypePointer                32
op    TypeFunction               33
op    ConstantTrue               41
op    ConstantFalse              42
op    Constant                   43
op    ConstantComposite          44
op    ConstantNull               46
op    Function                   54
op    FunctionEnd                56
op    Variable                   59
op    Load                       61
op    Store                      62
op    AccessChain                65
op    Decorate                   71
op    MemberDecorate             72
op    CompositeExtract           81
op    ConvertFToU                109
op    ConvertFToS                110
op    ConvertSToF                111
op    ConvertUToF                112
op    UConvert                   113
op    SConvert                   114
op    FConvert                   115
op    ConvertUToPtr              120
op    Bitcast                    124
op    SNegate                    126
op    FNegate                    127
op    IAdd                       128
op    FAdd                       129
op    ISub                       130
op    FSub                       131
op    IMul                       132
op    FMul                       133
op    UDiv                       134
op    SDiv                       135
op    FDiv                       136
op    UMod                       137
op    SRem                       138
op    UMulExtended               151
op    SMulExtended               152
op    IsNan                      156
op    IsInf                      157
op    LogicalNotEqual            165
op    LogicalOr                  166
op    LogicalAnd                 167
op    LogicalNot                 168
op    Select                     169
op    IEqual                     170
op    INotEqual                  171
op    UGreaterThan               172
op    SGreaterThan               173
op    UGreaterThanEqual          174
op    SGreaterThanEqual          175
op    ULessThan                  176
op    SLessThan                  177
op    ULessThanEqual             178
op    SLessThanEqual             179
op    FOrdEqual                  180
op    FUnordEqual                181
op    FOrdNotEqual               182
op    FUnordNotEqual             183
op    FOrdLessThan               184
op    FUnordLessThan             185
op    FOrdGreaterThan            186
op    FUnordGreaterThan          187
op    FOrdLessThanEqual          188
op    FUnordLessThanEqual        189
op    FOrdGreaterThanEqual       190
op    FUnordGreaterThanEqual     191
op    ShiftRightLogical          194
op    ShiftRightArithmetic       195
op    ShiftLeftLogical           196
op    BitwiseOr                  197
op    BitwiseXor                 198
op    BitwiseAnd                 199
op    Not                        200
op    BitReverse                 204
op    BitCount                   205
op    AtomicExchange             229
op    AtomicCompareExchange      230
op    AtomicIAdd                 234
op    AtomicISub                 235
op    AtomicSMin                 236
op    AtomicUMin                 237
op    AtomicSMax                 238
op    AtomicUMax                 239
op    AtomicAnd                  240
op    AtomicOr                   241
op    AtomicXor                  242
op    LoopMerge                  246
op    SelectionMerge             247
op    Label                      248
op    Branch                     249
op    BranchConditional          250
op    Switch                     251
op    Return                     253
op    ControlBarrier             224
op    MemoryBarrier              225
op    GroupNonUniformAll         334
op    GroupNonUniformAny         335
op    GroupNonUniformBroadcastFirst 338
op    GroupNonUniformBallot      339
op    GroupNonUniformShuffle     345
op    GroupNonUniformIAdd        349
op    GroupNonUniformSMin        353
op    GroupNonUniformUMin        354
op    GroupNonUniformSMax        356
op    GroupNonUniformUMax        357
op    GroupNonUniformBitwiseAnd  359
op    GroupNonUniformBitwiseOr   360
op    GroupNonUniformBitwiseXor  361
op    GroupNonUniformLogicalAnd  362
op    GroupNonUniformLogicalOr   363
op    GroupNonUniformLogicalXor  364

enum  Capability         Shader                         1
enum  Capability         Int8                           39
enum  Capability         Int16                          22
enum  Capability         Int64                          11
enum  Capability         Float16                        9
enum  Capability         Float64                        10
enum  Capability         Int64Atomics                   12
enum  Capability         GroupNonUniform                61
enum  Capability         GroupNonUniformVote            62
enum  Capability         GroupNonUniformBallot          64
enum  Capability         GroupNonUniformShuffle         65
enum  Capability         GroupNonUniformArithmetic      63
enum  Capability         StorageBuffer8BitAccess        4448
enum  Capability         StorageBuffer16BitAccess       4433
enum  Capability         RoundingModeRTZ                4468
enum  Capability         PhysicalStorageBufferAddresses 5347
enum  ExecutionModel     GLCompute                      5
enum  AddressingModel    PhysicalStorageBuffer64        5348
enum  MemoryModel        GLSL450                        1
enum  ExecutionMode      LocalSize                      17
enum  ExecutionMode      RoundingModeRTZ                4463
enum  StorageClass       Input                          1
enum  StorageClass       Function                       7
enum  StorageClass       Workgroup                      4
enum  StorageClass       StorageBuffer                  12
enum  StorageClass       PhysicalStorageBuffer          5349
enum  Decoration         Block                          2
enum  Decoration         BuiltIn                        11
enum  Decoration         ArrayStride                    6
enum  Decoration         Offset                         35
enum  Decoration         DescriptorSet                  34
enum  Decoration         Binding                        33
enum  BuiltIn            LocalInvocationId              27
enum  BuiltIn            WorkgroupSize                  25
enum  BuiltIn            WorkgroupId                    26
enum  BuiltIn            NumWorkgroups                  24
enum  BuiltIn            SubgroupLocalInvocationId      41
enum  FunctionControl    None                           0
enum  MemoryAccess       Aligned                        2
enum  MemorySemantics    Relaxed                        0
enum  MemorySemantics    Acquire                        2
enum  MemorySemantics    Release                        4
enum  MemorySemantics    AcquireRelease                 8
enum  MemorySemantics    UniformMemory                  64
enum  MemorySemantics    SequentiallyConsistent         16
enum  MemorySemantics    WorkgroupMemory                256
enum  Scope              CrossDevice                    0
enum  Scope              Device                         1
enum  Scope              Workgroup                      2
enum  Scope              Subgroup                       3
enum  GroupOperation     Reduce                         0
enum  SelectionControl   None                           0
enum  LoopControl        None                           0

ext   GLSL.std.450 Fma                        50
ext   GLSL.std.450 Sqrt                       31
ext   GLSL.std.450 Log2                       30
ext   GLSL.std.450 Exp2                       29
ext   GLSL.std.450 Sin                        13
ext   GLSL.std.450 Cos                        14
ext   GLSL.std.450 Tanh                       21
ext   GLSL.std.450 Floor                      8
ext   GLSL.std.450 Ceil                       9
ext   GLSL.std.450 RoundEven                  2
ext   GLSL.std.450 Trunc                      3
ext   GLSL.std.450 FAbs                       4
ext   GLSL.std.450 FMin                       37
ext   GLSL.std.450 FMax                       40
ext   GLSL.std.450 SMin                       39
ext   GLSL.std.450 SMax                       42
ext   GLSL.std.450 UMin                       38
ext   GLSL.std.450 UMax                       41
ext   GLSL.std.450 FindUMsb                   75
ext   GLSL.std.450 Ldexp                      53
ext   GLSL.std.450 FrexpStruct                52
