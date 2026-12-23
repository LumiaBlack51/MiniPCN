# MiniPCN 编译原理练习

语言行为以 [MiniPCN Language Specification](MiniPCN_Language_Specification.md) 为准。框架提供数据结构、游标、诊断、命令行和测试。三个编译阶段的核心函数初始都返回 `STATUS_NOT_IMPLEMENTED`。自动机和文法两份笔记由你填写。

## 从第一个函数开始

读规范第 1 节，在 [docs/automata.md](docs/automata.md) 记录自己的设计。第一段代码可以从 [scanner/scanner.c](scanner/scanner.c) 的 `scanner_keyword` 开始。先看 [scanner/scanner.h](scanner/scanner.h) 的契约和 [common/token.h](common/token.h) 的类型。下面三个用例直接调用该函数，不依赖 `scanner_run`。

在项目根目录运行以下命令。需要 C11 编译器、CMake 和配套 CTest。以下命令使用支持 `--test-dir` 的 CTest 3.20 及以上版本。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build -L infra --output-on-failure
ctest --test-dir build -R '^exercise[.]scanner[.]keyword_(exact|prefix|case)$' -V
```

改完代码后重新执行构建和需要的测试。使用旧版 CTest 时可先进入 `build`，再省去 `--test-dir build`。在 CLion 直接打开本目录，加载根目录的 CMakeLists.txt。调试 CLI 时选择 `minipcn`，工作目录设为项目根目录，参数填 `scan examples/minimal.pcn`。调试单项测试时可选择 `test_exercise_scanner`，参数填 `keyword_exact`。

## 目录与练习入口

| 文件或目录 | 已提供 | 留给你的部分 |
| --- | --- | --- |
| `common/` | 链表、内存、文件、诊断、Token、类型和树节点 | 可直接调用 |
| `scanner/` | `cursor.c` 的字节游标与位置维护 | `scanner.c` 的 `scanner_keyword`、各识别函数、`scanner_run` |
| `parser/` | `parser.c` 解析声明，`expression.c` 和 `statement.c` 解析表达式和语句，`ast.c` 将 CST 转成 AST | `exercises.c` 中的 `CALLINDEX`、`Index`、`RestTerm`、`AssignTail` 和 `BlockBody` |
| `analyzer/` | `scope.c` 的数据容器和打印，`state.c` 的状态和诊断 | `analyzer.c` 的 `analyzer_hash`、插入、查找、作用域操作、建表、各项检查和 `analyzer_run` |
| `docs/` | `dfa/`、`grammar.md`、`ll1/ll1.xlsx` | 补齐五条练习规则的 FIRST、FOLLOW 和 LL(1) 表中标黄的行 |
| `examples/` | 最小程序、规范第 6 节示例和三个阶段的错误样例 | 可添加自己的源文件 |
| `tests/` | 夹具、比较工具、独立阶段测试和集成测试 | 可扩展用例 |
| `main.c`、`pipeline.c` | 命令行、阶段调用、结果展示和资源释放 | 可直接调用 |

写 Parser 前，先在 [docs/grammar.md](docs/grammar.md) 完成自己的 CFG，再据此决定其余函数如何拆分。可以独立练习任一阶段。Parser 测试手写 Token 列表，Analyzer 测试手写树和符号数据。只有 `pipeline` 测试需要运行多个阶段。

## 如何读测试结果

```sh
ctest --test-dir build -N
ctest --test-dir build -L exercise --output-on-failure
ctest --test-dir build -L scanner --output-on-failure
ctest --test-dir build -L exercise -L parser --output-on-failure
ctest --test-dir build -L exercise -L analyzer --output-on-failure
ctest --test-dir build -L pipeline --output-on-failure
ctest --test-dir build -R '^exercise[.]analyzer[.]collision$' -V
```

- `infra` 检查基础设施，初始应全部通过。单个阶段标签同时包含该阶段的基础设施和练习。两个 `-L` 取交集。
- `exercise` 遇到明确的未实现状态会打印 `PENDING: NOT_IMPLEMENTED` 并返回 77，由 CTest 显示为 `Skipped`。CTest 即使全部跳过也可能显示 `100% tests passed`，请查看逐项状态和末尾的跳过清单。用 `-V` 可看到具体输出。
- 只有 `STATUS_OK` 才可使用阶段结果。错误用例要求 `STATUS_ERROR`、相应的错误类别、非空消息和有效位置。断言失败在 Release 构建中也会使测试失败。
- 在对应的 `tests/infra_*.c` 或 `tests/exercise_*.c` 的 `cases` 数组中新增用例。每个 `CASE(名称, ...)` 独占一行开头，名称使用小写英文、数字和下划线。重新构建时 CMake 会更新测试列表。期望值应手工提供。

## CLI

```sh
./build/minipcn scan examples/minimal.pcn
./build/minipcn parse examples/matrix.pcn
./build/minipcn analyze examples/matrix.pcn
./build/minipcn analyze examples/semantic_error.pcn
```

各命令都从源文件开始执行，在第一个未完成或出错的阶段停止。初始都会提示 `scanner: NOT_IMPLEMENTED`。实现后，`scan` 输出 Token 列表，`parse` 输出树，`analyze` 输出带类型的树和作用域树。退出码 0 表示成功，1 表示文件、阶段或接口错误，2 表示参数错误，3 表示尚未实现。

## 接口与所有权

- 位置从 1 行 1 列开始。游标按字节前进，制表符占一列，LF 完成换行，因此 CRLF 只换一次行。字符游标用 C 的 `EOF` 表示越界。Token 列表末尾必须有一个显式 `TOK_EOF`，测试约定它的原文为空字符串，位置为输入末尾。Token 游标停在此处。
- `Location.file` 和源缓冲区由调用方保活。Scanner 拥有 Token 列表，Parser 借用该列表并拥有 AST 根 `root`。AST 节点复制文本，CST 叶子借用 Token。单独调用解析函数成功时，调用者接收子树所有权。挂接后由父节点负责释放。
- 练习函数使用 `parser/rules.h` 中的 CST 接口。进入时游标指向当前规则的第一个 token，成功时停在下一枚未消费的 token。用 `parse_child` 挂非终结符，用 `cst_expect` 挂终结符。空产生式返回没有孩子的规则节点。独立测试 `parse_expression` 时，输入以 `TOK_EOF` 结束。
- 测试使用有序子节点。节点的 `text` 存名字、运算符、字面量原文或空串，`type` 存声明或推断类型。数组维度保存在 `TypeInfo` 中。手工夹具的数据形式见 `tests/exercise_parser.c` 和 `tests/exercise_analyzer.c`。每个节点和符号独立拥有自己的类型对象。
- Analyzer 借用语法树并拥有 `global`。作用域的 `children` 和 `symbols` 分别拥有子作用域和符号。空槽数组 `slots` 可供练习使用，冲突处理由你设计。若槽位拥有额外分配的数据，可提供 `destroy_slot` 释放它，避免重复释放符号。容量参数为初始容量，碰撞测试从 1 开始。
- 节点上的 `symbol`、`scope` 是借用指针，应在销毁 Analyzer 前查看。独立练习时调用相应的 `*_destroy`，使用完整流程时统一调用 `pipeline_destroy`。诊断保留首个错误。各函数具体前置条件和所有权见同名头文件。
