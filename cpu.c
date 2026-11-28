#include <stdio.h>
#include <stdlib.h>

typedef unsigned char byte_t;
typedef unsigned short int word_t;

typedef struct CPU
{
    byte_t memory[256];
    word_t V[16];
    byte_t PC;
} cpu_t;

byte_t fetch_memory(cpu_t *cpu, byte_t location)
{
    return cpu->memory[location];
}

byte_t advance(cpu_t *cpu)
{
    byte_t instruction = fetch_memory(cpu, cpu->PC);
    cpu->PC++;
    return instruction;
}

typedef struct InstructionData
{
    byte_t prefix;
    byte_t flags;

    byte_t opcode;
    byte_t operand_1;
    byte_t operand_2;
    byte_t operand_3;

    byte_t op1_imm;
    byte_t op2_imm;
    byte_t op3_imm;
} instruction_data_t;

instruction_data_t *get_instruction_data(cpu_t *cpu, byte_t byte)
{
    instruction_data_t *data =
        (instruction_data_t *)malloc(sizeof(instruction_data_t));

    data->prefix = byte & 0xF0;
    data->flags = byte & 0x0F;

    data->opcode = fetch_memory(cpu, cpu->PC);
    data->operand_1 = fetch_memory(cpu, cpu->PC + 1);
    data->operand_2 = fetch_memory(cpu, cpu->PC + 2);
    data->operand_3 = fetch_memory(cpu, cpu->PC + 3);

    data->op1_imm = (data->flags) & 1;
    data->op2_imm = (data->flags >> 1) & 1;
    data->op3_imm = (data->flags >> 2) & 1;

    return data;
}

word_t interpret_op_imm(cpu_t *cpu, byte_t low_nibble, byte_t is_imm)
{
    if (is_imm)
    {
        return low_nibble;
    }

    return cpu->V[low_nibble & 0x0F];
}

#define PRF_DATA 0xA0
#define PRF_ARTM 0xB0
#define PRF_CTRL 0xC0
#define PRF_LOGC 0xD0
#define HALT 0xFF

#define INST_MOV 0x1
#define INST_STR 0x2
#define INST_LDR 0x3

#define INST_ADD 0x1
#define INST_SUB 0x2
#define INST_MUL 0x3
#define INST_DIV 0x4
#define INST_MOD 0x5
#define INST_INC 0x6
#define INST_DEC 0x7

#define INST_JMP 0x1

#define INST_AND 0x1
#define INST_OR 0x2
#define INST_XOR 0x3
#define INST_NOT 0x4

void execute(cpu_t *cpu)
{
    while (1)
    {
        byte_t byte = advance(cpu);
        if (byte == HALT)
            break;

        instruction_data_t *data = get_instruction_data(cpu, byte);

        switch (data->prefix)
        {
        case PRF_DATA:
        {
            switch (data->opcode)
            {
            case INST_MOV:
            {
                word_t val =
                    interpret_op_imm(cpu, data->operand_2, data->op2_imm);
                cpu->V[data->operand_1 & 0x0F] = val;
                cpu->PC += 3;
                break;
            }

            case INST_STR:
            {
                byte_t val = cpu->V[data->operand_2 & 0x0F];
                byte_t addr = data->operand_1;
                cpu->memory[addr] = val;
                cpu->PC += 3;
                break;
            }

            case INST_LDR:
            {
                cpu->V[data->operand_1 & 0x0F] = cpu->memory[data->operand_1];
                cpu->PC += 3;
                break;
            }
            }
            break;
        }

        case PRF_ARTM:
        {
            switch (data->opcode)
            {
            case INST_ADD:
            {
                word_t val1 =
                    interpret_op_imm(cpu, data->operand_2, data->op2_imm);
                word_t val2 =
                    interpret_op_imm(cpu, data->operand_3, data->op3_imm);
                cpu->V[data->operand_1 & 0x0F] = val1 + val2;
                cpu->PC += 4;
                break;
            }

            case INST_SUB:
            {
                word_t val1 =
                    interpret_op_imm(cpu, data->operand_2, data->op2_imm);
                word_t val2 =
                    interpret_op_imm(cpu, data->operand_3, data->op3_imm);
                cpu->V[data->operand_1 & 0x0F] = val1 - val2;
                cpu->PC += 4;
                break;
            }

            case INST_MUL:
            {
                word_t val1 =
                    interpret_op_imm(cpu, data->operand_2, data->op2_imm);
                word_t val2 =
                    interpret_op_imm(cpu, data->operand_3, data->op3_imm);
                cpu->V[data->operand_1 & 0x0F] = val1 * val2;
                cpu->PC += 4;
                break;
            }

            case INST_DIV:
            {
                word_t val1 =
                    interpret_op_imm(cpu, data->operand_2, data->op2_imm);
                word_t val2 =
                    interpret_op_imm(cpu, data->operand_3, data->op3_imm);
                cpu->V[data->operand_1 & 0x0F] = val1 / val2;
                cpu->PC += 4;
                break;
            }

            case INST_MOD:
            {
                word_t val1 =
                    interpret_op_imm(cpu, data->operand_2, data->op2_imm);
                word_t val2 =
                    interpret_op_imm(cpu, data->operand_3, data->op3_imm);
                cpu->V[data->operand_1 & 0x0F] = val1 % val2;
                cpu->PC += 4;
                break;
            }

            case INST_INC:
            {
                byte_t val = cpu->V[data->operand_1 & 0x0F];
                if (val == 0xFF)
                {
                    cpu->V[data->operand_1 & 0x0F] = 0x00;
                }
                else
                {
                    cpu->V[data->operand_1 & 0x0F]++;
                }
                cpu->PC += 2;
                break;
            }

            case INST_DEC:
            {
                byte_t val = cpu->V[data->operand_1 & 0x0F];
                if (val == 0x00)
                {
                    cpu->V[data->operand_1 & 0x0F] = 0xFF;
                }
                else
                {
                    cpu->V[data->operand_1 & 0x0F]--;
                }
                cpu->PC += 2;
                break;
            }
            }
            break;
        }

        case PRF_CTRL:
        {
            printf("control flow instructions\n");
            break;
        }

        case PRF_LOGC:
        {
            switch (data->opcode)
            {

            // mov v0, $0x7
            // mov v1, $0x4
            // and v1, v0
            case INST_AND:
            {
                byte_t val1 = cpu->V[data->operand_1];
                byte_t val2 = interpret_op_imm(cpu, data->operand_2, data->op2_imm);
                cpu->V[data->operand_1] = val1 & val2;
                break;
            }
            break;
            }
        }

        default:
        {
            printf("Unknown instruction: %.2X at memory %.2X\n", byte, cpu->PC);
            return;
        }
        }

        free(data);
    }
}

int main(void)
{
    cpu_t c = {0};

    c.memory[0x00] = 0xA2;
    c.memory[0x01] = INST_MOV;
    c.memory[0x02] = 0x01;
    c.memory[0x03] = 0x01;

    c.memory[0x04] = 0xB6;
    c.memory[0x05] = INST_ADD;
    c.memory[0x06] = 0x01;
    c.memory[0x07] = 0x05;
    c.memory[0x08] = 0x06;

    c.memory[0x09] = HALT;

    printf("\n");

    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < 16; j++)
        {
            printf("%.2X ", c.memory[j + i * 16]);
        }
        printf("\n");
    }

    for (int i = 0; i < 47; i++)
        printf("-");
    printf("\n");

    execute(&c);

    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < 16; j++)
        {
            printf("%.2X ", c.memory[j + i * 16]);
        }
        printf("\n");
    }

    for (int i = 0; i < 47; i++)
        printf("-");
    printf("\n");
    for (int i = 0; i < 16; i++)
    {
        printf("%.2X ", c.V[i]);
    }
    printf("\n");

    for (int i = 0; i < 47; i++)
        printf("-");

    printf("\n\n");

    return 0;
}
