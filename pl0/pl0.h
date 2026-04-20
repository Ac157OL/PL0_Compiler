#include <stdio.h>

#define NRW        28     // number of reserved words
#define TXMAX      500    // length of identifier table
#define MAXNUMLEN  14     // maximum number of digits in numbers
#define NSYM       13     // maximum number of symbols in array ssym and csym
#define MAXIDLEN   10     // length of identifiers

#define MAXADDRESS 32767  // maximum address
#define MAXLEVEL   32     // maximum depth of nesting block
#define CXMAX      500    // size of code array

#define MAXSYM     30     // maximum number of symbols  

#define STACKSIZE  1000   // maximum storage

enum symtype
{
    SYM_NULL,            // 0
    SYM_IDENTIFIER,      // 1
    SYM_NUMBER,          // 2
    SYM_PLUS,            // 3  +
    SYM_MINUS,           // 4  -
    SYM_TIMES,           // 5  *
    SYM_SLASH,           // 6  /
    SYM_ODD,             // 7  odd
    SYM_EQU,             // 8  =
    SYM_NEQ,             // 9  <>
    SYM_LES,             // 10 < 
    SYM_LEQ,             // 11 <=
    SYM_GTR,             // 12 >
    SYM_GEQ,             // 13 >=
    SYM_LPAREN,          // 14 (
    SYM_RPAREN,          // 15 )
    SYM_COMMA,           // 16 ,
    SYM_SEMICOLON,       // 17 ;
    SYM_PERIOD,          // 18 .
    SYM_BECOMES,         // 19 :=
    SYM_BEGIN,           // 20 begin
    SYM_END,             // 21 end
    SYM_IF,              // 22 if
    SYM_THEN,            // 23 then
    SYM_WHILE,           // 24 while
    SYM_DO,              // 25 do
    SYM_CALL,            // 26 call
    SYM_CONST,           // 27 const
    SYM_VAR,             // 28 var
    SYM_PROCEDURE,       // 29 procedure
    SYM_ELSE,            // 30 else
    SYM_REPEAT,          // 31 repeat
    SYM_UNTIL,           // 32 until
    SYM_FOR,             // 33 for
    SYM_TO,              // 34 to
    SYM_BREAK,           // 35 break
    SYM_EXIT,            // 36 exit
    SYM_BOOLEAN,         // 37 boolean
    SYM_TRUE,            // 38 true
    SYM_FALSE,           // 39 false
    SYM_AND,             // 40 and
    SYM_OR,              // 41 or
    SYM_NOT,             // 42 not
    SYM_ARRAY,           // 43 array
    SYM_OF,              // 44 of
    SYM_RECORD,          // 45 record
    SYM_LBRACKET,        // 46 [
    SYM_RBRACKET,        // 47 ]
    SYM_DOTDOT,          // 48 ..
    SYM_FUNCTION,        // 49 function
    SYM_COLON            // 50 :
};

enum idtype
{
    ID_CONSTANT,
    ID_VARIABLE, 
    ID_PROCEDURE,
    ID_FUNCTION,    // 新增: 有返回值的函数
    ID_REF_VARIABLE // 新增: 引用变量(Value-Result/Reference)
};

// 新增: 数据类型枚举
enum datatype
{
    TYPE_INTEGER,  // 整型
    TYPE_REAL,     // 实型
    TYPE_BOOLEAN,  // 布尔型
    TYPE_ARRAY,    // 数组类型
    TYPE_RECORD    // 记录类型
};

enum opcode
{
    LIT,     // 0: 加载常量到栈顶
    OPR,     // 1: 执行运算
    LOD,     // 2: 加载变量到栈顶
    STO,     // 3: 存储栈顶到变量
    CAL,     // 4: 调用过程
    INT,     // 5: 分配存储空间
    JMP,     // 6: 无条件跳转
    JPC,     // 7: 条件跳转(旧版,兼容)
    LDI,     // 8: 间接加载(Load Indirect)
    STI,     // 9: 间接存储(Store Indirect)
    LODARR,  // 10: 数组加载
    STOARR,  // 11: 数组存储
    JPF,     // 12: False时跳转(Jump if False)
    LDA      // 13: 加载地址(Load Address)
};

enum oprcode
{
    OPR_RET,  // 0: 返回
    OPR_NEG,  // 1: 取负
    OPR_ADD,  // 2: 加法
    OPR_MIN,  // 3: 减法
    OPR_MUL,  // 4: 乘法
    OPR_DIV,  // 5: 除法
    OPR_ODD,  // 6: 奇数判断
    OPR_EQU,  // 7: 等于 =
    OPR_NEQ,  // 8: 不等于 <>
    OPR_LES,  // 9: 小于 <
    OPR_LEQ,  // 10: 小于等于 <=
    OPR_GTR,  // 11: 大于 >
    OPR_GEQ,  // 12: 大于等于 >=
    OPR_AND,  // 13: 逻辑与（AND）
    OPR_OR,   // 14: 逻辑或（OR）
    OPR_NOT   // 15: 逻辑非（NOT）
};


// 数组维度信息结构
typedef struct arrayinfo
{
    int dimensions;        // 维数
    int lower[10];        // 各维下界
    int upper[10];        // 各维上界
    int elementSize;      // 元素大小
} arrayinfo;

// 记录域信息结构
typedef struct fieldinfo
{
    char name[MAXIDLEN + 1];  // 域名
    int type;                  // 域类型
    int offset;                // 域偏移量
    struct fieldinfo* next;    // 下一个域
} fieldinfo;

// 参数信息结构
typedef struct paraminfo
{
    char name[MAXIDLEN + 1];  // 参数名
    int type;                  // 参数类型
    int passMode;              // 传递模式: 0=值传递, 1=引用传递
    struct paraminfo* next;    // 下一个参数
} paraminfo;

typedef struct
{
    int f; // function code
    int l; // level
    int a; // displacement address
} instruction;

//////////////////////////////////////////////////////////////////////
char* err_msg[] =
{
/*  0 */    "",
/*  1 */    "Found ':=' when expecting '='.",
/*  2 */    "There must be a number to follow '='.",
/*  3 */    "There must be an '=' to follow the identifier.",
/*  4 */    "There must be an identifier to follow 'const', 'var', or 'procedure'.",
/*  5 */    "Missing ',' or ';'.",
/*  6 */    "Incorrect procedure name.",
/*  7 */    "Statement expected.",
/*  8 */    "Follow the statement is an incorrect symbol.",
/*  9 */    "'.' expected.",
/* 10 */    "';' expected.",
/* 11 */    "Undeclared identifier.",
/* 12 */    "Illegal assignment.",
/* 13 */    "':=' expected.",
/* 14 */    "There must be an identifier to follow the 'call'.",
/* 15 */    "A constant or variable can not be called.",
/* 16 */    "'then' expected.",
/* 17 */    "';' or 'end' expected.",
/* 18 */    "'do' expected.",
/* 19 */    "Incorrect symbol.",
/* 20 */    "Relative operators expected.",
/* 21 */    "Procedure identifier can not be in an expression.",
/* 22 */    "Missing ')'.",
/* 23 */    "The symbol can not be followed by a factor.",
/* 24 */    "The symbol can not be as the beginning of an expression.",
/* 25 */    "The number is too great.",
/* 26 */    "Redeclared identifier.",		
/* 27 */    "",
/* 28 */    "",
/* 29 */    "",
/* 30 */    "",
/* 31 */    "",
/* 32 */    "There are too many levels."
};

//////////////////////////////////////////////////////////////////////
char ch;         // last character read
int  sym;        // last symbol read
char id[MAXIDLEN + 1]; // last identifier read
int  num;        // last number read
int  cc;         // character count
int  ll;         // line length
int  kk;
int  err;
int  cx;         // index of current instruction to be generated.
int  level = 0;
int  tx = 0;

// 循环控制栈，用于break和exit
#define MAX_LOOP_DEPTH 32
int  loopStack[MAX_LOOP_DEPTH];  // 存储循环出口地址
int  loopTop = -1;                // 循环栈顶指针
int  exit_list_head = 0;          // exit语句的回填链表头

char line[200];

instruction code[CXMAX];

char* word[NRW + 1] =
{
    "", /* place holder */
    "and", "array", "begin", "boolean", "break",
    "call", "const", "do", "else", "end",
    "exit", "false", "for", "function", "if",
    "not", "odd", "of", "or", "procedure",
    "record", "repeat", "then", "to", "true",
    "until", "var", "while"
};

int wsym[NRW + 1] =
{
    SYM_NULL, SYM_AND, SYM_ARRAY, SYM_BEGIN, SYM_BOOLEAN, SYM_BREAK,
    SYM_CALL, SYM_CONST, SYM_DO, SYM_ELSE, SYM_END,
    SYM_EXIT, SYM_FALSE, SYM_FOR, SYM_FUNCTION, SYM_IF,
    SYM_NOT, SYM_ODD, SYM_OF, SYM_OR, SYM_PROCEDURE,
    SYM_RECORD, SYM_REPEAT, SYM_THEN, SYM_TO, SYM_TRUE,
    SYM_UNTIL, SYM_VAR, SYM_WHILE
};

int ssym[NSYM + 1] =
{
    SYM_NULL, SYM_PLUS, SYM_MINUS, SYM_TIMES, SYM_SLASH,
    SYM_LPAREN, SYM_RPAREN, SYM_EQU, SYM_COMMA, SYM_PERIOD,
    SYM_SEMICOLON, SYM_LBRACKET, SYM_RBRACKET, SYM_DOTDOT
};

char csym[NSYM + 1] =
{
    ' ', '+', '-', '*', '/', '(', ')', '=', ',', '.',
    ';', '[', ']', '.'
};

#define MAXINS   14
char* mnemonic[MAXINS] =
{
    "LIT", "OPR", "LOD", "STO", "CAL", "INT", "JMP", "JPC",
    "LDI", "STI", "LODARR", "STOARR", "JPF", "LDA"
};

// 扩展的符号表结构
typedef struct
{
    char name[MAXIDLEN + 1];  // 标识符名称
    int  kind;                 // 类型
    int  type;                 // 数据类型
    int  value;                // 常量值
    int  size;                 // 占用空间大小
    int  level;                // 层次
    int  address;              // 地址
    void* ref;                 // 引用指针
} comtab;

comtab table[TXMAX];

// mask结构已整合到comtab中，此处保留以兼容旧代码
typedef struct
{
    char  name[MAXIDLEN + 1];
    int   kind;
    short level;
    short address;
} mask;

FILE* infile, *outfile;

// EOF PL0.h
