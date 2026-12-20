# RISC-V Assembler

A two-pass assembler for the RV32I base instruction set, written in C. It reads RISC-V assembly from `test.s` and prints the 32-bit machine code for each instruction in binary.

## Build and run

```
cd src
gcc -o assembler main.c
./assembler
```

The assembler reads `test.s` from the folder it is run in.

## Example

`test.s`:

```asm
# count down from 5
        addi t0, zero, 5
loop:   addi t0, t0, -1
        bne  t0, zero, loop
        sw   t0, 0(sp)
```

Output:

```
0000 0000 0101 0000 0000 0010 1001 0011
1111 1111 1111 0010 1000 0010 1001 0011
1111 1110 0000 0010 1001 1110 1110 0011
0000 0000 0101 0001 0010 0000 0010 0011
```

## Supported instructions

| Type | Instructions |
|---|---|
| Register | `add` `sub` `sll` `slt` `sltu` `xor` `srl` `sra` `or` `and` |
| Immediate | `addi` `slti` `sltiu` `xori` `ori` `andi` `slli` `srli` `srai` |
| Load | `lb` `lh` `lw` `lbu` `lhu` |
| Store | `sb` `sh` `sw` |
| Branch | `beq` `bne` `blt` `bge` `bltu` `bgeu` |
| Jump | `jal` `jalr` |
| Upper immediate | `lui` `auipc` |

`ecall`, `ebreak`, `fence`, pseudo-instructions such as `li`, `mv` and `j`, and directives such as `.text` are not supported.

## Syntax

- **Registers:** `x0`–`x31` or their ABI names (`zero`, `ra`, `sp`, `gp`, `tp`, `t0`–`t6`, `s0`–`s11`, `fp`, `a0`–`a7`).
- **Immediates:** decimal or hex, such as `-4` or `0x7FF`.
- **Memory operands:** `offset(register)`, such as `lw a0, 8(sp)`. `jalr` also accepts `jalr rd, rs1, offset`.
- **Labels:** end with `:` and can be on their own line or before an instruction. Branches and `jal` take a label or a numeric byte offset.
- **Comments:** start with `#`.

## Errors

The assembler stops at the first error and reports its line, for example:

```
line 1: error: 'add' needs 3 operands, but got 2
```

It checks for unknown instructions, invalid registers, wrong operand counts, out-of-range immediates, branch targets that are too far away, and undefined or duplicate labels.
