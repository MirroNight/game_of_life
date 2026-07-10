#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <inttypes.h>
#include <sys/random.h>
#include "pcg_variants.h"
#include "raylib.h"

// use `bear -- make` to generates `compile_commands.json` so clangd will be happy
// clang game_of_life.c -O3 -I../external/pcgrandom/include ../external/pcgrandom/lib/libpcg_random.a -I../external/raylib/include ../external/raylib/lib/libraylib.a -o ../bin/game_of_life
// NOTE: must run on wsl natively, do not run in MobaXterm, if already started MobaXterm before, must restart WSL

#define CELL_ALIVE "██"
#define CELL_DEAD  "  "
#define DELAY 0
#define EOT 100

size_t world_width  = 40;
size_t world_height = 40;
uint32_t rule[2][9] = {
    {0,   0, 0, 1, 0,   0, 0, 0, 0}, // cell is dead (Born)
    {0,   0, 1, 1, 0,   0, 0, 0, 0}  // cell is alive (Survive)
};

/*
 * 0 1 2
 * 3 x 4
 * 5 6 7
 * 
 * > 7 6 5
 * > 4 - 3
 * > 2 1 0
 */

typedef struct cell {
    uint32_t state;
} Cell;


int display_gen(size_t row, size_t col, Cell world[*][*]);
int init_world_random_bit(size_t row, size_t col, Cell world[*][*]);
int init_world_random_int(size_t row, size_t col, Cell world[row][col], double density);
int get_next_gen(size_t row, size_t col, Cell world[*][*]);
int map_alive_neighbors(size_t row, size_t col, Cell world[*][*]);
int apply_world(size_t row, size_t col, Cell world[*][*]);


int main(int argc, char **argv) {
    assert(world_width > 2);
    assert(world_height > 2);

    // init arr[height][width]
    int alive_cell_cnt;
    Cell (*world)[world_width] = NULL;
    Cell (*neighbors)[world_width] = NULL;
    world = calloc(world_height, sizeof(*world));
    neighbors = calloc(world_height, sizeof(*neighbors));
    if (world == NULL || neighbors == NULL) goto cleanup;


    alive_cell_cnt = init_world_random_int(world_height, world_width, world, 0.2);
    printf("\nGen:%16d\tCnt:%16d\n", 0, alive_cell_cnt);
    display_gen(world_height, world_width, world);

    for (int gen = 0; gen < EOT; gen++) {
        alive_cell_cnt = get_next_gen(world_height, world_width, world);
        printf("\nGen:%16d\tCnt:%16d\n", gen + 1, alive_cell_cnt);
        display_gen(world_height, world_width, world);
    }

    free(world);
    free(neighbors);

    return 0;

cleanup:
    free(neighbors);
    free(world);

    return 1;
}

int init_world_random_bit(size_t row, size_t col, Cell world[row][col]){
    pcg128_t seed_buff;
    pcg64_random_t pcg64_state;
    ssize_t rand_len = getrandom((void*) &seed_buff, sizeof(seed_buff), 0);
    pcg64_srandom_r(&pcg64_state, seed_buff, 0x0fbadbed);
    int alive_cell_count = 0;

    for (size_t i = 0; i < world_height; i++) {
        size_t j = 0;

        uint64_t num = pcg64_random_r(&pcg64_state);
        for (; j < world_width % (sizeof(uint64_t) * 8); j++) {
            world[i][j].state = (uint32_t) (num >> j) & 1;
            alive_cell_count += world[i][j].state;
        }

        for (; j < world_width; j += sizeof(uint64_t) * 8) {
            num = pcg64_random_r(&pcg64_state);
            for (size_t k = 0; k < sizeof(uint64_t) * 8; k++){
                world[i][j+k].state = (uint32_t) (num >> k) & 1;
                alive_cell_count += world[i][j].state;
            }
        }
    }
    return alive_cell_count;
}

int init_world_random_int(size_t row, size_t col, Cell world[row][col], double density){
    assert(density >= 0);
    assert(density < 1);
    pcg128_t seed_buff;
    pcg64_random_t pcg64_state;
    ssize_t rand_len = getrandom((void*) &seed_buff, sizeof(seed_buff), 0);
    pcg64_srandom_r(&pcg64_state, seed_buff, 0x0fbadbed);
    int alive_cell_count = 0;
    uint64_t threshold = (uint64_t) (density * 18446744073709551616.0);

    for (size_t i = 0; i < world_height; i++) {
        for (size_t j = 0; j < world_width; j ++) {
            if (pcg64_random_r(&pcg64_state) < threshold) {
                world[i][j].state = 1;
                alive_cell_count += world[i][j].state;
            }
        }
    }
    return alive_cell_count;
}

int display_gen(size_t row, size_t col, Cell world[row][col]) {
    for (size_t i = 0; i < row; i++) {
        for (size_t j = 0; j < col; j++) {
            printf("%s", world[i][j].state ? CELL_ALIVE : CELL_DEAD);
        }
        printf("\n");
    }
    return 0;
}

int get_next_gen(size_t row, size_t col, Cell world[row][col]) {
    map_alive_neighbors(row, col, world);
    return apply_world(row, col, world);
}

int map_alive_neighbors(size_t row, size_t col, Cell world[row][col]) {
    assert(world_width > 3);
    assert(world_height > 3);
    size_t i = 0, j = 0;

    // process first row
    // i == 0, j == 0
    if (world[i][j].state & 1) {
        world[i  ][j+1].state |= 0x020;
        world[i+1][j  ].state |= 0x080;
        world[i+1][j+1].state |= 0x100;
    }
    // i == 0, 0 < j < col - 1
    for (j = 1; j < col - 1; j++) {
        if (world[i][j].state & 1) {
            world[i  ][j-1].state |= 0x010;
            world[i  ][j+1].state |= 0x020;
            world[i+1][j-1].state |= 0x040;
            world[i+1][j  ].state |= 0x080;
            world[i+1][j+1].state |= 0x100;
        }
    }
    // i == 0, j == col -1
    if (world[i][j].state & 1) {
        world[i  ][j-1].state |= 0x010;
        world[i+1][j-1].state |= 0x040;
        world[i+1][j  ].state |= 0x080;
    }

    // process middle rows
    // 0 < i < row - 1
    for (i = 1; i < row - 1; i++) {
        j = 0;
        if (world[i][j].state & 1) {
            world[i-1][j  ].state |= 0x004;
            world[i-1][j+1].state |= 0x008;
            world[i  ][j+1].state |= 0x020;
            world[i+1][j  ].state |= 0x080;
            world[i+1][j+1].state |= 0x100;
        }
        // 0 < j < col - 1
        for (j = 1; j < col - 1; j++) {
            if (world[i][j].state & 1) {
                world[i-1][j-1].state |= 0x002; // 0b0'0000'0010
                world[i-1][j  ].state |= 0x004; // 0b0'0000'0100
                world[i-1][j+1].state |= 0x008; // 0b0'0000'1000
                world[i  ][j-1].state |= 0x010; // 0b0'0001'0000
                world[i  ][j+1].state |= 0x020; // 0b0'0010'0000
                world[i+1][j-1].state |= 0x040; // 0b0'0100'0000
                world[i+1][j  ].state |= 0x080; // 0b0'1000'0000
                world[i+1][j+1].state |= 0x100; // 0b1'0000'0000
            }
        }
        // j == col - 1
        if (world[i][j].state & 1) {
            world[i-1][j-1].state |= 0x002;
            world[i-1][j  ].state |= 0x004;
            world[i  ][j-1].state |= 0x010;
            world[i+1][j-1].state |= 0x040;
            world[i+1][j  ].state |= 0x080;
        }
    }

    // process last row
    // i == row - 1, j == 0
    j = 0;
    if (world[i][j].state & 1) {
        world[i-1][j  ].state |= 0x004;
        world[i-1][j+1].state |= 0x008;
        world[i  ][j+1].state |= 0x020;
    }
    // i == row - 1, 0 < j < col - 1
    for (j = 1; j < col - 1; j++) {
        if (world[i][j].state & 1) {
            world[i-1][j-1].state |= 0x002;
            world[i-1][j  ].state |= 0x004;
            world[i-1][j+1].state |= 0x008;
            world[i  ][j-1].state |= 0x010;
            world[i  ][j+1].state |= 0x020;
        }
    }
    // i == row - 1, j == col - 1
    if (world[i][j].state & 1) {
        world[i-1][j-1].state |= 0x002;
        world[i-1][j  ].state |= 0x004;
        world[i  ][j-1].state |= 0x010;
    }
    return 0;
}

int apply_world(size_t row, size_t col, Cell world[row][col]) {
    /*
     * 0xffff'ffff -> uint32_t state
     * 0x0000'0001 >>  0 : alive/dead (0~1)
     * 0x0000'01fe >>  1 : neighbor
     * 0xffff'f000 >> 12 : age (0~1048575)
     */
    int alive_cell = 0;
    for (size_t i = 0; i < row; i++) {
        for (size_t j = 0; j < col; j++) {
            uint32_t next = rule[world[i][j].state & 1][__builtin_popcount(world[i][j].state & 0x1fe)];
            uint32_t age = world[i][j].state >> 12;
            if (next) {
                age = (age ^ 0xfffff) ? age + 1 : age;
                alive_cell++;
            } else {
                age = 0;
            }
            world[i][j].state = (age << 12) | next;
        }
    }
    return alive_cell;
}
