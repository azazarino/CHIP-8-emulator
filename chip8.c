#include "chip8.h"

void initialize_chip8(Chip8 *chip8) {
    chip8->PC = 0x200; // Program counter starts at 0x200
    chip8->I = 0;      // Reset index register
    chip8->SP = 0;     // Reset stack pointer
    chip8->delay_timer = 0;
    chip8->sound_timer = 0;
    chip8->opcode = 0; // Reset current opcode

    // Clear display and keys
    for (int i = 0; i < 64 * 32; ++i) {
        chip8->gfx[i] = 0;
    }
    for (int i = 0; i < 16; ++i) {
        chip8->key[i] = 0;
    }
}

void load_program(Chip8 *chip8, const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        fprintf(stderr, "Failed to open file: %s\n", filename);
        return;
    }

    fread(chip8->memory + 0x200, 1, CHIP8_MEMORY_SIZE - 0x200, file);
    fclose(file);
}

void emulate_cycle(Chip8 *chip8) {
    chip8->opcode = chip8->memory[chip8->PC] << 8 | chip8->memory[chip8->PC + 1];
    chip8->PC += 2;

    // TODO: Implement the actual emulation logic based on the opcode
    // For now, we'll just print the opcode
    printf("Executing opcode: 0x%04X\n", chip8->opcode);
}
