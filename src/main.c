#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#define MAX_TOKENS 4
#define MAX_TOKEN_LENGTH 64
#define MAX_LABEL_LENGTH 64
#define MAX_LABELS 1024

#define BRANCH_RANGE 0x1000     // branches reach -4096 to 4094 bytes
#define JUMP_RANGE 0x100000     // jal reaches -1048576 to 1048574 bytes

typedef struct {
    char name[MAX_LABEL_LENGTH];
    int address;
} Label;



typedef struct {
    char operation[MAX_TOKEN_LENGTH];
    char rs1[MAX_TOKEN_LENGTH];
    char rs2[MAX_TOKEN_LENGTH];
    char rd[MAX_TOKEN_LENGTH];
    char imm[MAX_TOKEN_LENGTH];
}Instruction;

int line_number = 0; // source line being read, used in error messages

// Prints an error with the current line number and stops the assembler.
void fail(const char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, "line %d: error: ", line_number);
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    va_end(args);
    exit(1);
}

// Removes comments, line endings and surrounding spaces. Returns the start of the remaining text.
char* clean_line(char* line) {
    line[strcspn(line, "#\r\n")] = '\0';
    while (isspace((unsigned char)*line)) line++;

    int length = strlen(line);
    while (length > 0 && isspace((unsigned char)line[length - 1])) {
        line[--length] = '\0';
    }
    return line;
}

void tokenize(char* instruction, char tokens[MAX_TOKENS][MAX_TOKEN_LENGTH], int* token_count) {
    char* token = strtok(instruction, " \t,:()");
    int count = 0;

    while (token != NULL) {
        if (count < MAX_TOKENS) {
            strncpy(tokens[count], token, MAX_TOKEN_LENGTH - 1);
            tokens[count][MAX_TOKEN_LENGTH - 1] = '\0';
        }
        count++; // extra tokens are counted but not stored, so they can be reported
        token = strtok(NULL, " \t,:()");
    }
    *token_count = count;
}

void check_operands(const char* operation, int token_count, int expected) {
    int operands = token_count - 1; // the first token is the operation itself
    if (operands != expected) {
        fail("'%s' needs %d operands, but got %d", operation, expected, operands);
    }
}

void frame(char tokens[MAX_TOKENS][MAX_TOKEN_LENGTH],int token_count,Instruction *instr){
    strncpy(instr->operation,tokens[0],MAX_TOKEN_LENGTH);
    if(strcmp(instr->operation,"add")==0 || strcmp(instr->operation,"sub")==0 || strcmp(instr->operation,"sll")==0 || strcmp(instr->operation,"slt")==0 || strcmp(instr->operation,"sltu")==0 || strcmp(instr->operation,"xor")==0 || strcmp(instr->operation,"srl")==0 || strcmp(instr->operation,"sra")==0 || strcmp(instr->operation,"or")==0 || strcmp(instr->operation,"and")==0)       // for R types
    {
        check_operands(instr->operation,token_count,3);
        strncpy(instr->rd,tokens[1],MAX_TOKEN_LENGTH);
        strncpy(instr->rs1,tokens[2],MAX_TOKEN_LENGTH);
        strncpy(instr->rs2,tokens[3],MAX_TOKEN_LENGTH);
    }
    else if(strcmp(instr->operation,"lw")==0 || strcmp(instr->operation,"lh")==0 || strcmp(instr->operation,"lhu")==0 ||  strcmp(instr->operation,"lb")==0 || strcmp(instr->operation,"lbu")==0)     // for load and S types
    {
        check_operands(instr->operation,token_count,3);
        strncpy(instr->rd,tokens[1],MAX_TOKEN_LENGTH);
        strncpy(instr->imm,tokens[2],MAX_TOKEN_LENGTH);
        strncpy(instr->rs1,tokens[3],MAX_TOKEN_LENGTH);
    }
    else if(strcmp(instr->operation,"addi")==0 || strcmp(instr->operation,"slli")==0 || strcmp(instr->operation,"slti")==0 || strcmp(instr->operation,"sltiu")==0 || strcmp(instr->operation,"xori")==0 || strcmp(instr->operation,"srli")==0 || strcmp(instr->operation,"srai")==0 || strcmp(instr->operation,"ori")==0 || strcmp(instr->operation,"andi")==0)
    {
        check_operands(instr->operation,token_count,3);
        strncpy(instr->rd,tokens[1],MAX_TOKEN_LENGTH);
        strncpy(instr->rs1,tokens[2],MAX_TOKEN_LENGTH);
        strncpy(instr->imm,tokens[3],MAX_TOKEN_LENGTH);
    }

    else if (strcmp(instr->operation,"sw")==0 || strcmp(instr->operation,"sh")==0||strcmp(instr->operation,"sb")==0)                      // S-type instructions
    {
        check_operands(instr->operation,token_count,3);
        strncpy(instr->rs2,tokens[1],MAX_TOKEN_LENGTH);
        strncpy(instr->imm,tokens[2],MAX_TOKEN_LENGTH);
        strncpy(instr->rs1,tokens[3],MAX_TOKEN_LENGTH);
    }

    else if(strcmp(instr->operation,"beq")==0 || strcmp(instr->operation,"bne")==0 || strcmp(instr->operation,"blt")==0 || strcmp(instr->operation,"bge")==0 || strcmp(instr->operation,"bltu")==0 || strcmp(instr->operation,"bgeu")==0)     // for conditional branch instructions
    {
        check_operands(instr->operation,token_count,3);
        strncpy(instr->rs1,tokens[1],MAX_TOKEN_LENGTH);
        strncpy(instr->rs2,tokens[2],MAX_TOKEN_LENGTH);
        strncpy(instr->imm,tokens[3],MAX_TOKEN_LENGTH);
    }
    else if(strcmp(instr->operation,"lui")==0 || strcmp(instr->operation,"auipc")==0)
    {
        check_operands(instr->operation,token_count,2);
        strncpy(instr->rd,tokens[1],MAX_TOKEN_LENGTH);
        strncpy(instr->imm,tokens[2],MAX_TOKEN_LENGTH);
    }
    else if(strcmp(instr->operation,"jal")==0)
    {
        check_operands(instr->operation,token_count,2);
        strncpy(instr->rd,tokens[1],MAX_TOKEN_LENGTH);
        strncpy(instr->imm,tokens[2],MAX_TOKEN_LENGTH);
    }
    else if(strcmp(instr->operation,"jalr")==0)     // accepts "jalr rd, rs1, imm" and "jalr rd, imm(rs1)"
    {
        check_operands(instr->operation,token_count,3);
        int rs1_first = isalpha((unsigned char)tokens[2][0]); // registers start with a letter, numbers don't
        strncpy(instr->rd,tokens[1],MAX_TOKEN_LENGTH);
        strncpy(instr->rs1,tokens[rs1_first ? 2 : 3],MAX_TOKEN_LENGTH);
        strncpy(instr->imm,tokens[rs1_first ? 3 : 2],MAX_TOKEN_LENGTH);
    }
}

int reg_to_bin(char *reg)
{
    static const char* abi_names[32] = {
        "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
        "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
        "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
        "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
    };

    for (int i = 0; i < 32; i++) {
        char x_name[16];
        snprintf(x_name, sizeof(x_name), "x%d", i);
        if (strcmp(reg, x_name) == 0 || strcmp(reg, abi_names[i]) == 0) {
            return i;
        }
    }
    if (strcmp(reg, "fp") == 0) {
        return 8; // fp is another name for s0
    }
    fail("invalid register '%s'", reg);
    return -1;
}

int imm_to_bin(char *imm, int min, int max)
{
    char *end;
    long long value = strtoll(imm, &end, 0); // base 0 accepts both decimal and 0x hex
    if (end == imm || *end != '\0') {
        fail("invalid immediate '%s'", imm);
    }
    if (value >= 0x80000000LL && value <= 0xFFFFFFFFLL) {
        value -= 0x100000000LL; // 32-bit negative number written in hex, e.g. 0xFFFFFFFF is -1
    }
    if (value < min || value > max) {
        fail("immediate '%s' is out of range (%d to %d)", imm, min, max);
    }
    return (int)value;
}

unsigned int R_type(int opcode, int funct3, int funct7, int rd, int rs1, int rs2)
{
    return (funct7<<25)|(rs2<<20)|(rs1<<15)|(funct3<<12)|(rd<<7)|opcode;
}

unsigned int I_type(int opcode, int funct3, int rd, int rs1, int imm)
{
    return (imm<<20)|(rs1<<15)|(funct3<<12)|(rd<<7)|opcode;
}

unsigned int S_type(int opcode, int funct3, int rs2, int rs1, int imm)
{
    int imm11_5=(imm>>5)&0x007F;
    int imm4_0=imm&0x001F;
    //printf("%d",((imm11_5<<25)|(rs2<<20)|(rs1<<15)|(funct3<<12)|opcode));
    return (imm11_5<<25)|(rs2<<20)|(rs1<<15)|(funct3<<12)|(imm4_0<<7)|opcode;
}

unsigned int B_type(int opcode, int funct3, int rs1, int rs2, int imm)
{
    unsigned int imm12 = (imm >> 12) & 0x1;
    unsigned int imm11 = (imm >> 11) & 0x1;
    unsigned int imm10_5 = (imm >> 5) & 0x3F;
    unsigned int imm4_1 = (imm >> 1) & 0xF;
    return (imm12<<31)|(imm10_5<<25)|(rs2<<20)|(rs1<<15)|(funct3<<12)|(imm4_1<<8)|(imm11<<7)|opcode;
}

unsigned int U_type(int opcode, int rd, int imm)
{
    //printf("\nInst: %d",((imm<<12)|(rd<<7)|opcode));
    return (imm<<12)|(rd<<7)|opcode;
}
unsigned int J_type(int opcode, int rd, int imm) {
    
    unsigned int imm20 = (imm >> 20) & 0x1;           
    unsigned int imm10_1 = (imm >> 1) & 0x3FF;     
    unsigned int imm11 = (imm >> 11) & 0x1; 
    unsigned int imm19_12 = (imm >> 12) & 0xFF; 
    unsigned int instruction = 0;
    instruction |= (imm20 << 31);
    instruction |= (imm19_12 << 12);
    instruction |= (imm11 << 20);
    instruction |= (imm10_1 << 21);
    instruction |= (rd << 7);
    instruction |= opcode;

    return instruction;
}

void print_binary(unsigned int instruction) {
    for (int i = 31; i >= 0; i--) {
        printf("%d", (instruction >> i) & 1);
        if (i % 4 == 0) printf(" ");
    }
    printf("\n");
}

int find_label_address(Label labels[], int *label_count, const char* name) {
    for (int i = 0; i < (*label_count); i++) {
        if (strcmp(labels[i].name, name) == 0) {
            return labels[i].address;
        }
    }
    return -1; // label not found
}

// Offset from the current instruction to a jump/branch target (a label or a plain number).
int target_offset(Label labels[], int *label_count, char* target, int address, int range) {
    int offset;
    if (isdigit((unsigned char)target[0]) || target[0] == '-') {
        offset = imm_to_bin(target, -range, range - 2);
    }
    else {
        int label_address = find_label_address(labels, label_count, target);
        if (label_address == -1) {
            fail("undefined label '%s'", target);
        }
        offset = label_address - address;
        if (offset < -range || offset > range - 2) {
            fail("label '%s' is too far away (%d bytes, allowed %d to %d)", target, offset, -range, range - 2);
        }
    }
    if (offset % 2 != 0) {
        fail("offset '%s' must be even", target);
    }
    return offset;
}

void append_label(Label labels[], int* label_count, const char* name, int address) {
    if (*label_count >= MAX_LABELS) {
        fail("too many labels (the limit is %d)", MAX_LABELS);
    }
    if (find_label_address(labels, label_count, name) != -1) {
        fail("label '%s' is already defined", name);
    }
    strncpy(labels[*label_count].name, name, MAX_LABEL_LENGTH - 1);
    labels[*label_count].name[MAX_LABEL_LENGTH - 1] = '\0';
    labels[*label_count].address = address;
    (*label_count)++;
}



int main() {

    char instruction [256];
    char tokens[MAX_TOKENS][MAX_TOKEN_LENGTH];
    int token_count;
    int address = 0;
    Instruction instr;
    Label labels[MAX_LABELS];
    int label_count=0;

    FILE *fptr;
    FILE *out;
    fptr=fopen("test.s","r");
    if (fptr == NULL)
    {
        perror("error: cannot open test.s"); // also prints the reason, e.g. "No such file or directory"
        return 1;
    }

    // First pass: record the address of every label
    while (fgets(instruction, sizeof(instruction), fptr))
    {
        line_number++;
        char *line = clean_line(instruction);
        char *colon;
        while ((colon = strchr(line, ':')) != NULL) // a line may start with several labels
        {
            *colon = '\0'; // Terminate the label name
            append_label(labels, &label_count, clean_line(line), address);
            line = clean_line(colon + 1); // an instruction may follow the label
        }
        if (*line != '\0')
        {
            address += 4;
        }
    }

    // Second pass: encode the instructions
    rewind(fptr);
    address = 0;
    line_number = 0;
    while (fgets(instruction, sizeof(instruction), fptr))
    {
        line_number++;
        char *line = clean_line(instruction);
        char *colon;
        while ((colon = strchr(line, ':')) != NULL) // skip every label on the line
        {
            line = clean_line(colon + 1);
        }
        if (*line == '\0')
        {
            continue;
        }
        tokenize(line, tokens, &token_count);
        frame(tokens, token_count, &instr);
        if (strcmp(instr.operation, "add") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x0, 0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "sub") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x0, 0x20, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "sll") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x1, 0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "slt") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x2, 0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "sltu") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x3, 0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "xor") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x4, 0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "srl") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x5, 0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "sra") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x5, 0x20, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "or") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x6, 0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation, "and") == 0)
        {
            unsigned int bin_inst = R_type(0x33, 0x7, 0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), reg_to_bin(instr.rs2));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"lw")==0)
        {
            unsigned int bin_inst=I_type(0x3,0x2, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"lb")==0)
        {
            unsigned int bin_inst=I_type(0x3,0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"lbu")==0)
        {
            unsigned int bin_inst=I_type(0x3,0x4, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"lh")==0)
        {
            unsigned int bin_inst=I_type(0x3,0x1, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"lhu")==0)
        {
            unsigned int bin_inst=I_type(0x3,0x5, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"addi")==0)
        {
            unsigned int bin_inst=I_type(0x13,0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
            // printf("%d\n",bin_inst);
        }

        else if(strcmp(instr.operation,"slli")==0)
        {
            unsigned int bin_inst=I_type(0x13,0x1, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, 0, 31));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"slti")==0)
        {
            unsigned int bin_inst=I_type(0x13,0x2, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"sltiu")==0)
        {
            unsigned int bin_inst=I_type(0x13,0x3, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"xori")==0)
        {
            unsigned int bin_inst=I_type(0x13,0x4, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"srli")==0)
        {
            unsigned int bin_inst=I_type(0x13,0x5, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, 0, 31));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"srai")==0)
        {
            // 0x400 sets bit 30 of the instruction, which separates srai from srli
            unsigned int bin_inst=I_type(0x13,0x5, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), 0x400|imm_to_bin(instr.imm, 0, 31));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"ori")==0)
        {
            unsigned int bin_inst=I_type(0x13,0x6, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"andi")==0)
        {
            unsigned int bin_inst=I_type(0x13,0x7, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"sw")==0)
        {
            unsigned int bin_inst=S_type(0x23,0x2,reg_to_bin(instr.rs2),reg_to_bin(instr.rs1),imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"sh")==0)
        {
            unsigned int bin_inst=S_type(0x23,0x1,reg_to_bin(instr.rs2),reg_to_bin(instr.rs1),imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"sb")==0)
        {
            unsigned int bin_inst=S_type(0x23,0x0,reg_to_bin(instr.rs2),reg_to_bin(instr.rs1),imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation,"lui")==0)
        {
            unsigned int bin_inst=U_type(0x37,reg_to_bin(instr.rd),imm_to_bin(instr.imm, 0, 0xFFFFF));
            print_binary(bin_inst);
        }

        else if (strcmp(instr.operation,"auipc")==0)
        {
            unsigned int bin_inst=U_type(0x17,reg_to_bin(instr.rd),imm_to_bin(instr.imm, 0, 0xFFFFF));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"jal")==0)
        {
            unsigned int bin_inst=J_type(0x6F,reg_to_bin(instr.rd), target_offset(labels, &label_count, instr.imm, address, JUMP_RANGE));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"jalr")==0)
        {
            unsigned int bin_inst=I_type(0x67,0x0, reg_to_bin(instr.rd), reg_to_bin(instr.rs1), imm_to_bin(instr.imm, -2048, 2047));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"beq")==0)
        {
            unsigned int bin_inst=B_type(0x63,0x0,reg_to_bin(instr.rs1),reg_to_bin(instr.rs2),target_offset(labels, &label_count, instr.imm, address, BRANCH_RANGE));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"bne")==0)
        {
            unsigned int bin_inst=B_type(0x63,0x1,reg_to_bin(instr.rs1),reg_to_bin(instr.rs2),target_offset(labels, &label_count, instr.imm, address, BRANCH_RANGE));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"blt")==0)
        {
            unsigned int bin_inst=B_type(0x63,0x4,reg_to_bin(instr.rs1),reg_to_bin(instr.rs2),target_offset(labels, &label_count, instr.imm, address, BRANCH_RANGE));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"bge")==0)
        {
            unsigned int bin_inst=B_type(0x63,0x5,reg_to_bin(instr.rs1),reg_to_bin(instr.rs2),target_offset(labels, &label_count, instr.imm, address, BRANCH_RANGE));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"bltu")==0)
        {
            unsigned int bin_inst=B_type(0x63,0x6,reg_to_bin(instr.rs1),reg_to_bin(instr.rs2),target_offset(labels, &label_count, instr.imm, address, BRANCH_RANGE));
            print_binary(bin_inst);
        }

        else if(strcmp(instr.operation,"bgeu")==0)
        {
            unsigned int bin_inst=B_type(0x63,0x7,reg_to_bin(instr.rs1),reg_to_bin(instr.rs2),target_offset(labels, &label_count, instr.imm, address, BRANCH_RANGE));
            print_binary(bin_inst);
        }

        else
        {
            fail("unknown instruction '%s'", instr.operation);
        }

        address += 4;
    }
    fclose(fptr);
    return 0;
}


