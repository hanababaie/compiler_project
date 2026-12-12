## NULLABLE

`Program`, `ArrOpt`, `InitOpt`, `ExprTail`, `ParamsOpt`, `ParamTail`, `StmtList`, `AssignOpt`, `ElseOpt`, `ForInit`, `ForInitOpt`, `ForPost`, `LvIdx`, `ExprOpt`, `OrP`, `AndP`, `EqP`, `RelP`, `AddP`, `MulP`, `PostP`, `PrimTail`, `ArgsOpt`, `ArgTail`

## FIRST

| Non-terminal | FIRST |
|---|---|
| `Program` | `bool`, `final`, `int`, `void`, ε |
| `TopDecl` | `bool`, `final`, `int`, `void` |
| `TopRest` | `(`, `;`, `=`, `[` |
| `VarRest` | `;`, `=`, `[` |
| `ArrOpt` | `[`, ε |
| `InitOpt` | `=`, ε |
| `Initializer` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true`, `{` |
| `ExprTail` | `,`, ε |
| `Type` | `bool`, `int`, `void` |
| `ParamsOpt` | `bool`, `int`, `void`, ε |
| `ParamTail` | `,`, ε |
| `Param` | `bool`, `int`, `void` |
| `Block` | `{` |
| `StmtList` | `(`, `-`, `bool`, `break`, `continue`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, ε |
| `Stmt` | `(`, `-`, `bool`, `break`, `continue`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{` |
| `VarDecl` | `bool`, `int`, `void` |
| `ConstDecl` | `final` |
| `SimpleStmt` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `AssignOpt` | `=`, ε |
| `IfStmt` | `if` |
| `ElseOpt` | `else`, ε |
| `WhileStmt` | `while` |
| `ForStmt` | `for` |
| `ForInit` | `bool`, `id`, `int`, `void`, ε |
| `ForInitOpt` | `=`, ε |
| `ForPost` | `id`, ε |
| `LvIdx` | `[`, ε |
| `PostAct` | `++`, `--`, `=` |
| `ExprOpt` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true`, ε |
| `ReturnStmt` | `return` |
| `PrintStmt` | `print` |
| `BreakStmt` | `break` |
| `ContinueStmt` | `continue` |
| `Expr` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `Or` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `OrP` | `or`, ε |
| `And` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `AndP` | `and`, ε |
| `Eq` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `EqP` | `!=`, `==`, ε |
| `EqOp` | `!=`, `==` |
| `Rel` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `RelP` | `<`, `<=`, `>`, `>=`, ε |
| `RelOp` | `<`, `<=`, `>`, `>=` |
| `Add` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `AddP` | `+`, `-`, ε |
| `AddOp` | `+`, `-` |
| `Mul` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `MulP` | `%`, `*`, `/`, ε |
| `MulOp` | `%`, `*`, `/` |
| `Un` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `Post` | `(`, `false`, `id`, `intlit`, `true` |
| `PostP` | `++`, `--`, ε |
| `Primary` | `(`, `false`, `id`, `intlit`, `true` |
| `PrimTail` | `(`, `[`, ε |
| `ArgsOpt` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true`, ε |
| `ArgTail` | `,`, ε |

## FOLLOW

| Non-terminal | FOLLOW |
|---|---|
| `Program` | `$` |
| `TopDecl` | `$`, `bool`, `final`, `int`, `void` |
| `TopRest` | `$`, `bool`, `final`, `int`, `void` |
| `VarRest` | `$`, `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `ArrOpt` | `;`, `=` |
| `InitOpt` | `;` |
| `Initializer` | `;` |
| `ExprTail` | `}` |
| `Type` | `id` |
| `ParamsOpt` | `)` |
| `ParamTail` | `)` |
| `Param` | `)`, `,` |
| `Block` | `$`, `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `StmtList` | `}` |
| `Stmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `VarDecl` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `ConstDecl` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `SimpleStmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `AssignOpt` | `;` |
| `IfStmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `ElseOpt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `WhileStmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `ForStmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `ForInit` | `;` |
| `ForInitOpt` | `;` |
| `ForPost` | `)` |
| `LvIdx` | `++`, `--`, `=` |
| `PostAct` | `)` |
| `ExprOpt` | `;` |
| `ReturnStmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `PrintStmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `BreakStmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `ContinueStmt` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `Expr` | `)`, `,`, `;`, `=`, `]`, `}` |
| `Or` | `)`, `,`, `;`, `=`, `]`, `}` |
| `OrP` | `)`, `,`, `;`, `=`, `]`, `}` |
| `And` | `)`, `,`, `;`, `=`, `]`, `or`, `}` |
| `AndP` | `)`, `,`, `;`, `=`, `]`, `or`, `}` |
| `Eq` | `)`, `,`, `;`, `=`, `]`, `and`, `or`, `}` |
| `EqP` | `)`, `,`, `;`, `=`, `]`, `and`, `or`, `}` |
| `EqOp` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `Rel` | `!=`, `)`, `,`, `;`, `=`, `==`, `]`, `and`, `or`, `}` |
| `RelP` | `!=`, `)`, `,`, `;`, `=`, `==`, `]`, `and`, `or`, `}` |
| `RelOp` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `Add` | `!=`, `)`, `,`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `AddP` | `!=`, `)`, `,`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `AddOp` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `Mul` | `!=`, `)`, `+`, `,`, `-`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `MulP` | `!=`, `)`, `+`, `,`, `-`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `MulOp` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `Un` | `!=`, `%`, `)`, `*`, `+`, `,`, `-`, `/`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `Post` | `!=`, `%`, `)`, `*`, `+`, `,`, `-`, `/`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `PostP` | `!=`, `%`, `)`, `*`, `+`, `,`, `-`, `/`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `Primary` | `!=`, `%`, `)`, `*`, `+`, `++`, `,`, `-`, `--`, `/`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `PrimTail` | `!=`, `%`, `)`, `*`, `+`, `++`, `,`, `-`, `--`, `/`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `ArgsOpt` | `)` |
| `ArgTail` | `)` |

## LL(1) parse table (predict sets)

Each row is one production `A → α` and the lookahead tokens for which the parser selects it (SELECT set = FIRST(α), plus FOLLOW(A) if α is nullable).

| Production | Select (lookahead) tokens |
|---|---|
| `Program → TopDecl Program` | `bool`, `final`, `int`, `void` |
| `Program → ε` | `$` |
| `TopDecl → final Type id = Expr ;` | `final` |
| `TopDecl → Type id TopRest` | `bool`, `int`, `void` |
| `TopRest → ( ParamsOpt ) Block` | `(` |
| `TopRest → VarRest` | `;`, `=`, `[` |
| `VarRest → ArrOpt InitOpt ;` | `;`, `=`, `[` |
| `ArrOpt → [ intlit ]` | `[` |
| `ArrOpt → ε` | `;`, `=` |
| `InitOpt → = Initializer` | `=` |
| `InitOpt → ε` | `;` |
| `Initializer → Expr` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `Initializer → { Expr ExprTail }` | `{` |
| `ExprTail → , Expr ExprTail` | `,` |
| `ExprTail → ε` | `}` |
| `Type → int` | `int` |
| `Type → bool` | `bool` |
| `Type → void` | `void` |
| `ParamsOpt → Param ParamTail` | `bool`, `int`, `void` |
| `ParamsOpt → ε` | `)` |
| `ParamTail → , Param ParamTail` | `,` |
| `ParamTail → ε` | `)` |
| `Param → Type id` | `bool`, `int`, `void` |
| `Block → { StmtList }` | `{` |
| `StmtList → Stmt StmtList` | `(`, `-`, `bool`, `break`, `continue`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{` |
| `StmtList → ε` | `}` |
| `Stmt → VarDecl` | `bool`, `int`, `void` |
| `Stmt → ConstDecl` | `final` |
| `Stmt → IfStmt` | `if` |
| `Stmt → WhileStmt` | `while` |
| `Stmt → ForStmt` | `for` |
| `Stmt → ReturnStmt` | `return` |
| `Stmt → PrintStmt` | `print` |
| `Stmt → BreakStmt` | `break` |
| `Stmt → ContinueStmt` | `continue` |
| `Stmt → Block` | `{` |
| `Stmt → SimpleStmt` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `VarDecl → Type id VarRest` | `bool`, `int`, `void` |
| `ConstDecl → final Type id = Expr ;` | `final` |
| `SimpleStmt → Expr AssignOpt ;` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `AssignOpt → = Expr` | `=` |
| `AssignOpt → ε` | `;` |
| `IfStmt → if ( Expr ) Stmt ElseOpt` | `if` |
| `ElseOpt → else Stmt` | `else` |
| `ElseOpt → ε` | `(`, `-`, `bool`, `break`, `continue`, `else`, `false`, `final`, `for`, `id`, `if`, `int`, `intlit`, `not`, `print`, `return`, `true`, `void`, `while`, `{`, `}` |
| `WhileStmt → while ( Expr ) Stmt` | `while` |
| `ForStmt → for ( ForInit ; ExprOpt ; ForPost ) Stmt` | `for` |
| `ForInit → Type id ArrOpt ForInitOpt` | `bool`, `int`, `void` |
| `ForInit → id LvIdx = Expr` | `id` |
| `ForInit → ε` | `;` |
| `ForInitOpt → = Initializer` | `=` |
| `ForInitOpt → ε` | `;` |
| `ForPost → id LvIdx PostAct` | `id` |
| `ForPost → ε` | `)` |
| `LvIdx → [ Expr ]` | `[` |
| `LvIdx → ε` | `++`, `--`, `=` |
| `PostAct → ++` | `++` |
| `PostAct → --` | `--` |
| `PostAct → = Expr` | `=` |
| `ExprOpt → Expr` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `ExprOpt → ε` | `;` |
| `ReturnStmt → return ExprOpt ;` | `return` |
| `PrintStmt → print Expr ;` | `print` |
| `BreakStmt → break ;` | `break` |
| `ContinueStmt → continue ;` | `continue` |
| `Expr → Or` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `Or → And OrP` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `OrP → or And OrP` | `or` |
| `OrP → ε` | `)`, `,`, `;`, `=`, `]`, `}` |
| `And → Eq AndP` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `AndP → and Eq AndP` | `and` |
| `AndP → ε` | `)`, `,`, `;`, `=`, `]`, `or`, `}` |
| `Eq → Rel EqP` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `EqP → EqOp Rel EqP` | `!=`, `==` |
| `EqP → ε` | `)`, `,`, `;`, `=`, `]`, `and`, `or`, `}` |
| `EqOp → ==` | `==` |
| `EqOp → !=` | `!=` |
| `Rel → Add RelP` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `RelP → RelOp Add RelP` | `<`, `<=`, `>`, `>=` |
| `RelP → ε` | `!=`, `)`, `,`, `;`, `=`, `==`, `]`, `and`, `or`, `}` |
| `RelOp → <` | `<` |
| `RelOp → >` | `>` |
| `RelOp → <=` | `<=` |
| `RelOp → >=` | `>=` |
| `Add → Mul AddP` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `AddP → AddOp Mul AddP` | `+`, `-` |
| `AddP → ε` | `!=`, `)`, `,`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `AddOp → +` | `+` |
| `AddOp → -` | `-` |
| `Mul → Un MulP` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `MulP → MulOp Un MulP` | `%`, `*`, `/` |
| `MulP → ε` | `!=`, `)`, `+`, `,`, `-`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `MulOp → *` | `*` |
| `MulOp → /` | `/` |
| `MulOp → %` | `%` |
| `Un → not Un` | `not` |
| `Un → - Un` | `-` |
| `Un → Post` | `(`, `false`, `id`, `intlit`, `true` |
| `Post → Primary PostP` | `(`, `false`, `id`, `intlit`, `true` |
| `PostP → ++ PostP` | `++` |
| `PostP → -- PostP` | `--` |
| `PostP → ε` | `!=`, `%`, `)`, `*`, `+`, `,`, `-`, `/`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `Primary → intlit` | `intlit` |
| `Primary → true` | `true` |
| `Primary → false` | `false` |
| `Primary → id PrimTail` | `id` |
| `Primary → ( Expr )` | `(` |
| `PrimTail → ( ArgsOpt )` | `(` |
| `PrimTail → [ Expr ]` | `[` |
| `PrimTail → ε` | `!=`, `%`, `)`, `*`, `+`, `++`, `,`, `-`, `--`, `/`, `;`, `<`, `<=`, `=`, `==`, `>`, `>=`, `]`, `and`, `or`, `}` |
| `ArgsOpt → Expr ArgTail` | `(`, `-`, `false`, `id`, `intlit`, `not`, `true` |
| `ArgsOpt → ε` | `)` |
| `ArgTail → , Expr ArgTail` | `,` |
| `ArgTail → ε` | `)` |

## Conflicts

- `[ElseOpt, else]` : `ElseOpt → else Stmt`; `ElseOpt → eps`
