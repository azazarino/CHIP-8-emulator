#ifndef CHIP8_H
#define CHIP8_H

enum { CHIP8_MEMORY_SIZE = 4096 };

typedef struct {
    uint8_t memory[CHIP8_MEMORY_SIZE];
    uint8_t V[16];
    uint16_t I;
    uint16_t PC;
    uint16_t stack[16];
    uint8_t SP;
    uint8_t delay_timer;
    uint8_t sound_timer;
    unsigned short opcode;
    unsigned char gfx[64 * 32];
    unsigned char key[16];
} Chip8;


void initialize_chip8(Chip8 *chip8);
void load_program(Chip8 *chip8, const char *filename);
void emulate_cycle(Chip8 *chip8);

#endif // CHIP8_H