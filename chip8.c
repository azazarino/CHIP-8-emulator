#include "chip8.h"

#include <stdio.h>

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

int load_program(Chip8 *chip8, const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        fprintf(stderr, "Failed to open file: %s\n", filename);
        return -1;
    }

    fread(chip8->memory + 0x200, 1, CHIP8_MEMORY_SIZE - 0x200, file);
    if (ferror(file)) {
        fprintf(stderr, "Failed to read file: %s\n", filename);
        fclose(file);
        return -1;
    }
    fclose(file);
    return 0;
}

void emulate_cycle(Chip8 *chip8) {
    chip8->opcode = chip8->memory[chip8->PC] << 8 | chip8->memory[chip8->PC + 1];
    chip8->PC += 2;

    uint8_t x = (chip8->opcode & 0x0F00) >> 8;
    uint8_t y = (chip8->opcode & 0x00F0) >> 4;
    uint8_t n = chip8->opcode & 0x000F;
    uint8_t nn = chip8->opcode & 0x00FF;
    uint16_t nnn = chip8->opcode & 0x0FFF;

    switch (chip8->opcode & 0xF000) {
        case 0x0000:
            // Handle 0x00E0 and 0x00EE opcodes
            if (nn == 0xE0) {
                // Clear the display
                for (int i = 0; i < 64 * 32; ++i) {
                    chip8->gfx[i] = 0;
                }
            } else if (chip8->opcode == 0x00EE) {
                // Return from subroutine
                chip8->SP--;
                chip8->PC = chip8->stack[chip8->SP];
            }
            break;
        case 0x1000:
            // Jump to address NNN
            chip8->PC = nnn;
            break;
        case 0x2000:
            // Call subroutine at NNN
            break;
        case 0x6000:
            chip8->V[x] = nn; // Set VX to NN
            break;
        case 0x7000: 
            chip8->V[x] += nn; // Add NN to VX
            break;
        case 0xA000:
            chip8->I = nnn; // Set I to the address NNN
            break;
        case 0xD000: {
            // Draw sprite at (VX, VY) with width 8 pixels and height N
            uint8_t X = chip8->V[x] % 64;
            uint8_t Y = chip8->V[y] % 32;
            chip8->V[0xF] = 0; // Reset VF (collision flag)
            for (int row = 0; row < n; ++row) {
                if (chip8->I + row >= CHIP8_MEMORY_SIZE) {
                    break;
                }
                uint8_t sprite_byte = chip8->memory[chip8->I + row];
                for (int col = 0; col < 8; ++col) {
                    if ((sprite_byte & (0x80 >> col)) != 0) {
                        uint8_t pixel_x = (X + col) % 64;
                        uint8_t pixel_y = (Y + row) % 32;
                        uint16_t pixel_index = pixel_x + (pixel_y * 64);
                        if (chip8->gfx[pixel_index] == 1) {
                            chip8->V[0xF] = 1;
                        }
                        chip8->gfx[pixel_index] ^= 1;
                    }
                }
            }
            break;
        }
        // Add more cases for other opcodes as needed
        default:
            printf("Unknown opcode: 0x%04X\n", chip8->opcode);
            break;
    }

    // TODO: Implement the actual emulation logic based on the opcode
    // For now, we'll just print the opcode
    printf("Executing opcode: 0x%04X\n", chip8->opcode);
}
