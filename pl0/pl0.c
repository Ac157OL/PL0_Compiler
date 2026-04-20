// pl0 compiler source code

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "set.h"
#include "pl0.h"

// 定义全局符号集变量
// symset phi, declbegsys, statbegsys, facbegsys, relset;

void error(int n);
int position(char *id);
void condition(symset fsys);
void expression(symset fsys);
void term(symset fsys);
void factor(symset fsys);
void statement(symset fsys);
void block(symset fsys, int tx_func);
void backpatch_chain(int head, int target);

//////////////////////////////////////////////////////////////////////
void error(int n)
{
	int i;

	printf("      ");
	for (i = 1; i <= cc - 1; i++)
		printf(" ");
	fprintf(outfile, " ");
	fprintf(outfile, "^\n");
	printf("^\n");
	fprintf(outfile, "Error %3d: %s\n", n, err_msg[n]);
	printf("Error %3d: %s\n", n, err_msg[n]);
	err++;
} 

//////////////////////////////////////////////////////////////////////
void getch(void)
{
	if (cc == ll)
	{
		if (feof(infile))
		{
			printf("\nPROGRAM INCOMPLETE\n");
			exit(1);
		}
		ll = cc = 0;
		fprintf(outfile, "%5d  ", cx);
		printf("%5d  ", cx);
		while ((!feof(infile)) // added & modified by alex 01-02-09
			   && ((ch = getc(infile)) != '\n'))
		{
			fprintf(outfile, "%c", ch);
			printf("%c", ch);
            if (ch != '\r')
			    line[++ll] = ch;
		} // while
		fprintf(outfile, "\n");
		printf("\n");
		line[++ll] = ' ';
	}
	ch = line[++cc];
} // getch

//////////////////////////////////////////////////////////////////////
// gets a symbol from input stream.
void getsym(void)
{
	int i, k;
	char a[MAXIDLEN + 1];

	while (ch == ' ' || ch == '\t')
		// modified by yzhang 02-03-12,add some white space
		getch();

	if (isalpha(ch))
	{ // symbol is a reserved word or an identifier.
		k = 0;
		do
		{
			if (k < MAXIDLEN)
				a[k++] = ch;
			getch();
		} while (isalpha(ch) || isdigit(ch) || ch == '_');
		a[k] = 0;
		strcpy(id, a);
		word[0] = id;
		i = NRW;
		while (strcmp(id, word[i--]))
			;
		if (++i)
			sym = wsym[i]; // symbol is a reserved word
		else
			sym = SYM_IDENTIFIER; // symbol is an identifier
	}
	else if (isdigit(ch))
	{ // symbol is a number.
		k = num = 0;
		sym = SYM_NUMBER;
		do
		{
			num = num * 10 + ch - '0';
			k++;
			getch();
		} while (isdigit(ch));
		if (k > MAXNUMLEN)
			error(25); // The number is too great.
	}
	else if (ch == ':')
	{
		getch();
		if (ch == '=')
		{
			sym = SYM_BECOMES; // :=
			getch();
		}
		else
		{
			sym = SYM_COLON; // :
		}
	}
	else if (ch == '>')
	{
		getch();
		if (ch == '=')
		{
			sym = SYM_GEQ; // >=
			getch();
		}
		else
		{
			sym = SYM_GTR; // >
		}
	}
	else if (ch == '<')
	{
		getch();
		if (ch == '=')
		{
			sym = SYM_LEQ; // <=
			getch();
		}
		else if (ch == '>')
		{
			sym = SYM_NEQ; // <>
			getch();
		}
		else
		{
			sym = SYM_LES; // <
		}
	}
    else if (ch == '(')
    {
        // 检查是否为注释开始 (* 
        getch();
        if (ch == '*')
        {
            // 进入注释处理状态机
            char prevCh = ' ';
            getch(); // 跳过 *
            while (1)
            {
                if (feof(infile))
                {
                    printf("Error: Unclosed comment.\n");
                    fprintf(outfile, "Error: Unclosed comment.\n");
                    break;
                }
                if (prevCh == '*' && ch == ')')
                {
                    // 找到注释结束 *)
                    getch(); // 跳过 )
                    break;
                }
                prevCh = ch;
                getch();
            }
            // 递归调用getsym获取下一个有效符号
            getsym();
        }
        else
        {
            // 普通左括号
            sym = SYM_LPAREN;
        }
    }
    else
    { // other tokens
        // 特殊处理: 检查".."符号
        if (ch == '.')
        {
            getch();
            if (ch == '.')
            {
                sym = SYM_DOTDOT;  // ..
                getch();
            }
            else
            {
                sym = SYM_PERIOD;  // .
            }
        }
        else
        {
            i = NSYM;
            csym[0] = ch;
            while (csym[i--] != ch)
                ;
            if (++i)
            {
                sym = ssym[i];
                getch();
            }
            else
            {
                printf("Fatal Error: Unknown character.\n");
                fprintf(outfile, "Fatal Error: Unknown character.\n");
                exit(1);
            }
        }
    }
} // getsym

//////////////////////////////////////////////////////////////////////
// generates (assembles) an instruction.
void gen(int x, int y, int z)
{
	if (cx > CXMAX)
	{
		fprintf(outfile, "Fatal Error: Program too long.\n");
		printf("Fatal Error: Program too long.\n");
		exit(1);
	}
	code[cx].f = x;
	code[cx].l = y;
	code[cx++].a = z;
} // gen

//////////////////////////////////////////////////////////////////////
// Backpatch a chain of jumps
void backpatch_chain(int head, int target)
{
    while (head != 0 && head != -1)
    {
        int next = code[head].a;
        code[head].a = target;
        head = next;
    }
}

//////////////////////////////////////////////////////////////////////
void test(symset s1, symset s2, int n)
{
	symset s;

	if (!inset(sym, s1))
	{
		showset(s1);
		showset(s2);
		printf("sym=%d, id=%s\n", sym, id);
		error(n);
		s = uniteset(s1, s2);
		while (!inset(sym, s))
			getsym();
		destroyset(s);
	}
} 

//////////////////////////////////////////////////////////////////////
int dx; // data allocation index

void enter(int kind)
{
    mask *mk;

    if (position(id) > 0)
    {
        error(26); 
    }
    tx++;
    strcpy(table[tx].name, id);
    table[tx].kind = kind;
    table[tx].type = TYPE_INTEGER;  // 默认为整型
    table[tx].size = 1;              // 默认占用1个单元
    table[tx].ref = NULL;            // 默认无引用
    
    switch (kind)
    {
    case ID_CONSTANT:
        if (num > MAXADDRESS)
        {
            error(25); 
            num = 0;
        }
        table[tx].value = num;
        break;
        
    case ID_VARIABLE:
    case ID_REF_VARIABLE:
        table[tx].level = level;
        table[tx].address = dx;
        dx += table[tx].size;  // 根据大小分配空间
        break;
        
    case ID_PROCEDURE:
    case ID_FUNCTION:
        table[tx].level = level;
        table[tx].address = 0;  // 将在block中设置
        break;
    } 
} // enter


int position(char *id)
{
	int i;
	strcpy(table[0].name, id);
	i = tx + 1;
	while (strcmp(table[--i].name, id) != 0)
		;
	return i;
} 

//////////////////////////////////////////////////////////////////////
void constdeclaration()
{
	if (sym == SYM_IDENTIFIER)
	{
		getsym();
		if (sym == SYM_EQU || sym == SYM_BECOMES)
		{
			if (sym == SYM_BECOMES)
				error(1); // Found ':=' when expecting '='.
			getsym();
			if (sym == SYM_NUMBER)
			{
				enter(ID_CONSTANT);
				getsym();
			}
			else
			{
				error(2); // There must be a number to follow '='.
			}
		}
		else
		{
			error(3); // There must be an '=' to follow the identifier.
		}
	}
	else		  // added by yzhang 02-02-28
		error(4); // There must be an identifier to follow 'const', 'var', or 'procedure'.
} // constdeclaration

//////////////////////////////////////////////////////////////////////
void vardeclaration(void)
{
    if (sym == SYM_IDENTIFIER)
    {
        char varNames[50][MAXIDLEN + 1];
        int varCount = 0;
        
        strcpy(varNames[varCount++], id);
        getsym();
        
        while (sym == SYM_COMMA)
        {
            getsym();
            if (sym == SYM_IDENTIFIER)
            {
                if (varCount < 50)
                {
                    strcpy(varNames[varCount++], id);
                }
                getsym();
            }
            else
            {
                error(4);
            }
        }
        
        int varType = TYPE_INTEGER;
        int isArray = 0;
        int isRecord = 0;
        arrayinfo* arrInfo = NULL;
        fieldinfo* recFields = NULL;
        int recordSize = 0;
        
        if (sym == SYM_COLON)
        {
            getsym();
            
            if (sym == SYM_RECORD)
            {
                isRecord = 1;
                getsym();
                fieldinfo* lastField = NULL;
                int offset = 0;
                
                while (sym == SYM_IDENTIFIER)
                {
                    fieldinfo* field = (fieldinfo*)malloc(sizeof(fieldinfo));
                    strcpy(field->name, id);
                    field->type = TYPE_INTEGER;
                    field->offset = offset;
                    field->next = NULL;
                    getsym();
                    
                    if (sym == SYM_COLON)
                    {
                        getsym();
                        if (sym == SYM_IDENTIFIER || sym == SYM_BOOLEAN)
                        {
                            if (sym == SYM_BOOLEAN)
                                field->type = TYPE_BOOLEAN;
                            else if (strcmp(id, "integer") == 0)
                                field->type = TYPE_INTEGER;
                            else if (strcmp(id, "boolean") == 0)
                                field->type = TYPE_BOOLEAN;
                            getsym();
                        }
                    }
                    
                    if (lastField) lastField->next = field;
                    else recFields = field;
                    lastField = field;
                    offset++;
                    
                    if (sym == SYM_SEMICOLON)
                    {
                        getsym();
                    }
                    else if (sym != SYM_END)
                    {
                        error(5);
                        break;
                    }
                }
                
                if (sym == SYM_END)
                {
                    getsym();
                }
                else
                {
                    error(17);
                }
                recordSize = offset;
            }
            else if (sym == SYM_ARRAY)
            {
                isArray = 1;
                getsym();
                
                if (sym != SYM_LBRACKET)
                {
                    error(19);
                }
                
                arrInfo = (arrayinfo*)malloc(sizeof(arrayinfo));
                arrInfo->dimensions = 0;
                arrInfo->elementSize = 1;
                
                while (sym == SYM_LBRACKET || sym == SYM_COMMA)
                {
                    if (sym == SYM_LBRACKET || sym == SYM_COMMA)
                        getsym();
                    
                    if (sym != SYM_NUMBER)
                    {
                        error(2);
                        free(arrInfo);
                        return;
                    }
                    arrInfo->lower[arrInfo->dimensions] = num;
                    getsym();
                    
                    if (sym != SYM_DOTDOT)
                    {
                        error(19);
                        free(arrInfo);
                        return;
                    }
                    getsym();
                    
                    if (sym != SYM_NUMBER)
                    {
                        error(2);
                        free(arrInfo);
                        return;
                    }
                    arrInfo->upper[arrInfo->dimensions] = num;
                    arrInfo->dimensions++;
                    getsym();
                    
                    if (sym == SYM_RBRACKET)
                    {
                        getsym();
                        break;
                    }
                }
                
                if (sym == SYM_OF)
                {
                    getsym();
                    if (sym == SYM_IDENTIFIER || sym == SYM_BOOLEAN)
                    {
                        if (sym == SYM_BOOLEAN)
                            varType = TYPE_BOOLEAN;
                        else if (strcmp(id, "integer") == 0)
                            varType = TYPE_INTEGER;
                        else if (strcmp(id, "boolean") == 0)
                            varType = TYPE_BOOLEAN;
                        getsym();
                    }
                }
            }
            else if (sym == SYM_IDENTIFIER || sym == SYM_BOOLEAN)
            {
                if (sym == SYM_BOOLEAN)
                {
                    varType = TYPE_BOOLEAN;
                }
                else if (strcmp(id, "integer") == 0)
                {
                    varType = TYPE_INTEGER;
                }
                else if (strcmp(id, "boolean") == 0)
                {
                    varType = TYPE_BOOLEAN;
                }
                else
                {
                    error(19);
                }
                getsym();
            }
            else
            {
                error(19);
            }
        }
        
        int i;
        for (i = 0; i < varCount; i++)
        {
            strcpy(id, varNames[i]);
            if (position(id) > 0)
            {
                error(26);
            }
            
            tx++;
            strcpy(table[tx].name, id);
            table[tx].kind = ID_VARIABLE;
            table[tx].level = level;
            table[tx].address = dx;
            
            if (isRecord)
            {
                table[tx].type = TYPE_RECORD;
                table[tx].size = recordSize;
                table[tx].ref = recFields;
                dx += recordSize;
            }
            else if (isArray)
            {
                int totalSize = 1;
                int j;
                for (j = 0; j < arrInfo->dimensions; j++)
                {
                    totalSize *= (arrInfo->upper[j] - arrInfo->lower[j] + 1);
                }
                table[tx].type = TYPE_ARRAY;
                table[tx].size = totalSize;
                table[tx].ref = arrInfo;
                dx += totalSize;
            }
            else
            {
                table[tx].type = varType;
                table[tx].size = 1;
                table[tx].ref = NULL;
                dx++;
            }
        }
    }
    else
    {
        error(4); // There must be an identifier to follow 'const', 'var', or 'procedure'.
    }
} // vardeclaration

//////////////////////////////////////////////////////////////////////
void listcode(int from, int to)
{
	int i;

	printf("\n");
	fprintf(outfile, "\n");
	for (i = from; i < to; i++)
	{
		printf("%5d %s\t%d\t%d\n", i, mnemonic[code[i].f], code[i].l, code[i].a);
		fprintf(outfile, "%5d %s\t%d\t%d\n", i, mnemonic[code[i].f], code[i].l, code[i].a);
	}
	printf("\n");
	fprintf(outfile, "\n");
} // listcode

//////////////////////////////////////////////////////////////////////
// Forward declarations
void expression(symset fsys);
void condition(symset fsys);

//////////////////////////////////////////////////////////////////////
void factor(symset fsys)
{
    int i;
    symset set;

    test(facbegsys, fsys, 24); // The symbol can not be as the beginning of an expression.

    while (inset(sym, facbegsys))
    {
        if (sym == SYM_IDENTIFIER)
        {
            if ((i = position(id)) == 0)
            {
                error(11); // Undeclared identifier.
                getsym();
            }
            else
            {
                switch (table[i].kind)
                {
                    comtab *mk;
                case ID_CONSTANT:
                    gen(LIT, 0, table[i].value);
                    getsym();
                    break;
                    
                case ID_REF_VARIABLE:
                    mk = &table[i];
                    getsym();
                    gen(LOD, level - mk->level, mk->address); // Load Address
                    gen(LDI, 0, 0); // Load Value
                    break;

                case ID_VARIABLE:
                    mk = &table[i];
                    getsym();
                    
                    // 检查是否为数组访问
                    if (table[i].type == TYPE_ARRAY && sym == SYM_LBRACKET)
                    {
                        arrayinfo* arrInfo = (arrayinfo*)table[i].ref;
                        int dim = 0;
                        int j;
                        
                        // 解析所有下标
                        while (sym == SYM_LBRACKET || sym == SYM_COMMA)
                        {
                            if (sym == SYM_LBRACKET || sym == SYM_COMMA)
                            {
                                getsym();
                            }
                            
                            if (dim >= arrInfo->dimensions)
                            {
                                error(19);  // 维度过多
                                break;
                            }
                            
                            // 计算表达式
                            expression(fsys);
                            
                            // 减去下界: (e - lower)
                            gen(LIT, 0, arrInfo->lower[dim]);
                            gen(OPR, 0, OPR_MIN);
                            
                            // 计算子数组大小
                            if (dim < arrInfo->dimensions - 1)
                            {
                                int subSize = 1;
                                for (j = dim + 1; j < arrInfo->dimensions; j++)
                                {
                                    subSize *= (arrInfo->upper[j] - arrInfo->lower[j] + 1);
                                }
                                gen(LIT, 0, subSize);
                                gen(OPR, 0, OPR_MUL);
                            }
                            
                            // 累加偏移量
                            if (dim > 0)
                            {
                                gen(OPR, 0, OPR_ADD);
                            }
                            
                            dim++;
                        }
                        
                        if (sym == SYM_RBRACKET)
                        {
                            getsym();
                        }
                        else
                        {
                            error(22);  // 期望 ]
                        }
                        
                        if (dim != arrInfo->dimensions)
                        {
                            error(19);  // 维度不匹配
                        }
                        
                        // 生成数组加载指令
                        // 栈顶是偏移量，需要加载 base+offset 处的值
                        gen(LODARR, level - mk->level, mk->address);
                    }
                    else if (table[i].type == TYPE_RECORD && sym == SYM_PERIOD)
                    {
                        // 记录域访问
                        fieldinfo* fields = (fieldinfo*)table[i].ref;
                        int offset = 0;
                        
                        while (sym == SYM_PERIOD)
                        {
                            getsym();
                            if (sym == SYM_IDENTIFIER)
                            {
                                fieldinfo* f = fields;
                                while (f)
                                {
                                    if (strcmp(f->name, id) == 0)
                                    {
                                        offset += f->offset;
                                        break;
                                    }
                                    f = f->next;
                                }
                                if (!f) error(11); // Field not found
                                getsym();
                            }
                            else
                            {
                                error(4);
                            }
                        }
                        gen(LOD, level - mk->level, mk->address + offset);
                    }
                    else
                    {
                        // 普通变量
                        gen(LOD, level - mk->level, mk->address);
                    }
                    break;
                    
                case ID_PROCEDURE:
                    error(21); // Procedure identifier can not be in an expression.
                    getsym();
                    break;
                    
                case ID_FUNCTION:
                    // Function Call
                    mk = &table[i];
                    getsym();
                    
                    // Reserve Return Value Slot
                    gen(INT, 0, 1);
                    
                    // Parse Arguments
                    paraminfo* params = (paraminfo*)table[i].ref;
                    int nParams = 0;
                    
                    if (sym == SYM_LPAREN)
                    {
                        getsym();
                        while (params)
                        {
                            nParams++;
                            if (params->passMode == 1) // Var
                            {
                                if (sym != SYM_IDENTIFIER) error(4);
                                int varIdx = position(id);
                                if (varIdx == 0) error(11);
                                else if (table[varIdx].kind == ID_VARIABLE)
                                {
                                    comtab* mkVar = &table[varIdx];
                                    gen(LDA, level - mkVar->level, mkVar->address);
                                }
                                else if (table[varIdx].kind == ID_REF_VARIABLE)
                                {
                                    comtab* mkVar = &table[varIdx];
                                    gen(LOD, level - mkVar->level, mkVar->address);
                                }
                                else error(12);
                                getsym();
                            }
                            else
                            {
                                symset set_arg = createset(SYM_COMMA, SYM_RPAREN, SYM_NULL);
                                symset set_expr = uniteset(fsys, set_arg);
                                expression(set_expr);
                                destroyset(set_arg);
                                destroyset(set_expr);
                            }
                            
                            params = params->next;
                            if (params)
                            {
                                if (sym == SYM_COMMA) getsym();
                                else error(5);
                            }
                        }
                        if (sym == SYM_RPAREN) getsym();
                        else error(22);
                    }
                    else if (params != NULL)
                    {
                        error(5);
                    }

                    gen(CAL, level - mk->level, mk->address);
                    
                    // Pop Arguments, leaving Return Value at top
                    if (nParams > 0)
                    {
                        gen(INT, 0, -nParams);
                    }
                    break;
                } // switch
            }
        }
        else if (sym == SYM_NUMBER)
        {
            if (num > MAXADDRESS)
            {
                error(25); // The number is too great.
                num = 0;
            }
            gen(LIT, 0, num);
            getsym();
        }
        else if (sym == SYM_TRUE)
        {
            // Boolean constant: true -> 1
            gen(LIT, 0, 1);
            getsym();
        }
        else if (sym == SYM_FALSE)
        {
            // Boolean constant: false -> 0
            gen(LIT, 0, 0);
            getsym();
        }
        else if (sym == SYM_NOT)
        {
            // Logical NOT: !A
            getsym();
            factor(fsys);
            gen(OPR, 0, OPR_NOT);
        }
        else if (sym == SYM_LPAREN)
        {
            getsym();
            set = uniteset(createset(SYM_RPAREN, SYM_NULL), fsys);
            expression(set);
            destroyset(set);
            if (sym == SYM_RPAREN)
            {
                getsym();
            }
            else
            {
                error(22); // Missing ')'.
            }
        }
        else // added by yzhang 02-02-28
            test(fsys, createset(SYM_LPAREN, SYM_NULL), 23);
    } // while
} // factor

//////////////////////////////////////////////////////////////////////
void term(symset fsys)
{
    int mulop;
    symset set;
    int cx1, cx2;  // for short-circuit evaluation

    set = uniteset(fsys, createset(SYM_TIMES, SYM_SLASH, SYM_AND, SYM_NULL));
    factor(set);
    
    while (sym == SYM_TIMES || sym == SYM_SLASH || sym == SYM_AND)
    {
        mulop = sym;
        getsym();
        
        if (mulop == SYM_AND)
        {
            // Short-circuit AND
            cx1 = cx;
            gen(JPF, 0, 0);  // if false, jump to set false
            
            factor(set);
            
            cx2 = cx;
            gen(JMP, 0, 0);  // jump to end
            
            code[cx1].a = cx;  // False case
            gen(LIT, 0, 0);    // Push False
            
            code[cx2].a = cx;  // End
        }
        else
        {
            factor(set);
            if (mulop == SYM_TIMES)
            {
                gen(OPR, 0, OPR_MUL);
            }
            else
            {
                gen(OPR, 0, OPR_DIV);
            }
        }
    } // while
    destroyset(set);
} // term

//////////////////////////////////////////////////////////////////////
void expression(symset fsys)
{
    int addop;
    symset set;
    int cx1, cx2; 

    set = uniteset(fsys, createset(SYM_PLUS, SYM_MINUS, SYM_OR, SYM_NULL));
    if (sym == SYM_PLUS || sym == SYM_MINUS)
    {
        addop = sym;
        getsym();
        term(set);
        if (addop == SYM_MINUS)
        {
            gen(OPR, 0, OPR_NEG);
        }
    }
    else
    {
        term(set);
    }

    while (sym == SYM_PLUS || sym == SYM_MINUS || sym == SYM_OR)
    {
        addop = sym;
        getsym();
        
        if (addop == SYM_OR)
        {
            // Short-circuit OR
            cx1 = cx;
            gen(JPF, 0, 0);      // if false, jump to evaluate right
            
            gen(LIT, 0, 1);      // left is true, push 1
            cx2 = cx;
            gen(JMP, 0, 0);      // jump to end
            
            code[cx1].a = cx;    // backpatch: if left is false
            term(set);
            
            code[cx2].a = cx;    // backpatch: final result location
        }
        else
        {
            term(set);
            if (addop == SYM_PLUS)
            {
                gen(OPR, 0, OPR_ADD);
            }
            else
            {
                gen(OPR, 0, OPR_MIN);
            }
        }
    } 

    destroyset(set);
} 

//////////////////////////////////////////////////////////////////////
// Parse a single boolean comparison: odd <expr> | <expr> [relop <expr>] | (<condition>)
void boolean_factor(symset fsys)
{
    int relop;
    symset set;
    
    if (sym == SYM_NOT)
    {
        getsym();
        boolean_factor(fsys);
        gen(OPR, 0, OPR_NOT);
    }
    else if (sym == SYM_ODD)
    {
        getsym();
        expression(fsys);
        gen(OPR, 0, OPR_ODD);
    }
    else if (sym == SYM_LPAREN)
    {
        getsym();
        condition(createset(SYM_RPAREN, SYM_NULL));
        if (sym == SYM_RPAREN)
        {
            getsym();
        }
        else
        {
            error(22); // Missing ')'
        }
    }
    else
    {
        set = uniteset(relset, fsys);
        expression(set);
        destroyset(set);
        if (inset(sym, relset))
        {
            relop = sym;
            getsym();
            expression(fsys);
            switch (relop)
            {
            case SYM_EQU:
                gen(OPR, 0, OPR_EQU);
                break;
            case SYM_NEQ:
                gen(OPR, 0, OPR_NEQ);
                break;
            case SYM_LES:
                gen(OPR, 0, OPR_LES);
                break;
            case SYM_GEQ:
                gen(OPR, 0, OPR_GEQ);
                break;
            case SYM_GTR:
                gen(OPR, 0, OPR_GTR);
                break;
            case SYM_LEQ:
                gen(OPR, 0, OPR_LEQ);
                break;
            }
        }
        // else: expression itself is boolean (e.g., a boolean variable)
    }
}

//////////////////////////////////////////////////////////////////////
// Parse boolean terms with AND: <boolean_factor> { 'and' <boolean_factor> }
void boolean_term(symset fsys)
{
    int cx1, cx2;
    symset set;
    
    set = uniteset(fsys, createset(SYM_AND, SYM_NULL));
    boolean_factor(set);
    
    while (sym == SYM_AND)
    {
        getsym();
        // Short-circuit AND
        cx1 = cx;
        gen(JPF, 0, 0);  // if false, jump to set false
        
        boolean_factor(set); // Evaluate Right
        
        cx2 = cx;
        gen(JMP, 0, 0);  // Jump to end
        
        code[cx1].a = cx; // False case
        gen(LIT, 0, 0);   // Push False
        
        code[cx2].a = cx; // End
    }
    
    destroyset(set);
}

//////////////////////////////////////////////////////////////////////
// Parse full condition with OR: <boolean_term> { 'or' <boolean_term> }
void condition(symset fsys)
{
    int cx1, cx2;
    symset set;
    
    set = uniteset(fsys, createset(SYM_OR, SYM_NULL));
    boolean_term(set);
    
    while (sym == SYM_OR)
    {
        getsym();
        // Short-circuit OR
        cx1 = cx;
        gen(JPF, 0, 0);  // if false, jump to evaluate next term
        // Left is True, result is True. JPF popped the value.
        gen(LIT, 0, 1);  // push true
        cx2 = cx;
        gen(JMP, 0, 0);  // skip to end
        
        code[cx1].a = cx; // If Left was False, come here
        boolean_term(set);
        // No OPR_OR needed
        code[cx2].a = cx; // Target for True case
    }
    
    destroyset(set);
} // condition

//////////////////////////////////////////////////////////////////////
void statement(symset fsys)
{
	int i, cx1, cx2;
	symset set1, set;

    if (sym == SYM_IDENTIFIER)
    { // variable or function name assignment
        comtab *mk;
        int isArray = 0;
        
        if (!(i = position(id)))
        {
            error(11); // Undeclared identifier.
        }
        else if (table[i].kind != ID_VARIABLE && table[i].kind != ID_FUNCTION && table[i].kind != ID_REF_VARIABLE)
        {
            error(12); // Illegal assignment.
            i = 0;
        }
        
        mk = &table[i];
        
        // If reference variable (simple type), load address first
        if (i && table[i].kind == ID_REF_VARIABLE && table[i].type != TYPE_ARRAY && table[i].type != TYPE_RECORD)
        {
             gen(LOD, level - mk->level, mk->address);
        }

        getsym();
        
        // 检查是否为数组赋值
        if (i && table[i].type == TYPE_ARRAY && sym == SYM_LBRACKET)
        {
            arrayinfo* arrInfo = (arrayinfo*)table[i].ref;
            int dim = 0;
            int j;
            isArray = 1;
            
            // 解析所有下标
            while (sym == SYM_LBRACKET || sym == SYM_COMMA)
            {
                if (sym == SYM_LBRACKET || sym == SYM_COMMA)
                {
                    getsym();
                }
                
                if (dim >= arrInfo->dimensions)
                {
                    error(19);  // 维度过多
                    break;
                }
                
                // 计算表达式
                expression(fsys);
                
                // 减去下界: (e - lower)
                gen(LIT, 0, arrInfo->lower[dim]);
                gen(OPR, 0, OPR_MIN);
                
                // 计算子数组大小
                if (dim < arrInfo->dimensions - 1)
                {
                    int subSize = 1;
                    for (j = dim + 1; j < arrInfo->dimensions; j++)
                    {
                        subSize *= (arrInfo->upper[j] - arrInfo->lower[j] + 1);
                    }
                    gen(LIT, 0, subSize);
                    gen(OPR, 0, OPR_MUL);
                }
                
                // 累加偏移量
                if (dim > 0)
                {
                    gen(OPR, 0, OPR_ADD);
                }
                
                dim++;
            }
            
            if (sym == SYM_RBRACKET)
            {
                getsym();
            }
            else
            {
                error(22);  // 期望 ]
            }
            
            if (dim != arrInfo->dimensions)
            {
                error(19);  // 维度不匹配
            }
        }
        // 检查是否为记录赋值
        else if (i && table[i].type == TYPE_RECORD && sym == SYM_PERIOD)
        {
            fieldinfo* fields = (fieldinfo*)table[i].ref;
            int offset = 0;
            
            while (sym == SYM_PERIOD)
            {
                getsym();
                if (sym == SYM_IDENTIFIER)
                {
                    // 查找域
                    fieldinfo* f = fields;
                    while (f)
                    {
                        if (strcmp(f->name, id) == 0)
                        {
                            offset += f->offset;
                            // 如果域本身是记录，需要更新 fields 指针以便继续查找下一级
                            // 但目前简化实现，假设域是基本类型
                            break;
                        }
                        f = f->next;
                    }
                    if (!f)
                    {
                        error(11); // 未找到域
                    }
                    getsym();
                }
                else
                {
                    error(4); // 期望标识符
                }
            }
            
            if (sym == SYM_BECOMES)
            {
                getsym();
            }
            else
            {
                error(13); // ':=' expected.
            }
            
            expression(fsys);
            
            gen(STO, level - mk->level, mk->address + offset);
            return; // 完成赋值，直接返回
        }
        
        if (sym == SYM_BECOMES)
        {
            getsym();
        }
        else
        {
            error(13); // ':=' expected.
        }
        
        expression(fsys);
        
        if (i)
        {
            if (table[i].kind == ID_FUNCTION)
            {
                // Assign to function return value variable
                // Find the return variable offset (last slot in current level)
                // It should be at dx-1 based on block allocation
                gen(STO, 0, dx - 1); 
            }
            else if (isArray)
            {
                // 数组赋值: 栈顶是值，次栈顶是偏移量
                gen(STOARR, level - mk->level, mk->address);
            }
            else if (table[i].kind == ID_REF_VARIABLE)
            {
                gen(STI, 0, 0);
            }
            else
            {
                // 普通变量赋值
                gen(STO, level - mk->level, mk->address);
            }
        }
    }
	else if (sym == SYM_CALL)
	{ // procedure call
		getsym();
		if (sym != SYM_IDENTIFIER)
		{
			error(14); // There must be an identifier to follow the 'call'.
		}
		else
		{
			if (!(i = position(id)))
			{
				error(11); // Undeclared identifier.
			}
			else if (table[i].kind == ID_PROCEDURE)
			{
				comtab *mk;
				mk = &table[i];
                getsym(); // Consume ID
                
                // Parse Arguments
                paraminfo* params = (paraminfo*)table[i].ref;
                if (sym == SYM_LPAREN)
                {
                    getsym();
                    while (params)
                    {
                        if (params->passMode == 1) // Var
                        {
                            if (sym != SYM_IDENTIFIER) error(4); // Need variable
                            int varIdx = position(id);
                            if (varIdx == 0) error(11);
                            else if (table[varIdx].kind == ID_VARIABLE)
                            {
                                comtab* mkVar = &table[varIdx];
                                gen(LDA, level - mkVar->level, mkVar->address);
                            }
                            else if (table[varIdx].kind == ID_REF_VARIABLE)
                            {
                                comtab* mkVar = &table[varIdx];
                                gen(LOD, level - mkVar->level, mkVar->address);
                            }
                            else error(12);
                            getsym();
                        }
                        else // Value
                        {
                            // Create a set for expression followers
                            symset set_arg = createset(SYM_COMMA, SYM_RPAREN, SYM_NULL);
                            symset set_expr = uniteset(fsys, set_arg);
                            expression(set_expr);
                            destroyset(set_arg);
                            destroyset(set_expr);
                        }
                        
                        params = params->next;
                        if (params)
                        {
                            if (sym == SYM_COMMA) getsym();
                            else error(5);
                        }
                    }
                    if (sym == SYM_RPAREN) getsym();
                    else error(22);
                }
                else if (params != NULL)
                {
                    error(5); // Expected parameters
                }

				gen(CAL, level - mk->level, mk->address);
			}
			else
			{
				error(15); // A constant or variable can not be called.
                getsym();
			}
		} // else
	}
    else if (sym == SYM_IF)
    { // if statement with optional else
        getsym();
        set1 = createset(SYM_THEN, SYM_DO, SYM_NULL);
        set = uniteset(set1, fsys);
        condition(set);
        destroyset(set1);
        destroyset(set);
        if (sym == SYM_THEN)
        {
            getsym();
        }
        else
        {
            error(16); // 'then' expected.
        }
        cx1 = cx;
        gen(JPF, 0, 0);  // 使用JPF替代JPC
        statement(fsys);
        
        if (sym == SYM_ELSE)
        {
            // 有else分支
            cx2 = cx;
            gen(JMP, 0, 0);  // then结束后跳过else
            code[cx1].a = cx; // 回填false时的跳转地址
            getsym();
            statement(fsys);
            code[cx2].a = cx; // 回填then结束后的跳转地址
        }
        else
        {
            // 无else分支
            code[cx1].a = cx;
        }
    }
	else if (sym == SYM_BEGIN)
	{ // block
		getsym();
		set1 = createset(SYM_SEMICOLON, SYM_END, SYM_NULL);
		set = uniteset(set1, fsys);
		statement(set);
		while (sym == SYM_SEMICOLON || inset(sym, statbegsys))
		{
			if (sym == SYM_SEMICOLON)
			{
				getsym();
			}
			else
			{
				error(10);
			}
			statement(set);
		} // while
		destroyset(set1);
		destroyset(set);
		if (sym == SYM_END)
		{
			getsym();
		}
		else
		{
			error(17); // ';' or 'end' expected.
		}
	}
    else if (sym == SYM_WHILE)
    { // while statement with break support
        cx1 = cx;
        getsym();
        set1 = createset(SYM_DO, SYM_NULL);
        set = uniteset(set1, fsys);
        condition(set);
        destroyset(set1);
        destroyset(set);
        cx2 = cx;
        gen(JPF, 0, 0);  // 使用JPF替代JPC
        if (sym == SYM_DO)
        {
            getsym();
        }
        else
        {
            error(18); // 'do' expected.
        }
        
        // 压入循环出口到栈
        loopStack[++loopTop] = -1;
        
        statement(fsys);
        gen(JMP, 0, cx1);
        code[cx2].a = cx;
        
        backpatch_chain(loopStack[loopTop], cx);
        
        // 弹出循环栈
        loopTop--;
    }
    else if (sym == SYM_REPEAT)
    { // repeat-until statement
        cx1 = cx;  // 记录循环开始位置
        getsym();
        
        // 压入循环出口到栈
        loopStack[++loopTop] = -1;  // 暂时设为-1，后面回填
        int loopExitIndex = loopTop;
        
        set1 = createset(SYM_SEMICOLON, SYM_UNTIL, SYM_NULL);
        set = uniteset(set1, fsys);
        statement(set);
        
        while (sym == SYM_SEMICOLON)
        {
            getsym();
            statement(set);
        }
        
        destroyset(set1);
        destroyset(set);
        
        if (sym == SYM_UNTIL)
        {
            getsym();
        }
        else
        {
            error(19); // 'until' expected.
        }
        
        set1 = createset(SYM_SEMICOLON, SYM_END, SYM_NULL);
        set = uniteset(set1, fsys);
        condition(set);
        destroyset(set1);
        destroyset(set);
        
        gen(JPF, 0, cx1);  // 条件为假时跳回开始
        
        // 回填break的出口地址
        backpatch_chain(loopStack[loopTop], cx);
        loopTop--;
    }
    else if (sym == SYM_FOR)
    { // for statement: for i := e1 to e2 do statement
        int varIndex;
        getsym();
        
        if (sym != SYM_IDENTIFIER)
        {
            error(4); // 需要标识符
        }
        else
        {
            varIndex = position(id);
            if (varIndex == 0)
            {
                error(11); // 未声明的标识符
            }
            else if (table[varIndex].kind != ID_VARIABLE)
            {
                error(12); // 必须是变量
                varIndex = 0;
            }
            getsym();
            
            if (sym == SYM_BECOMES)
            {
                getsym();
            }
            else
            {
                error(13); // 需要 :=
            }
            
            // 计算初始值并赋值
            expression(fsys);
            if (varIndex)
            {
                comtab *mk = &table[varIndex];
                gen(STO, level - mk->level, mk->address);
            }
            
            if (sym == SYM_TO)
            {
                getsym();
            }
            else
            {
                error(19); // 需要 'to'
            }
            
            // 计算终止值并保存到栈顶
            cx1 = cx;  // 循环开始位置
            expression(fsys);
            
            // 加载循环变量进行比较
            if (varIndex)
            {
                comtab *mk = &table[varIndex];
                gen(LOD, level - mk->level, mk->address);
            }
            
            // 比较: 变量 > 终止值 ?
            gen(OPR, 0, OPR_GTR);
            cx2 = cx;
            gen(JPF, 0, 0);  // 如果不大于，继续循环
            
            if (sym == SYM_DO)
            {
                getsym();
            }
            else
            {
                error(18); // 需要 'do'
            }
            
            // 压入循环出口到栈
            loopStack[++loopTop] = -1;
            
            // 执行循环体
            statement(fsys);
            
            // i := i + 1
            if (varIndex)
            {
                comtab *mk = &table[varIndex];
                gen(LOD, level - mk->level, mk->address);
                gen(LIT, 0, 1);
                gen(OPR, 0, OPR_ADD);
                gen(STO, level - mk->level, mk->address);
            }
            
            gen(JMP, 0, cx1);
            code[cx2].a = cx;
            
            backpatch_chain(loopStack[loopTop], cx);
            
            // 弹出循环栈
            loopTop--;
        }
    }
    else if (sym == SYM_BREAK)
    { // break statement
        if (loopTop < 0)
        {
            error(19); // break必须在循环内
        }
        else
        {
            gen(JMP, 0, loopStack[loopTop]);
            loopStack[loopTop] = cx - 1;
        }
        getsym();
    }
    else if (sym == SYM_EXIT)
    { // exit statement - 跳转到当前块结束
        gen(JMP, 0, exit_list_head);
        exit_list_head = cx - 1;
        getsym();
    }
    else // added by yzhang 02-02-28
        test(fsys, phi, 19);
} // statement

//////////////////////////////////////////////////////////////////////
void block(symset fsys, int tx_func)
{
	int cx0; 
	comtab *mk;
	int block_dx;
	int savedTx;
	symset set1, set;
    int saved_exit_list; /
    int current_exit_list = 0; 

	dx = 3;
	block_dx = dx;
	mk = &table[tx_func];
	mk->address = cx;
	gen(JMP, 0, 0);

    if (tx_func > 0)
    {
        paraminfo* p = (paraminfo*)table[tx_func].ref;
        while (p)
        {
            strcpy(id, p->name);
            if (p->passMode == 1)
                enter(ID_REF_VARIABLE);
            else
                enter(ID_VARIABLE);
            p = p->next;
        }
        
        if (table[tx_func].kind == ID_FUNCTION)
        {
            dx++; 
        }
    }
    
    block_dx = dx; 

	if (level > MAXLEVEL)
	{
		error(32); 
	}
	do
	{
		if (sym == SYM_CONST)
		{ 
			getsym();
			do
			{
				constdeclaration();
				while (sym == SYM_COMMA)
				{
					getsym();
					constdeclaration();
				}
				if (sym == SYM_SEMICOLON)
				{
					getsym();
				}
				else
				{
					error(5); 
			} while (sym == SYM_IDENTIFIER);
		} // if

		if (sym == SYM_VAR)
		{ 
			getsym();
			do
			{
                vardeclaration();
				if (sym == SYM_SEMICOLON)
				{
					getsym();
				}
				else
				{
					error(5); 
				}
			} while (sym == SYM_IDENTIFIER);
			block_dx = dx; 
		} 

		while (sym == SYM_PROCEDURE || sym == SYM_FUNCTION)
		{ 
            int isFunction = (sym == SYM_FUNCTION);
			getsym();
			if (sym == SYM_IDENTIFIER)
			{
                if (isFunction)
                {
                    enter(ID_FUNCTION);
                }
                else
                {
                    enter(ID_PROCEDURE);
                }
				getsym();
			}
			else
			{
				error(4); // There must be an identifier to follow 'const', 'var', or 'procedure'.
			}

            // Parse Parameters
            paraminfo* params = NULL;
            paraminfo* last_param = NULL;
            if (sym == SYM_LPAREN)
            {
                getsym();
                while (sym == SYM_VAR || sym == SYM_IDENTIFIER)
                {
                    int isVar = 0;
                    if (sym == SYM_VAR)
                    {
                        isVar = 1;
                        getsym();
                    }
                    if (sym == SYM_IDENTIFIER)
                    {
                        paraminfo* p = (paraminfo*)malloc(sizeof(paraminfo));
                        strcpy(p->name, id);
                        p->type = TYPE_INTEGER;
                        p->passMode = isVar;
                        p->next = NULL;
                        
                        if (last_param) last_param->next = p;
                        else params = p;
                        last_param = p;
                        
                        getsym();
                    }
                    else
                    {
                        error(4);
                    }
                    
                    if (sym == SYM_COMMA || sym == SYM_SEMICOLON)
                    {
                        getsym();
                    }
                }
                if (sym == SYM_RPAREN)
                {
                    getsym();
                }
                else
                {
                    error(22); // Missing ')'
                }
            }
            table[tx].ref = params;

			if (sym == SYM_SEMICOLON)
			{
				getsym();
			}
			else
			{
				error(5); // Missing ',' or ';'.
			}

			level++;
			savedTx = tx;
            
			set1 = createset(SYM_SEMICOLON, SYM_NULL);
			set = uniteset(set1, fsys);
			block(set, savedTx);
			destroyset(set1);
			destroyset(set);
			tx = savedTx;
			level--;

			if (sym == SYM_SEMICOLON)
			{
				getsym();
				set1 = createset(SYM_IDENTIFIER, SYM_PROCEDURE, SYM_FUNCTION, SYM_NULL);
				set = uniteset(statbegsys, set1);
				test(set, fsys, 6);
				destroyset(set1);
				destroyset(set);
			}
			else
			{
				error(5); // Missing ',' or ';'.
			}
		} 
		set1 = createset(SYM_IDENTIFIER, SYM_NULL);
		set = uniteset(statbegsys, set1);
		test(set, declbegsys, 7);
		destroyset(set1);
		destroyset(set);
	} while (inset(sym, declbegsys));

	code[mk->address].a = cx;
	mk->address = cx;
	cx0 = cx;
	gen(INT, 0, block_dx);

    saved_exit_list = exit_list_head;
    exit_list_head = 0;

    if (tx_func > 0)
    {
        paraminfo* p = (paraminfo*)table[tx_func].ref;
        int param_idx = 0;
        int count = 0;
        paraminfo* tmp = p;
        while(tmp) { count++; tmp = tmp->next; }

        // Find parameter entries in symbol table
        int start_idx = tx_func + 1;
        p = (paraminfo*)table[tx_func].ref;
        
        while (p)
        {
            int stack_offset = -(count - param_idx);
            int local_offset = table[start_idx + param_idx].address;
            
            if (p->passMode == 1) // Var (reference)
            {
                gen(LOD, 0, stack_offset); // Load Address from stack
                gen(STO, 0, local_offset); // Store Address to Local
            }
            else // Value
            {
                gen(LOD, 0, stack_offset); // Load Value from stack
                gen(STO, 0, local_offset); // Store Value to Local
            }
            p = p->next;
            param_idx++;
        }
    }

	set1 = createset(SYM_SEMICOLON, SYM_END, SYM_NULL);
	set = uniteset(set1, fsys);
	statement(set);
	destroyset(set1);
	destroyset(set);

    int p_exit = exit_list_head;
    while (p_exit != 0)
    {
        int next_exit = code[p_exit].a;
        code[p_exit].a = cx;
        p_exit = next_exit;
    }
    exit_list_head = saved_exit_list;

    if (tx_func > 0 && table[tx_func].kind == ID_FUNCTION)
    {
        gen(LOD, 0, dx - 1);  
    }

	gen(OPR, 0, OPR_RET); 
	test(fsys, phi, 8);	  
	listcode(cx0, cx);
} // block

//////////////////////////////////////////////////////////////////////
int base(int stack[], int currentLevel, int levelDiff)
{
	int b = currentLevel;

	while (levelDiff--)
		b = stack[b];
	return b;
} // base


int main()
{
	FILE *hbin;
	char s[80], *finddot;
	int i;
	symset set, set1, set2;

	printf("Please input source file name: "); 
	scanf("%s", s);
	if ((infile = fopen(s, "r")) == NULL)
	{
		printf("File %s can't be opened.\n", s);
		exit(1);
	}

#if 1 
	finddot = strchr(s, '.');
	if (finddot != NULL)
	{
		strcpy(finddot, ".out");
	}
	else
	{
		strcat(s, ".out");
		printf("%s\n", s);
	}
	printf("Output File is %s\n", s);
	if ((outfile = fopen(s, "w")) == NULL)
	{
		printf("File %s can't be opened.\n", s);
		exit(1);
	}
#endif

    phi = createset(SYM_NULL);
    relset = createset(SYM_EQU, SYM_NEQ, SYM_LES, SYM_LEQ, SYM_GTR, SYM_GEQ, SYM_NULL);

    declbegsys = createset(SYM_CONST, SYM_VAR, SYM_PROCEDURE, SYM_FUNCTION, SYM_NULL);
    statbegsys = createset(SYM_BEGIN, SYM_CALL, SYM_IF, SYM_WHILE, SYM_REPEAT, 
                           SYM_FOR, SYM_BREAK, SYM_EXIT, SYM_NULL);
    facbegsys = createset(SYM_IDENTIFIER, SYM_NUMBER, SYM_LPAREN, 
                          SYM_TRUE, SYM_FALSE, SYM_NOT, SYM_NULL);

	err = cc = cx = ll = 0; 
	ch = ' ';
	kk = MAXIDLEN;

	getsym();

	set1 = createset(SYM_PERIOD, SYM_NULL);
	set2 = uniteset(declbegsys, statbegsys);
	set = uniteset(set1, set2);
	block(set, 0);
	destroyset(set1);
	destroyset(set2);
	destroyset(set);
	destroyset(phi);
	destroyset(relset);
	destroyset(declbegsys);
	destroyset(statbegsys);
	destroyset(facbegsys);

	if (sym != SYM_PERIOD)
		error(9); 
	if (err == 0)
	{
        FILE *hbin;
        char binName[80];
        
        strcpy(binName, s);
        finddot = strchr(binName, '.');
        if (finddot) *finddot = '\0'; 
        strcat(binName, "_bin.txt");

        if ((hbin = fopen(binName, "wb")) == NULL)
        {
            printf("Cannot open %s\n", binName);
            return 1;
        }
        
        fwrite(&cx, sizeof(int), 1, hbin);
        fwrite(code, sizeof(instruction), cx, hbin);
        
        fclose(hbin);
        printf("Compilation successful. Code generated to %s\n", binName);
	}
	else
		printf("There are %d error(s) in PL/0 program.\n", err);
	listcode(0, cx);

	fclose(infile);
	fclose(outfile);
} 

