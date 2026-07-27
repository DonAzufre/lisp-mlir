# R6RS 风格 Scheme 编译器第一版需求文档

**文档版本**：v0.1
**目标阶段**：MVP / 第一版
**目标读者**：Claude Code、项目维护者、后续贡献者
**项目定位**：基于 MLIR/LLVM 的 Scheme 编译器，支持 AOT 与 JIT，采用自定义 Scheme Core 与 CPS 方言，第一版实现可运行常见算法程序的 R6RS 风格子集。

---

## 1. 项目目标

第一版必须交付一条完整、可测试、可扩展的编译链：

```text
Scheme Source
  -> Reader / Parser
  -> AST
  -> Built-in Desugaring
  -> Scheme Core MLIR Dialect
  -> Closure Conversion / Global Resolution
  -> CPS MLIR Dialect
  -> CPS Analysis and Optimization
  -> Direct-style Recovery / Tail-call Lowering
  -> LLVM Dialect
  -> LLVM IR
  -> ORC JIT or Object File
  -> Executable
```

第一版的核心目标不是完整通过 R6RS 一致性测试，而是：

1. 能编译并运行基础 Scheme 程序；
2. 能运行递归、尾递归、高阶函数、闭包、列表、向量和常见算法；
3. AOT 与 JIT 共用同一前端、MLIR pipeline 和 runtime ABI；
4. 在 MLIR 中显式表达、分析和优化 CPS；
5. 保证 proper tail recursion；
6. 具备非移动 GC 和明确的 root 管理；
7. 为后续 `call/cc`、`dynamic-wind`、完整数值塔、宏系统和 R6RS library phase system 预留结构。

---

## 2. 第一版明确范围

### 2.1 已确认的范围决策

第一版采用以下约束：

1. 不实现用户自定义宏；
2. 只实现编译器内置的派生语法展开；
3. 数值只支持 fixnum 与 flonum；
4. fixnum 溢出产生运行时错误，不自动提升为 bignum；
5. 实现内部 CPS 方言、CPS 变换和相关优化；
6. 不向 Scheme 用户暴露 `call/cc`；
7. 不实现 `dynamic-wind`；
8. 提供独立 JIT 运行模式和 AOT 编译模式；
9. AOT 可执行文件不嵌入 Scheme 前端、MLIR pipeline 或运行时 JIT 编译器；
10. 第一版使用单编译单元和自动加载的 Scheme prelude，不实现完整 R6RS library/import phase 系统。

### 2.2 第一版非目标

以下功能必须明确排除，不得在第一版中隐式扩张范围：

* `syntax-rules`
* `syntax-case`
* `datum->syntax`
* 用户自定义宏
* R6RS library phase / visit / invoke 语义
* `call/cc`
* multi-shot continuation
* `dynamic-wind`
* multiple values
* 完整 conditions/exceptions 系统
* bignum
* rational
* complex
* record system
* hashtable
* bytevector
* 完整 ports
* Unicode normalization
* `eval`
* REPL
* AOT 程序内嵌 JIT
* FFI
* 线程
* 增量编译
* 调试器
* R6RS 完整一致性声明

如果实现过程中发现某个非目标功能是内部依赖，应优先设计抽象接口或占位结构，不应直接实现完整功能。

---

## 3. 目标平台与构建约束

### 3.1 第一目标平台

第一版主目标平台：

```text
Linux x86_64
64-bit little-endian
LLVM/MLIR external project build
Clang/LLD toolchain
```

AOT 和 JIT 必须在同一目标平台上工作。

其他平台可以保持源码可移植，但不作为第一版验收条件。

### 3.2 LLVM/MLIR 版本策略

* 项目通过 `LLVM_DIR` 和 `MLIR_DIR` 接入外部 LLVM/MLIR 安装；
* 不将 LLVM/MLIR 源码直接复制进仓库；
* 不依赖未公开的 LLVM 私有接口；
* 版本相关代码必须集中封装；
* CMake 中提供最低支持版本检查；
* 具体基线版本由项目初始化时锁定，并在 `docs/toolchain.md` 中记录；
* 不允许在 runtime ABI 中暴露 LLVM C++ 类型。

### 3.3 构建系统

使用 CMake，推荐 Ninja。

最低命令：

```bash
cmake -S . -B build \
  -G Ninja \
  -DLLVM_DIR=/path/to/lib/cmake/llvm \
  -DMLIR_DIR=/path/to/lib/cmake/mlir \
  -DCMAKE_BUILD_TYPE=Debug

cmake --build build
ctest --test-dir build
```

必须支持：

```text
Debug
Release
RelWithDebInfo
```

---

## 4. 推荐仓库结构

```text
.
├── CMakeLists.txt
├── cmake/
├── docs/
│   ├── architecture.md
│   ├── language-subset.md
│   ├── runtime-abi.md
│   ├── gc.md
│   ├── cps-dialect.md
│   ├── toolchain.md
│   └── known-limitations.md
├── include/Scheme/
│   ├── AST/
│   ├── Reader/
│   ├── Frontend/
│   ├── Dialect/
│   │   ├── SchemeCore/
│   │   └── CPS/
│   ├── Analysis/
│   ├── Conversion/
│   ├── Transforms/
│   ├── RuntimeABI/
│   └── Support/
├── lib/
│   ├── AST/
│   ├── Reader/
│   ├── Frontend/
│   ├── Dialect/
│   │   ├── SchemeCore/
│   │   └── CPS/
│   ├── Analysis/
│   ├── Conversion/
│   ├── Transforms/
│   └── Support/
├── runtime/
│   ├── include/
│   │   └── scheme_runtime.h
│   └── src/
│       ├── Runtime.cpp
│       ├── Value.cpp
│       ├── Object.cpp
│       ├── GC.cpp
│       ├── Symbol.cpp
│       ├── Number.cpp
│       ├── Pair.cpp
│       ├── Vector.cpp
│       ├── String.cpp
│       ├── Closure.cpp
│       ├── IO.cpp
│       ├── Error.cpp
│       └── Trampoline.cpp
├── stdlib/
│   ├── base.scm
│   ├── lists.scm
│   ├── numbers.scm
│   ├── strings.scm
│   ├── vectors.scm
│   └── algorithms.scm
├── tools/
│   └── schemec/
├── test/
│   ├── Reader/
│   ├── Frontend/
│   ├── SchemeCore/
│   ├── CPS/
│   ├── Analysis/
│   ├── Conversion/
│   ├── Runtime/
│   ├── JIT/
│   ├── AOT/
│   └── Integration/
└── examples/
    ├── hello.scm
    ├── factorial.scm
    ├── fibonacci.scm
    ├── sieve.scm
    ├── quicksort.scm
    ├── mergesort.scm
    ├── tree-traversal.scm
    └── closure-counter.scm
```

---

## 5. 源语言子集

### 5.1 Reader

必须支持：

#### 词法元素

* 空白；
* 行注释：`; ...`；
* datum comment：`#; datum`；
* 标识符；
* 布尔值：`#t`、`#f`；
* 字符；
* 字符串；
* 十进制整数；
* 十进制浮点数；
* 符号；
* list；
* dotted list；
* vector；
* quote 缩写：`'datum`。

第一版不要求：

* 嵌套 block comment；
* radix 前缀；
* exactness 前缀；
* rational 字面量；
* complex 字面量；
* bytevector 字面量。

#### 字符

至少支持：

```scheme
#\a
#\space
#\newline
#\tab
```

源文件以 UTF-8 读取。

Reader 将字符转换为 Unicode scalar value。

#### 字符串转义

至少支持：

```text
\\
\"
\n
\r
\t
```

无效转义必须给出源位置诊断。

#### 数值字面量

支持：

```text
0
42
-42
+42
3.14
-0.5
1e10
2.5e-3
```

整数必须检查是否落入 fixnum 范围。

超出 fixnum 范围的整数字面量在编译期报错。

#### 源位置

每个 token、datum 和 AST 节点必须记录：

```text
文件名
起始行列
结束行列
字节偏移
```

宏系统暂未实现，但源位置基础设施必须能在未来承载 expansion trace。

### 5.2 核心语法

必须支持以下核心形式：

```scheme
quote
lambda
if
begin
set!
define
application
```

#### `quote`

支持：

```scheme
'()
'(1 2 3)
'a
'#(1 2 3)
```

quoted datum 必须编译为运行时常量对象或模块初始化代码。

#### `lambda`

支持固定参数与可变参数：

```scheme
(lambda (a b) ...)
(lambda args ...)
(lambda (a b . rest) ...)
```

必须实现：

* arity 元数据；
* 调用时 arity 检查；
* variadic 参数构造为 list；
* 词法作用域；
* 闭包捕获；
* mutable capture boxing。

#### `if`

支持二分支与省略 alternate：

```scheme
(if test consequent alternate)
(if test consequent)
```

省略 alternate 时返回 unspecified。

Scheme 中只有 `#f` 为假，其余值都为真。

#### `begin`

按顺序执行表达式，结果为最后一个表达式。

空 `begin` 返回 unspecified。

#### `set!`

支持：

* 局部绑定；
* captured binding；
* 顶层 global binding。

对 captured mutable variable 必须通过 box 读写。

#### `define`

第一版支持：

```scheme
(define x expr)
(define (f a b) body ...)
```

函数定义语法必须展开为变量定义加 `lambda`。

支持顶层 define。

支持 lambda body 开头的 internal define，并将其规范化为 `letrec` 等价形式。

#### application

支持：

```scheme
(f a b c)
```

求值顺序第一版固定为从左到右。

该行为是第一版的明确实现选择，不应宣称为完整 R6RS 语义。

### 5.3 内置派生语法

以下形式由前端内置展开器处理，不进入最终 Scheme Core 方言：

```scheme
let
named let
let*
letrec
cond
and
or
when
unless
do
```

最低语义要求：

* `let`：并行绑定；
* named `let`：展开为局部递归；
* `let*`：顺序绑定；
* `letrec`：所有绑定在初始化表达式求值前可见；
* `cond`：支持普通 clause 与 `else`；
* 第一版不要求 `=>` clause；
* `and`、`or` 必须短路，并返回原始 Scheme 值；
* `when`、`unless` 返回 unspecified；
* `do` 支持基础迭代语法。

派生语法展开必须保留源位置。

### 5.4 顶层与模块模型

第一版采用：

```text
单源文件
+ 自动加载 prelude
+ 单模块编译
```

不实现 R6RS `library` 和 `import`。

编译器按以下顺序构建模块：

1. runtime primitive declarations；
2. 标准库 Scheme 源码；
3. 用户源码；
4. 生成模块初始化函数；
5. 执行顶层表达式。

所有顶层变量通过稳定的 global binding cell 访问，而不是直接暴露为 LLVM global `SchemeValue`。

这样可以为后续 `eval`、动态重定义和 AOT/JIT 混合预留 ABI。

---

## 6. 运行时值模型

### 6.1 `SchemeValue`

第一版仅支持 64 位目标。

```cpp
using SchemeValue = std::uint64_t;
```

要求所有 heap object 至少 8 字节对齐。

建议低 3 位 tag：

```text
000  heap pointer
001  fixnum
010  character
011  singleton immediate
100-111 reserved
```

建议 singleton 常量：

```text
#f           0x03
#t           0x0B
null         0x13
eof          0x1B
unspecified  0x23
```

具体常量统一定义在：

```text
runtime/include/scheme_runtime.h
include/Scheme/RuntimeABI/ValueLayout.h
```

两处不得复制定义，必须由单一公共描述生成或共享。

#### Fixnum

```text
encoded = (signed_value << 3) | 0b001
```

有效 payload 为有符号 61 位。

所有加减乘必须检测溢出。

溢出行为：

```text
打印 runtime error
终止当前程序
返回非零退出码
```

#### Character

```text
encoded = (unicode_scalar << 3) | 0b010
```

必须拒绝非法 Unicode scalar 和 surrogate range。

#### Flonum

第一版使用 boxed double，不使用 NaN boxing。

### 6.2 Heap object

统一对象头至少包含：

```cpp
struct ObjectHeader {
  std::uint32_t type;
  std::uint32_t flags;
  std::uint64_t sizeBytes;
};
```

第一版 heap object 类型：

```text
Pair
Vector
String
Symbol
Closure
Box
Flonum
GlobalCell
```

可选内部对象：

```text
RootFrameDescriptor
TailCallBuffer
```

#### Pair

```cpp
struct PairObject {
  ObjectHeader header;
  SchemeValue car;
  SchemeValue cdr;
};
```

支持 mutation。

#### Vector

```cpp
struct VectorObject {
  ObjectHeader header;
  std::uint64_t length;
  SchemeValue elements[];
};
```

支持 mutation。

#### String

建议使用 Unicode scalar 数组：

```cpp
struct StringObject {
  ObjectHeader header;
  std::uint64_t length;
  std::uint32_t codepoints[];
};
```

第一版支持 mutable string。

源文件和终端 I/O 使用 UTF-8，runtime 内部 string 使用 Unicode scalar array。

#### Symbol

Symbol 必须 intern。

相同 symbol 名称在同一 Runtime 实例中对应同一 SymbolObject。

Symbol 名称可以引用不可变内部字符串或单独保存 UTF-8 数据。

#### Closure

建议布局：

```cpp
using SchemeEntryFn = SchemeCallResult (*)(
    Runtime*,
    SchemeValue closure,
    std::uint32_t argc,
    const SchemeValue* argv);

struct ClosureObject {
  ObjectHeader header;
  SchemeEntryFn entry;
  std::uint32_t minArity;
  std::uint32_t maxArity;
  std::uint32_t captureCount;
  SchemeValue captures[];
};
```

可变参数函数使用特殊 `maxArity` 标志。

#### Box

```cpp
struct BoxObject {
  ObjectHeader header;
  SchemeValue value;
};
```

用于 captured mutable binding。

#### GlobalCell

```cpp
struct GlobalCellObject {
  ObjectHeader header;
  SchemeValue value;
  std::uint32_t flags;
};
```

至少具有：

```text
initialized
mutable
primitive
```

---

## 7. GC

### 7.1 Collector

第一版必须实现：

```text
非移动
stop-the-world
单线程
mark-sweep
```

不实现：

```text
generational GC
concurrent GC
compacting GC
moving GC
write barrier
```

分配策略允许第一版使用：

* 单向 bump allocation page；
* freelist；
* 大对象单独分配。

实现应优先正确性与可测试性。

### 7.2 Root 管理

不得依赖对 native stack 的未定义保守扫描。

必须使用显式 shadow stack。

建议接口：

```cpp
struct GcRootFrame {
  GcRootFrame* previous;
  std::uint32_t slotCount;
  SchemeValue* slots;
};

void scheme_gc_push_frame(Runtime*, GcRootFrame*);
void scheme_gc_pop_frame(Runtime*, GcRootFrame*);
```

每个编译函数在存在 GC safepoint 时建立 root frame。

以下操作视为可能触发 GC：

```text
任意 heap allocation
symbol interning
string conversion
variadic argument list construction
非尾过程调用
runtime primitive that may allocate
```

必须实现 MLIR 分析或转换，保证所有跨 safepoint 存活的 `!scheme.value` 被保存到 root slot。

第一版允许较保守的方案：

* 为所有参数创建 root slot；
* 为所有跨 safepoint 活跃值创建 root slot；
* slot 在 SSA value 更新时同步更新；
* 非 pointer immediate 允许出现在 root slot，marker 通过 tag 判断。

必须提供 GC stress 模式：

```text
每次可分配操作前触发 GC
```

用于发现漏 root。

### 7.3 Mark

marker 根据 value tag 判断是否为 heap pointer。

不同 object type 的子引用：

```text
Pair        -> car, cdr
Vector      -> elements
String      -> none
Symbol      -> referenced string if applicable
Closure     -> captures
Box         -> value
Flonum      -> none
GlobalCell  -> value
```

symbol intern table、global cells、runtime tail argument buffer和静态常量表必须作为永久 root 或 runtime root。

---

## 8. 调用 ABI 与 proper tail recursion

### 8.1 统一入口 ABI

AOT 与 JIT 代码必须共享稳定的 C ABI。

建议：

```cpp
extern "C" SchemeCallResult scheme_invoke_entry(
    Runtime* runtime,
    SchemeValue closure,
    std::uint32_t argc,
    const SchemeValue* argv);
```

编译生成的 closure entry 采用相同逻辑签名。

`SchemeCallResult` 表示：

```text
Value
TailCall
Error
```

建议结构：

```cpp
enum class SchemeCallKind : std::uint32_t {
  Value,
  TailCall,
  Error
};

struct SchemeCallResult {
  SchemeCallKind kind;
  SchemeValue valueOrClosure;
  std::uint32_t argc;
};
```

TailCall 参数保存在 `Runtime` 拥有的可复用 root buffer 中：

```cpp
struct Runtime {
  ...
  std::vector<SchemeValue> tailArgs;
};
```

`tailArgs` 必须被 GC 视为 root。

#### 非尾调用

非尾 Scheme 调用使用：

```cpp
SchemeValue scheme_runtime_invoke(
    Runtime*,
    SchemeValue closure,
    std::uint32_t argc,
    const SchemeValue* argv);
```

该函数内部运行 trampoline，直到得到 Value 或 Error。

#### 尾调用

尾调用不得递归调用 native entry。

编译代码执行：

1. 写入 `runtime->tailArgs`；
2. 返回 `SchemeCallResult::TailCall`；
3. trampoline 循环调用下一个 closure；
4. native stack 不增长。

该设计必须保证：

```scheme
(let loop ((n 10000000))
  (if (= n 0)
      0
      (loop (- n 1))))
```

在常规栈限制下成功执行。

第一版可以额外优化：

* self tail recursion -> CFG loop；
* 已知局部尾调用 -> LLVM tail call；
* 但 correctness 不得依赖 LLVM 自动尾调用优化。

---

## 9. Frontend AST 与语义分析

### 9.1 AST

AST 至少包含：

```text
LiteralExpr
VariableExpr
QuoteExpr
LambdaExpr
IfExpr
BeginExpr
SetExpr
DefineExpr
CallExpr
```

派生语法必须在进入 Core AST 前展开，或者使用临时 AST 节点后立即规范化。

每个变量引用必须解析为唯一 binding ID：

```text
LocalBinding
CapturedBinding
GlobalBinding
PrimitiveBinding
```

不得在 lowering 阶段继续依赖字符串查找局部变量。

### Mutable capture

需要两阶段分析：

1. 变量是否被捕获；
2. 变量是否被 `set!`。

同时满足时，将 binding 重写为 Box。

### Internal define

lambda body 的 internal define 必须在语义分析阶段规范化。

### 错误诊断

至少包括：

```text
未绑定变量
重复参数
非法 define 位置
set! 未绑定变量
参数列表格式错误
非法 dotted list
arity 静态可知时不匹配
无效数字或字符
```

所有错误必须包含源位置。

---

## 10. Scheme Core MLIR Dialect

建议名称：

```text
scheme_core
```

命名空间：

```text
scheme
```

### 10.1 类型

第一版至少定义：

```mlir
!scheme.value
!scheme.runtime
!scheme.global
```

如有必要可增加：

```mlir
!scheme.closure
!scheme.box
```

但应尽量保持 Scheme 动态值统一为 `!scheme.value`。

### 10.2 Operation

最低操作集：

```text
scheme.module_init
scheme.func
scheme.constant
scheme.quote
scheme.global_addr
scheme.global_load
scheme.global_store
scheme.make_closure
scheme.capture_get
scheme.box
scheme.box_load
scheme.box_store
scheme.call
scheme.tail_call
scheme.return
scheme.primitive
```

控制结构可以：

* 在 Scheme Core 中使用 region-based `scheme.if`；
* 或在 AST lowering 时直接生成 `scf.if` / `cf`；
* 第一版推荐保留 `scheme.if`，以便 CPS 变换看到语言级控制流。

可增加：

```text
scheme.if
scheme.begin
```

但 `begin` 也可在 SSA 顺序中消失。

### 10.3 Interfaces

尽可能实现：

```text
FunctionOpInterface
CallOpInterface
MemoryEffectOpInterface
RegionBranchOpInterface
Symbol interfaces
```

此外定义项目自有接口：

```text
SchemeControlEffectInterface
```

至少提供：

```text
mayAllocate
mayRaiseRuntimeError
mayCaptureContinuation
mayInvokeUnknownProcedure
mayReturnNormally
```

第一版中 `mayCaptureContinuation` 对所有操作为 false，但接口必须保留。

### 10.4 Verifier

至少验证：

* 函数签名合法；
* closure capture 数量匹配；
* global load/store 类型正确；
* call/tail_call 参数为 `!scheme.value`；
* return 类型匹配；
* box 操作类型匹配；
* primitive 名称和 arity 合法；
* module init 唯一。

---

## 11. CPS MLIR Dialect

建议名称：

```text
cps
```

### 11.1 目标

CPS 方言用于：

* 显式表达“剩余计算”；
* 识别尾位置；
* continuation beta reduction；
* continuation 内联；
* dead continuation elimination；
* continuation escape/usage 分析基础；
* 验证未来 `call/cc` 架构；
* 在第一版中最终恢复为 direct style 或 tail-call result ABI。

第一版不创建用户可见 continuation object。

### 11.2 类型

至少定义：

```mlir
!cps.cont<(!scheme.value)>
```

允许内部扩展到多参数 continuation，但第一版函数只返回单个 Scheme value。

可定义：

```mlir
!cps.halt_cont
```

也可使用专用 op 表示 halt。

### 11.3 Operation

最低操作集：

```text
cps.func
cps.make_cont
cps.invoke
cps.tail_call
cps.tail_apply
cps.halt
```

可选：

```text
cps.cont_arg
cps.yield
```

`cps.make_cont` 包含 region，显式列出 captures 和 continuation 参数。

`cps.invoke` 必须是 terminator。

`cps.tail_call` 调用已知 CPS function。

`cps.tail_apply` 调用动态 closure。

`cps.halt` 结束顶层程序并返回最终值。

### 11.4 Verifier

必须验证：

* `cps.func` 无普通 result；
* 每条路径以 CPS terminator 结束；
* continuation signature 与 invoke 参数匹配；
* `cps.invoke` 后无操作；
* captures 数量和 region 参数匹配；
* 不允许 `scheme.return` 出现在 CPS function；
* `cps.halt` 只允许出现在顶层控制链；
* 第一版禁止 reified continuation。

---

## 12. 必须实现的分析与 Pass

### 12.1 前端与 Scheme Core Pass

建议 pass 名称：

```text
scheme-desugar
scheme-resolve-bindings
scheme-normalize-internal-defines
scheme-analyze-captures
scheme-box-mutable-captures
scheme-lower-quoted-data
scheme-closure-convert
scheme-canonicalize
```

### 12.2 CPS Pass

必须实现：

```text
scheme-to-cps
cps-canonicalize
cps-beta-reduce
cps-inline-continuations
cps-dead-continuation-elimination
cps-usage-analysis
cps-escape-analysis
cps-direct-style-recovery
```

`cps-usage-analysis` 至少区分：

```text
unused
one-use
multi-use
unknown
```

第一版中所有 compiler-generated continuation 理论上不应暴露给 Scheme 程序。

`cps-escape-analysis` 至少区分：

```text
local
passed-to-known-cps-function
unknown
```

若遇到不支持的逃逸形式，应在 verifier 或 lowering 中报错，不得静默生成错误代码。

第一版必须将大多数内部 continuation 恢复为：

```text
普通 call
普通 return
CFG block
tail_call 标记
```

不得要求 runtime 支持完整 continuation heap object。

### 12.3 GC Pass

必须实现：

```text
scheme-identify-safepoints
scheme-gc-liveness
scheme-insert-root-frames
scheme-lower-gc-roots
```

第一版允许将多个逻辑 pass 合并实现，但命令行 pipeline 和文档应区分职责。

### 12.4 Lowering Pass

最低转换：

```text
scheme-to-cps
cps-to-scheme-calls
scheme-primitives-to-runtime
scheme-to-llvm
scheme-runtime-abi-to-llvm
```

最终 conversion target 必须将：

```text
scheme dialect
cps dialect
```

标记为 illegal，保证 lowering 完整。

---

## 13. Primitive 与标准库边界

### 13.1 C++ runtime 必须提供的 primitive

#### 类型谓词

```scheme
boolean?
null?
pair?
symbol?
string?
vector?
procedure?
number?
integer?
real?
char?
```

#### 等价关系

runtime 提供：

```scheme
eq?
eqv?
```

`equal?` 尽量使用 Scheme 实现，但可使用 runtime primitive 辅助 cycle detection；第一版允许 `equal?` 仅支持无环 pair/vector/string 结构，并在文档中声明。

#### Pair

```scheme
cons
car
cdr
set-car!
set-cdr!
pair?
```

#### Vector

```scheme
make-vector
vector
vector?
vector-length
vector-ref
vector-set!
```

#### String

```scheme
make-string
string
string?
string-length
string-ref
string-set!
string=?
```

#### Symbol

```scheme
symbol?
symbol=?
symbol->string
string->symbol
```

#### Character

```scheme
char?
char=?
char<?
char<=?
char>?
char>=?
char->integer
integer->char
```

#### 数值

第一版支持 generic primitive：

```scheme
+
-
*
/
=
<
<=
>
>=
zero?
positive?
negative?
abs
quotient
remainder
modulo
```

语义：

* fixnum 与 fixnum：优先 fixnum；
* fixnum 溢出：runtime error；
* 任一操作数为 flonum：转换为 flonum；
* `/`：

  * 两个 fixnum 且整除时可返回 fixnum；
  * 否则返回 flonum；
* `quotient`、`remainder`、`modulo` 只接受 fixnum；
* 除零必须 runtime error；
* 不支持 NaN 精细一致性要求，但行为必须记录。

数学函数可选第一版基础集：

```scheme
sqrt
floor
ceiling
truncate
round
```

三角函数可延后，不影响 MVP 验收。

#### Procedure

```scheme
procedure?
apply
```

`apply` 最后一个参数必须是 proper list。

#### I/O

第一版只需：

```scheme
display
write
newline
read-char
write-char
eof-object?
```

默认使用 stdin/stdout。

不实现显式 port 对象 API。

#### 错误

runtime 提供不可恢复错误：

```scheme
error
```

以及内部：

```text
type_error
arity_error
unbound_global_error
numeric_overflow_error
division_by_zero_error
index_error
```

错误格式必须包含：

```text
错误类别
procedure 名
简要信息
可用时包含源位置
```

程序以非零退出码终止。

### 13.2 必须尽量使用 Scheme 实现的标准库

#### `stdlib/base.scm`

```scheme
not
identity
const
boolean=?
list
list?
length
append
reverse
list-tail
list-ref
```

#### `stdlib/lists.scm`

```scheme
map
for-each
fold-left
fold-right
filter
find
member
memq
memv
assoc
assq
assv
remove
partition
```

#### `stdlib/numbers.scm`

```scheme
even?
odd?
max
min
gcd
lcm
```

#### `stdlib/strings.scm`

```scheme
string-append
substring
string-copy
string->list
list->string
```

#### `stdlib/vectors.scm`

```scheme
vector->list
list->vector
vector-fill!
vector-map
vector-for-each
```

#### `stdlib/algorithms.scm`

可用于演示但不自动导入：

```scheme
list-sort
merge-sort
quick-sort
binary-search
```

标准库源码必须经过与用户代码相同的前端和 MLIR pipeline 编译。

不得为方便而在 C++ runtime 重复实现大批高层 list 算法。

---

## 14. Quoted constant 与模块初始化

quoted pair、vector、string 和 symbol 可能需要 heap object。

第一版允许使用模块初始化函数构建这些常量：

```text
scheme_module_init(Runtime*)
```

要求：

1. 模块初始化只执行一次；
2. quoted mutable object 的共享语义必须一致；
3. 常量对象必须被 global root 持有；
4. symbol 必须经过 runtime interning；
5. 初始化顺序必须稳定；
6. AOT 与 JIT 行为一致。

---

## 15. JIT

### 15.1 实现方式

使用 LLVM ORC LLJIT。

JIT 流程：

```text
parse source
-> build MLIR
-> lower to LLVM dialect
-> translate to LLVM IR
-> add module to LLJIT
-> resolve runtime symbols
-> lookup module init / entry
-> execute
```

所有 JIT 可调用 runtime 函数必须通过显式 symbol registration 暴露。

不得依赖不稳定的全局进程 symbol 自动发现作为唯一机制。

一个 `schemec run` 进程：

1. 创建 Runtime；
2. 创建 LLJIT；
3. 注册 runtime symbols；
4. 添加标准库模块和用户模块；
5. 调用初始化；
6. 执行入口；
7. 销毁 JIT；
8. 销毁 Runtime。

第一版不实现模块卸载。

---

## 16. AOT

AOT 流程：

```text
source
-> MLIR
-> LLVM IR
-> target object
-> link with scheme runtime
-> executable
```

至少支持：

```bash
schemec compile input.scm -o program
```

可选支持：

```bash
schemec emit-object input.scm -o program.o
```

第一版允许通过 clang++ 驱动链接。

AOT executable 包含：

```text
用户程序机器码
标准库机器码
Scheme runtime
最小启动代码
```

不得包含：

```text
MLIR
ORC JIT
Scheme reader
Scheme parser
编译器 pass pipeline
```

---

## 17. CLI

工具名：

```text
schemec
```

最低子命令：

### JIT 执行

```bash
schemec run input.scm
```

### AOT 编译

```bash
schemec compile input.scm -o output
```

### 输出中间 IR

```bash
schemec emit-ast input.scm
schemec emit-mlir input.scm --stage=scheme
schemec emit-mlir input.scm --stage=cps
schemec emit-mlir input.scm --stage=llvm
schemec emit-llvm input.scm
schemec emit-object input.scm -o output.o
```

### 调试参数

```text
--verify-each
--dump-pipeline
--opt-level=0|1|2
--gc-stress
--no-stdlib
--print-after-all
--print-before-all
```

未知参数必须返回非零状态。

---

## 18. 默认优化 pipeline

### O0

```text
desugar
resolve
capture analysis
boxing
closure conversion
scheme-to-cps
minimal CPS canonicalization
direct-style recovery
GC rooting
runtime lowering
LLVM lowering
```

### O1

在 O0 基础上增加：

```text
canonicalize
cse
continuation beta reduction
continuation inlining
dead continuation elimination
self-tail-recursion-to-loop
basic closure allocation elimination
```

### O2

第一版可将 O2 暂时映射到 O1 加 LLVM 常规优化 pipeline。

不得在 O2 中引入未测试的激进 Scheme 语义优化。

---

## 19. 测试要求

所有功能必须先有测试或与实现同时提交测试。

### 19.1 Reader 单元测试

覆盖：

* token；
* comment；
* list；
* dotted list；
* vector；
* quote；
* string escape；
* character；
* integer；
* flonum；
* malformed datum；
* source location。

### 19.2 Frontend 测试

覆盖：

* lexical scope；
* shadowing；
* unbound variable；
* lambda；
* variadic lambda；
* internal define；
* `set!`；
* capture；
* mutable capture boxing；
* derived syntax expansion。

### 19.3 MLIR 测试

使用 lit + FileCheck。

必须测试：

* Scheme Core op printer/parser；
* verifier failures；
* AST -> Scheme Core；
* Scheme Core -> CPS；
* CPS beta reduction；
* continuation inlining；
* dead continuation elimination；
* direct-style recovery；
* tail-call lowering；
* Scheme -> LLVM；
* illegal dialect fully eliminated。

### 19.4 Runtime 测试

覆盖：

* value tag；
* fixnum encode/decode；
* overflow；
* pair；
* vector；
* string；
* symbol interning；
* closure；
* arity；
* variadic call；
* box；
* global cell；
* GC mark/sweep；
* root frame；
* GC stress；
* tail argument buffer；
* error paths。

### 19.5 集成算法测试

至少包括：

```text
factorial
fibonacci
gcd
prime test
sieve
quicksort
mergesort
binary search
list reverse
tree traversal
higher-order map/fold
closure counter
mutually recursive even?/odd?
```

每个程序必须：

1. JIT 执行通过；
2. AOT 执行通过；
3. stdout 一致；
4. exit code 一致。

### 19.6 Tail recursion 测试

至少：

```text
10,000,000 次 self tail recursion
1,000,000 次 mutual tail recursion
尾递归同时分配 pair 并触发 GC
```

不得发生 native stack overflow。

### 19.7 Differential test

可选但推荐：

对第一版已支持且语义确定的程序，与 Chez Scheme 或 Racket 对比输出。

不得使用依赖未指定求值顺序的程序作为严格 differential test。

---

## 20. 验收标准

第一版完成必须同时满足：

### 编译链

* 能从 Scheme source 生成 AST；
* 能生成 Scheme Core MLIR；
* 能生成 CPS MLIR；
* CPS IR 通过 verifier；
* 能恢复 direct style；
* 能 lower 到 LLVM dialect；
* 能输出 LLVM IR；
* 能 JIT 执行；
* 能 AOT 链接执行。

### 语言

* 支持确认的核心语法；
* 支持确认的派生语法；
* 支持闭包；
* 支持可变参数；
* 支持 captured mutation；
* 支持列表、vector、string、symbol；
* 支持 fixnum/flonum；
* 支持基本 I/O。

### Runtime

* GC stress 下测试通过；
* fixnum 溢出正确报错；
* arity 错误正确报错；
* 类型错误正确报错；
* proper tail recursion 测试通过。

### 工程质量

* Debug 和 Release 构建通过；
* 所有测试通过；
* ASan/UBSan 构建下无已知错误；
* MLIR verifier 覆盖核心 invariant；
* runtime C ABI 有独立文档；
* 非目标功能有清晰说明；
* 代码通过 clang-format；
* 不存在用于掩盖失败的空 catch、静默 fallback 或无说明的 stub。

---

## 21. 建议实施里程碑

### M0：工程骨架

交付：

* CMake；
* LLVM/MLIR external project 接入；
* `schemec` 空工具；
* lit/FileCheck；
* gtest；
* CI 基础；
* 文档目录。

验收：

```text
能构建
能运行一个空测试
能注册空 SchemeCore/CPS dialect
```

### M1：Reader 与 AST

交付：

* tokenizer；
* datum reader；
* AST；
* source manager；
* diagnostics；
* AST printer。

验收：

```text
所有 reader/frontend 解析测试通过
```

### M2：Scheme Core Dialect

交付：

* types；
* ops；
* parser/printer；
* verifier；
* AST -> Scheme Core；
* primitive declaration；
* top-level model。

验收：

```text
hello、条件、lambda、简单调用生成合法 Scheme Core MLIR
```

### M3：Runtime 基础

交付：

* value tags；
* object model；
* pair/vector/string/symbol/flonum/box/closure；
* global cell；
* error；
* basic I/O；
* runtime unit tests。

验收：

```text
runtime 独立测试通过
```

### M4：GC

交付：

* allocator；
* mark-sweep；
* shadow stack；
* root frame；
* stress mode；
* object tracing。

验收：

```text
GC stress unit tests 通过
无泄漏根导致的悬空对象
```

### M5：闭包与标准库 bootstrap

交付：

* lexical binding；
* capture analysis；
* mutable capture boxing；
* closure conversion；
* generic call ABI；
* variadic；
* base/list 标准库。

验收：

```text
closure-counter、map、fold、mutual recursion 通过
```

### M6：CPS

交付：

* CPS dialect；
* Scheme -> CPS；
* verifier；
* beta reduction；
* inlining；
* DCE；
* usage/escape analysis；
* direct-style recovery；
* tail-call 标注。

验收：

```text
FileCheck 覆盖 CPS 变换
输出 IR 不含非法 continuation path
```

### M7：LLVM Lowering 与 AOT

交付：

* runtime ABI lowering；
* GC root lowering；
* LLVM dialect；
* LLVM IR translation；
* object emission；
* executable link。

验收：

```text
AOT hello、factorial、quicksort 通过
```

### M8：ORC JIT

交付：

* LLJIT；
* runtime symbol registration；
* module init；
* JIT execution。

验收：

```text
JIT 与 AOT 集成测试结果一致
```

### M9：完整 MVP 稳定化

交付：

* 算法测试集；
* 10,000,000 次尾递归；
* GC stress；
* ASan/UBSan；
* 文档；
* known limitations。

验收：

```text
满足第 20 节全部条件
```

---

## 22. Claude Code 实施约束

Claude Code 在实现时必须遵守：

1. 按里程碑推进，不一次性生成全仓库；
2. 每次改动只覆盖一个明确功能块；
3. 每个新 op 必须包含 parser/printer/verifier 测试；
4. 每个 pass 必须包含正向和负向 FileCheck；
5. 每个 runtime object 必须包含 GC tracing 测试；
6. 不得用 C++ exception 实现 Scheme 控制流；
7. 不得用 native recursion 保证尾递归；
8. 不得依赖 LLVM“可能进行”的尾调用优化；
9. 不得把 LLVM C++ 类型放入 runtime C ABI；
10. 不得把完整编译器链接进 AOT executable；
11. 不得在第一版实现非目标功能；
12. 不得复制 value tag 和 runtime ABI 常量；
13. 遇到设计冲突时先更新文档和测试，再修改实现；
14. 所有 TODO 必须说明对应里程碑；
15. 不允许通过跳过 verifier 或关闭测试来绕过问题；
16. 保持 `--emit-mlir` 在每一阶段可用；
17. 所有 fatal error 必须提供上下文；
18. 默认开启编译警告，项目代码建议使用 `-Wall -Wextra -Wpedantic`；
19. CI 至少覆盖 Debug、Release、ASan/UBSan；
20. 每完成一个里程碑，生成：

    * 变更摘要；
    * 已完成测试；
    * 未完成事项；
    * 已知风险；
    * 下一里程碑建议。

---

## 23. 第一条 Claude Code 执行指令

```text
请严格按照《R6RS 风格 Scheme 编译器第一版需求文档》实施项目。

当前只执行 M0：工程骨架。

要求：
1. 先检查当前仓库状态，不覆盖已有有效文件。
2. 建立 LLVM/MLIR external project 风格的 CMake 工程。
3. 创建 SchemeCore 与 CPS 两个空方言，并使用 TableGen/ODS 注册。
4. 创建 schemec 命令行工具，能够初始化 MLIRContext、注册方言并正常退出。
5. 建立 lit/FileCheck 与 gtest 测试框架。
6. 添加最小 dialect registration 测试。
7. 添加 docs 目录和各文档占位文件，但不要提前实现 M1 之后功能。
8. 构建并运行全部测试。
9. 输出：
   - 新增/修改文件列表；
   - 构建命令；
   - 测试结果；
   - 当前架构说明；
   - 下一阶段 M1 的具体计划。

不得实现 Reader、Runtime、GC、JIT 或 LLVM lowering。
不得跳过测试。
遇到 LLVM/MLIR 版本 API 差异时，优先采用当前安装版本公开接口，并将差异记录到 docs/toolchain.md。
```

---

## 24. 后续版本预留点

### 用户可见 continuation

未来新增：

```text
cps.reify
cps.invoke_reified
multi-shot continuation object
dynamic context
wind frame
```

### 完整数值塔

未来新增：

```text
bignum
rational
complex
exact/inexact coercion
generic arithmetic specialization
```

### 宏和 library phase

未来新增：

```text
syntax object
scope set
syntax-rules
syntax-case
phase-aware environment
library visit/invoke
```

### AOT 附带 JIT

未来可在独立 runtime-jit 组件中加入：

```text
LLVM bitcode loader
ORC LLJIT
stable global cell ABI
dynamic module registration
```

这些预留不得增加第一版 runtime 和 AOT executable 的不必要依赖。

---

## 25. 最终原则

第一版优先级顺序：

```text
语义正确性
> 可验证的 IR
> GC 与尾递归正确性
> AOT/JIT 一致性
> 工程可维护性
> 性能
> R6RS 覆盖率
```

任何优化都必须在不破坏以下 invariant 的前提下实施：

```text
Scheme 动态类型语义
词法作用域
captured mutation
proper tail recursion
GC root 完整性
AOT/JIT runtime ABI 一致
CPS verifier invariant
```

第一版成功的标志不是“支持最多语法”，而是形成一条结构清晰、可以继续扩展到完整 R6RS 的 MLIR-first 编译器基础设施。
