# Codex 提示词：搭建 MiniPCN 编译器练习工程

请在当前目录搭建一个能够直接由 CLion 打开的 C 语言 MiniPCN 编译器练习项目。以我提供的 `MiniPCN_Language_Specification.md` 为唯一语言规范。本项目是编译原理期末复习练习，**不是让你完成编译器**。你负责工程框架、基础设施、接口和测试，我负责所有核心算法。

## 1. 工程与代码风格

- 使用 C11 和 CMake，按 common、scanner、parser、analyzer、tests、docs 等模块拆分；支持 CTest 和独立阶段测试。
- 采用我偏好的 C 风格：BSD/Allman 大括号、snake_case 函数命名、合理换行；使用清晰的 typedef 和独立的枚举（例如 TokenType、NodeKind、ValueType，禁止共享枚举后通过数字偏移转换）。
- 每个对外类型、函数都提供简明英文注释，说明用途、参数、返回值、所有权以及必要的前置/后置条件。简单模块不用过度面向对象化；适当用 opaque struct 隐藏容器内部实现。
- 不引入外部依赖，不实现解释器或 Code Generator。不要修改当前目录已有的无关文件。

## 2. 你可以完整实现的基础工具

- 通用 Linked List、节点和迭代接口；必要的字符串复制、内存管理、文件读取及诊断工具。
- Token、TreeNode、TypeInfo、Symbol、Scope 等基础类型及其创建、销毁、引用信息存储、树节点挂接和打印接口。Token List、Tree、Scope Tree 的打印应可用于检查考试题中的中间结果。
- ScannerState 和 ParserState 的初始化、当前位置、EOF 判断、字符/Token 的 peek、peek_next、advance、check、match、expect 等辅助操作（按相应阶段合理划分）；字符游标负责维护行列位置。
- AnalyzerState 的初始化/销毁、诊断、纯数据操作；可以提供单个作用域/符号的构造和容器接口，但不要代写作用域管理、哈希、符号查找或遍历策略。
- 测试夹具构造工具、输入样例、结果比较工具和简单 CLI。CLI 在遇到未实现阶段时应清楚提示 NOT_IMPLEMENTED，不得假装编译成功。

## 3. 必须留给我的内容（严格禁止代写）

- 任何完整正则表达式、DFA/NFA、状态转换表、JFLAP/DOT 图、CFG、FIRST/FOLLOW 集及 LL(1) 表。创建空白的 `docs/automata.md`、`docs/grammar.md` 待我填写。
- Scanner：Token 分类、关键字判断、标识符/数字/字符/字符串识别、注释与空白处理的扫描策略、运算符最长匹配，以及主 Scanner 调度。
- Parser：文法设计、产生式选择、递归下降、运算符优先级及结合性、Parse Tree 构建过程（基础节点挂接工具由你提供）。
- Analyzer：哈希函数、冲突处理、符号插入/查找、跨作用域查找、作用域打开/关闭、前序建表、声明与引用解析、后序类型检查、函数与数组语义检查及 break/return 检查。

上述部分只提供函数原型、可编译的 TODO 空实现和简短接口契约。不可在注释、伪代码、测试辅助或隐藏 reference implementation 中泄露答案。占位实现必须返回明确的未实现状态，不得被当成有效结果；不要为了让测试通过而写核心逻辑。

Scanner 可预建各类 token 的识别函数头。Parser 第一阶段只预建模块入口和少量公共层次的占位（如 program、declaration、statement、expression），不要替我决定完整的 non-terminal 拆分及优先级层次；待我独立完成 CFG 后，再根据我提供的 CFG 补齐其余函数声明和空实现，不得修改或解答我的 CFG。Analyzer 可预建模块入口及哈希、作用域、查找、遍历与检查等基本函数头，不填流程。

## 4. 测试与练习体验

为 Scanner、Parser、Analyzer 分别提供独立测试：Scanner 使用源文本；Parser 支持手工构造 Token List；Analyzer 支持手工构造树和符号相关数据，使前一阶段尚未完成也可以练习后一阶段。

结合规范编写正常和错误用例，覆盖边界条件、负分数、转义与注释、最长匹配、函数与数组、表达式结合性、嵌套作用域与 shadowing、哈希冲突、声明顺序、参数类型错误、break/return 等。测试可以明确期望结果，但不要给出实现代码或完整文法。

分离基础设施测试与核心练习测试（例如 CTest labels infra/exercise，并支持按 scanner/parser/analyzer 筛选）。基础设施应该通过测试；练习用例在 TODO 尚未完成时可以标为 pending/未通过，不能偷换断言或静默通过。提供 README，说明构建、运行、按阶段测试的命令以及 TODO 文件位置。测试代码不要依赖尚未实现的算法去生成期望结果。

## 5. 交付检查

先读取语言规范，再搭建工程。完成后实际运行 CMake 配置与编译，执行基础设施测试，检查核心算法仍全部是 TODO。报告基础设施测试结果、练习测试当前状态、目录结构，以及我应该从哪些文件和函数开始写。不要替我完成任何 DFA、CFG、Scanner、Parser 或 Analyzer 的核心练习。
