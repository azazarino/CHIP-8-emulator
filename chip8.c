#include "chip8.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FONTSET_SIZE 80

const unsigned char fontset[FONTSET_SIZE] = {
	0xF0, 0x90, 0x90, 0x90, 0xF0,		// 0
	0x20, 0x60, 0x20, 0x20, 0x70,		// 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0,		// 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0,		// 3
	0x90, 0x90, 0xF0, 0x10, 0x10,		// 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0,		// 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0,		// 6
	0xF0, 0x10, 0x20, 0x40, 0x40,		// 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0,		// 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0,		// 9
	0xF0, 0x90, 0xF0, 0x90, 0x90,		// A
	0xE0, 0x90, 0xE0, 0x90, 0xE0,		// B
	0xF0, 0x80, 0x80, 0x80, 0xF0,		// C
	0xE0, 0x90, 0x90, 0x90, 0xE0,		// D
	0xF0, 0x80, 0xF0, 0x80, 0xF0,		// E
	0xF0, 0x80, 0xF0, 0x80, 0x80		// F
};

static int memory_range_is_valid(uint16_t address, size_t length) {
    return address <= CHIP8_MEMORY_SIZE &&
           length <= (size_t)CHIP8_MEMORY_SIZE - address;
}

void initialize_chip8(Chip8 *chip8) {
    memset(chip8, 0, sizeof(*chip8));
    chip8->PC = 0x200; // Program counter starts at 0x200
    memcpy(chip8->memory + 0x50, fontset, FONTSET_SIZE);
}

int load_program(Chip8 *chip8, const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        fprintf(stderr, "Failed to open file: %s\n", filename);
        return -1;
    }

    size_t bytes_read = fread(
        chip8->memory + 0x200,
        1,
        CHIP8_MEMORY_SIZE - 0x200,
        file
    );
    if (ferror(file)) {
        fprintf(stderr, "Failed to read file: %s\n", filename);
        fclose(file);
        return -1;
    }
    if (bytes_read == CHIP8_MEMORY_SIZE - 0x200) {
        int extra_byte = fgetc(file);
        if (extra_byte != EOF) {
            fprintf(stderr, "ROM is too large to fit in memory: %s\n", filename);
            fclose(file);
            return -1;
        }
        if (ferror(file)) {
            fprintf(stderr, "Failed to read file: %s\n", filename);
            fclose(file);
            return -1;
        }
    }
    fclose(file);
    return 0;
}

void emulate_cycle(Chip8 *chip8) {
    if (!memory_range_is_valid(chip8->PC, 2)) {
        fprintf(stderr, "Program counter out of bounds: 0x%04X\n", chip8->PC);
        return;
    }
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
                if (chip8->SP == 0 || chip8->SP > 16) {
                    fprintf(stderr, "Cannot return with invalid stack pointer: %u\n", (unsigned)chip8->SP);
                    break;
                }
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
            if (chip8->SP >= 16) {
                fprintf(stderr, "Cannot call subroutine: stack is full\n");
                break;
            }
            chip8->stack[chip8->SP] = chip8->PC;
            chip8->SP++;
            chip8->PC = nnn;
            break;
        case 0x3000:
            // Skip next instruction if VX equals NN
            if (chip8->V[x] == nn) {
                chip8->PC += 2;
            }
            break;
        case 0x4000:
            // Skip next instruction if VX does not equal NN
            if (chip8->V[x] != nn) {
                chip8->PC += 2;
            }
            break;
        case 0x5000:
            // Skip next instruction if VX equals VY
            if (n == 0 && chip8->V[x] == chip8->V[y]) {
                chip8->PC += 2;
            } else if (n != 0) {
                fprintf(stderr, "Unknown opcode: 0x%04X\n", chip8->opcode);
            }
            break;
        case 0x6000:
            chip8->V[x] = nn; // Set VX to NN
            break;
        case 0x7000: 
            chip8->V[x] += nn; // Add NN to VX
            break;
        case 0x8000:{
            //logical and arithmetic operations between VX and VY
            switch (n) {
                case 0x0:
                    chip8->V[x] = chip8->V[y]; // Set VX to VY
                    break;
                case 0x1:
                    chip8->V[x] |= chip8->V[y]; // Set VX to VX OR VY
                    break;
                case 0x2:
                    chip8->V[x] &= chip8->V[y]; // Set VX to VX AND VY
                    break;
                case 0x3:
                    chip8->V[x] ^= chip8->V[y]; // Set VX to VX XOR VY
                    break;
                case 0x4: {
                    uint16_t sum = chip8->V[x] + chip8->V[y];
                    chip8->V[0xF] = (sum > 255) ? 1 : 0; // Set VF to 1 if there's a carry
                    chip8->V[x] = sum & 0xFF; // Store the result in VX
                    break;
                }
                case 0x5:
                    chip8->V[0xF] = chip8->V[x] >= chip8->V[y];
                    chip8->V[x] -= chip8->V[y]; // Subtract VY from VX
                    break;
                case 0x6:
                    chip8->V[0xF] = chip8->V[x] & 0x1; // Set VF to the least significant bit of VX
                    chip8->V[x] >>= 1; // Shift VX right by 1
                    break;
                case 0x7:
                    chip8->V[0xF] = chip8->V[y] >= chip8->V[x];
                    chip8->V[x] = chip8->V[y] - chip8->V[x]; // Set VX to VY minus VX
                    break;
                case 0xE:
                    chip8->V[0xF] = (chip8->V[x] & 0x80) ? 1 : 0; // Set VF to the most significant bit of VX
                    chip8->V[x] <<= 1; // Shift VX left by 1
                    break;
                default:
                    printf("Unknown opcode: 0x%04X\n", chip8->opcode);
                    break;
            }
            break;
        }
        case 0x9000:
            // Skip next instruction if VX does not equal VY
            if (n == 0 && chip8->V[x] != chip8->V[y]) {
                chip8->PC += 2;
            } else if (n != 0) {
                fprintf(stderr, "Unknown opcode: 0x%04X\n", chip8->opcode);
            }
            break;
        case 0xA000:
            chip8->I = nnn; // Set I to the address NNN
            break;
        case 0xB000:
            chip8->PC = nnn + chip8->V[0]; // Jump to address NNN plus V0
            break;
        case 0xC000:
            chip8->V[x] = (rand() % 256) & nn; // Set VX to a random number AND NN
            break;
        case 0xD000: {
            // Draw sprite at (VX, VY) with width 8 pixels and height N
            if (n != 0 && !memory_range_is_valid(chip8->I, n)) {
                fprintf(stderr, "Sprite address out of bounds: 0x%04X\n", chip8->I);
                break;
            }
            uint8_t X = chip8->V[x] % 64;
            uint8_t Y = chip8->V[y] % 32;
            chip8->V[0xF] = 0; // Reset VF (collision flag)
            for (int row = 0; row < n; ++row) {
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
        case 0xE000:{
            if (nn == 0x9E) {
                // Skip next instruction if key with the value of VX is pressed
                if (chip8->V[x] >= 16) {
                    fprintf(stderr, "Invalid CHIP-8 key: 0x%02X\n", (unsigned)chip8->V[x]);
                    break;
                }
                if (chip8->key[chip8->V[x]] != 0) {
                    chip8->PC += 2;
                }
            } else if (nn == 0xA1) {
                // Skip next instruction if key with the value of VX is not pressed
                if (chip8->V[x] >= 16) {
                    fprintf(stderr, "Invalid CHIP-8 key: 0x%02X\n", (unsigned)chip8->V[x]);
                    break;
                }
                if (chip8->key[chip8->V[x]] == 0) {
                    chip8->PC += 2;
                }
            } else {
                fprintf(stderr, "Unknown opcode: 0x%04X\n", chip8->opcode);
            }
            break;
        }
        case 0xF000:{
            switch (nn) {
                case 0x07:
                    chip8->V[x] = chip8->delay_timer; // Set VX to the
                    break;
                case 0x15:
                    chip8->delay_timer = chip8->V[x]; // Set delay timer to VX
                    break;
                case 0x18:
                    chip8->sound_timer = chip8->V[x]; // Set sound timer to VX
                    break;
                case 0x1E: {
                    uint32_t sum = (uint32_t)chip8->I + chip8->V[x];
                    chip8->V[0xF] = (sum > 0xFFF) ? 1 : 0; // Set VF to 1 if there's a carry
                    chip8->I = sum & 0xFFF; // Store the result in I
                    break;
                }
                case 0x0A: {
                    // Wait for a key press and store the value of the key in VX
                    int key_pressed = 0;
                    for (int i = 0; i < 16; ++i) {
                        if (chip8->key[i] != 0) {
                            chip8->V[x] = i;
                            key_pressed = 1;
                            break;
                        }
                    }
                    if (!key_pressed) {
                        chip8->PC -= 2; // Repeat this instruction until a key is pressed
                    }
                    break;
                }
                case 0x29:
                    // Set I to the location of the sprite for the character in VX
                    chip8->I = 0x50 + chip8->V[x] * 5; // Each character is 5 bytes long
                    break;
                case 0x33:{
                    // Store the binary-coded decimal representation of VX in memory locations I, I+1, and I+2
                    if (!memory_range_is_valid(chip8->I, 3)) {
                        fprintf(stderr, "BCD destination out of bounds: 0x%04X\n", chip8->I);
                        break;
                    }
                    uint8_t value = chip8->V[x];
                    chip8->memory[chip8->I] = value / 100; // Hundreds
                    chip8->memory[chip8->I + 1] = (value / 10) % 10; // Tens
                    chip8->memory[chip8->I + 2] = value % 10; // Ones
                    break;
                }
                case 0x55:
                    // Store registers V0 through VX in memory starting at location I
                    if (!memory_range_is_valid(chip8->I, x + 1)) {
                        fprintf(stderr, "Register store destination out of bounds: 0x%04X\n", chip8->I);
                        break;
                    }
                    for (int i = 0; i <= x; ++i) {
                        chip8->memory[chip8->I + i] = chip8->V[i];
                    }
                    break;
                case 0x65:
                    // Read registers V0 through VX from memory starting at location I
                    if (!memory_range_is_valid(chip8->I, x + 1)) {
                        fprintf(stderr, "Register load source out of bounds: 0x%04X\n", chip8->I);
                        break;
                    }
                    for (int i = 0; i <= x; ++i) {
                        chip8->V[i] = chip8->memory[chip8->I + i];
                    }
                    break;
                default:
                    printf("Unknown opcode: 0x%04X\n", chip8->opcode);
                    break;
            }
            break;
        }
        default:
            printf("Unknown opcode: 0x%04X\n", chip8->opcode);
            break;
    }

}

void chip8_tick_timers(Chip8 *chip8) {
    if (chip8->delay_timer > 0) {
        chip8->delay_timer--;
    }
    if (chip8->sound_timer > 0) {
        chip8->sound_timer--;
    }
}
