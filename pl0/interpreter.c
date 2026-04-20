#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pl0.h"

// Global variables needed for interpretation
instruction code[CXMAX];
int cx = 0; // Code index, will be loaded from file
FILE* outfile; // For output compatibility

//////////////////////////////////////////////////////////////////////
int base(int stack[], int currentLevel, int levelDiff)
{
	int b = currentLevel;

	while (levelDiff--)
		b = stack[b];
	return b;
} // base

//////////////////////////////////////////////////////////////////////
// interprets and executes codes.
void interpret()
{
	int pc; // program counter
	int stack[STACKSIZE];
	int top;	   // top of stack
	int b;		   // program, base, and top-stack register
	instruction i; // instruction register

	printf("Begin executing PL/0 program.\n");
	// fprintf(outfile, "Begin executing PL/0 program.\n");

	pc = 0;
	b = 1;
	top = 3;
	stack[1] = stack[2] = stack[3] = 0;
	do
	{
		i = code[pc++];
		switch (i.f)
		{
		case LIT:
			stack[++top] = i.a;
			break;
		case OPR:
			switch (i.a) // operator
			{
			case OPR_RET:
				// If there's a return value on stack top, preserve it
				// Stack layout: [...base-n...base-1][SL][DL][RA][locals...][retval?]
				// After RET: [...base-n...][retval]
				if (top > b + 2) {
					// There's a return value
					int retval = stack[top];
					top = b - 1;
					pc = stack[b + 2];
					b = stack[b + 1];
					stack[++top] = retval;
				} else {
					// No return value (procedure)
					top = b - 1;
					pc = stack[b + 2];
					b = stack[b + 1];
				}
				break;
			case OPR_NEG:
				stack[top] = -stack[top];
				break;
			case OPR_ADD:
				top--;
				stack[top] += stack[top + 1];
				break;
			case OPR_MIN:
				top--;
				stack[top] -= stack[top + 1];
				break;
			case OPR_MUL:
				top--;
				stack[top] *= stack[top + 1];
				break;
			case OPR_DIV:
				top--;
				if (stack[top + 1] == 0)
				{
					fprintf(stderr, "Runtime Error: Divided by zero.\n");
					fprintf(stderr, "Program terminated.\n");
					exit(1);
				}
				stack[top] /= stack[top + 1];
				break;
			case OPR_ODD:
				stack[top] %= 2;
				break;
			case OPR_EQU:
				top--;
				stack[top] = stack[top] == stack[top + 1];
				break;
            case OPR_NEQ:
                top--;
                stack[top] = stack[top] != stack[top + 1];
                break;
            case OPR_LES:
                top--;
                stack[top] = stack[top] < stack[top + 1];
                break;
            case OPR_GEQ:
                top--;
                stack[top] = stack[top] >= stack[top + 1];
                break;
            case OPR_GTR:
                top--;
                stack[top] = stack[top] > stack[top + 1];
                break;
            case OPR_LEQ:
                top--;
                stack[top] = stack[top] <= stack[top + 1];
                break;
                
            case OPR_AND:  // 逻辑与
                top--;
                stack[top] = stack[top] && stack[top + 1];
                break;
                
            case OPR_OR:   // 逻辑或
                top--;
                stack[top] = stack[top] || stack[top + 1];
                break;
                
            case OPR_NOT:  // 逻辑非
                stack[top] = !stack[top];
                break;
            } // switch
            break;
		case LOD:
			stack[++top] = stack[base(stack, b, i.l) + i.a];
			break;
		case STO:
			stack[base(stack, b, i.l) + i.a] = stack[top];
			printf("%d\n", stack[top]);
			// fprintf(outfile, "%d\n", stack[top]);
			top--;
			break;
		case CAL:
			stack[top + 1] = base(stack, b, i.l);
			// generate new block mark
			stack[top + 2] = b;
			stack[top + 3] = pc;
			b = top + 1;
			pc = i.a;
			break;
		case INT:
			top += i.a;
			break;
		case JMP:
			pc = i.a;
			break;
        case JPC:
            if (stack[top] == 0)
                pc = i.a;
            top--;
            break;
            
        case LDI:  // 间接加载: 以栈顶值作为地址加载数据
            stack[top] = stack[stack[top]];
            break;
            
        case STI:  // 间接存储: 栈顶为值，栈顶-1为地址
            stack[stack[top - 1]] = stack[top];
            top -= 2;
            break;
            
        case LODARR:  // 数组加载: 栈顶为偏移量，i.a为基地址
            stack[top] = stack[base(stack, b, i.l) + i.a + stack[top]];
            break;
            
        case STOARR:  // 数组存储: 栈顶-1为偏移量，栈顶为值，i.a为基地址
            stack[base(stack, b, i.l) + i.a + stack[top - 1]] = stack[top];
            top -= 2;
            break;
            
        case JPF:  // False时跳转
            if (stack[top] == 0)
                pc = i.a;
            top--;
            break;

        case LDA:  // 加载地址
            stack[++top] = base(stack, b, i.l) + i.a;
            break;
        } // switch
    } while (pc);

    printf("End executing PL/0 program.\n");
    // fprintf(outfile, "End executing PL/0 program.\n");
} // interpret

int main(int argc, char* argv[])
{
    FILE *hbin;
    char *inputFileName;
    
    if (argc < 2)
    {
        printf("Usage: %s <binary_file>\n", argv[0]);
        return 1;
    }
    
    inputFileName = argv[1];
    
    // Open binary file for reading
    if ((hbin = fopen(inputFileName, "rb")) == NULL)
    {
        printf("Error: Cannot open %s\n", inputFileName);
        return 1;
    }
    
    
    if (fread(&cx, sizeof(int), 1, hbin) != 1)
    {
        printf("Error: Failed to read instruction count.\n");
        fclose(hbin);
        return 1;
    }
    
    if (cx > CXMAX)
    {
        printf("Error: Instruction count exceeds limit.\n");
        fclose(hbin);
        return 1;
    }
    
    if (fread(code, sizeof(instruction), cx, hbin) != cx)
    {
        printf("Error: Failed to read instructions.\n");
        fclose(hbin);
        return 1;
    }
    
    fclose(hbin);
    
    interpret();
    
    return 0;
}
