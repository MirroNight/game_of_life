#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <stddef.h>
#include <inttypes.h>
#include <sys/random.h>
#include "pcg_variants.h"
#include "raylib.h"

// use `bear -- make` to generates `compile_commands.json` so clangd will be happy
// clang game_of_life.c -O3 -I../external/pcgrandom/include -L../external/pcgrandom/lib/ -lpcg_random -I../external/raylib/include -L../external/raylib/lib -lraylib -lm -lpthread -ldl -lrt -lX11 -o ../bin/game_of_life
// NOTE: must run on wsl natively, do not run in MobaXterm, if already started MobaXterm before, must restart WSL

#define CELL_ALIVE "██"
#define CELL_DEAD  "  "
#define DELAY 0
#define EOT 100

// window constants
const uint32_t screen_width = 800;
const uint32_t screen_height = 450;
const uint32_t image_width = 800;
const uint32_t image_height = image_width / 2;

// rule bottons
const uint32_t draw_rule_start_x = 10;
const uint32_t draw_rule_start_y = 10;
const uint32_t draw_rule_spacing = 15;
const uint32_t draw_rule_size = draw_rule_spacing - 1;

// pause botton
const uint32_t pause_botton_x = draw_rule_start_x + draw_rule_spacing * 9;
const uint32_t pause_botton_y = draw_rule_start_y;
const uint32_t pause_botton_size = draw_rule_spacing * 2;
const uint32_t pause_botton_inner_size = pause_botton_size - 3;

// botton sizes
const uint32_t botton_size_x = 42;
const uint32_t botton_size_y = 42;

// game of life
const uint32_t frames_pre_gen = 1;
const size_t world_width  = 40;
const size_t world_height = 40;
uint32_t rule[2][9] = {
    {0,   0, 0, 1, 0,   0, 0, 0, 0}, // cell is dead (Born)
    {0,   0, 1, 1, 0,   0, 0, 0, 0}  // cell is alive (Survive)
};

// cell params
const uint32_t dim_x = (screen_width - draw_rule_start_x - draw_rule_spacing * 2) / world_width;
const uint32_t dim_y = (screen_height - draw_rule_start_y - draw_rule_spacing * 2) / world_height;
const uint32_t cell_start_x = 0 + draw_rule_start_x;
const uint32_t cell_start_y = 0 + draw_rule_start_y + draw_rule_spacing * 2;
const uint32_t cell_size = (dim_x <= dim_y) ? dim_x : dim_y;
// init colors
Color colors[20];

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


Color color_from_hue(float h);
int init_colors(Color colors[20]);
int display_gen(Image *image, size_t row, size_t col, Cell world[*][*]);
int init_world_random_bit(size_t row, size_t col, Cell world[*][*]);
int init_world_random_int(size_t row, size_t col, Cell world[row][col], double density);
int get_next_gen(size_t row, size_t col, Cell world[*][*]);
int map_alive_neighbors(size_t row, size_t col, Cell world[*][*]);
int apply_world(size_t row, size_t col, Cell world[*][*]);


int main(int argc, char **argv) {
    assert(world_width > 2);
    assert(world_height > 2);

    // init colors
    init_colors(colors);

    // init arr[height][width]
    int alive_cell_cnt;
    Cell (*world)[world_width] = NULL;
    Cell (*neighbors)[world_width] = NULL;
    world = calloc(world_height, sizeof(*world));
    neighbors = calloc(world_height, sizeof(*neighbors));
    if (world == NULL || neighbors == NULL) goto cleanup;

    // init window
    uint32_t pause = 0;
    uint32_t frame_cnt = 0;
    InitWindow(screen_width, screen_height, "game of life");
    Image image = GenImageColor(image_width, image_height, RAYWHITE);
    Texture2D texture = LoadTextureFromImage(image);
    SetTargetFPS(60);

    alive_cell_cnt = init_world_random_int(world_height, world_width, world, 0.2);
    //printf("\nGen:%16d\tCnt:%16d\n", 0, alive_cell_cnt);
    if (!WindowShouldClose()) goto entry_point;
    // display_gen(&image, world_height, world_width, world);

    while (!WindowShouldClose()) {
        // get next gen
        if (!pause && frame_cnt == frames_pre_gen) {
            alive_cell_cnt = get_next_gen(world_height, world_width, world);
        }
        if (frame_cnt > frames_pre_gen) {
            frame_cnt = 0;
        }

        entry_point:

        // handle mouse
        const Vector2 mouse = GetMousePosition();
        int32_t mouse_in_cell = -1;  // -1: outside any botton;  0-8: B0-8;  9-17: S0-8

        // check mouse in rule cells
        for (int32_t i = 0; i < 18; i++) {
            const uint32_t cell_x = draw_rule_start_x + draw_rule_spacing * (i % 9);
            const uint32_t cell_y = draw_rule_start_y + draw_rule_spacing * (i < 9 ? 0 : 1);
            if ((mouse.x >= cell_x) && (mouse.x <= cell_x + draw_rule_size) &&
                (mouse.y >= cell_y) && (mouse.y <= cell_y + draw_rule_size)
            ) {
                mouse_in_cell = i;
                break;
            }
        }

        // check mouse in pause botton
        if ((mouse.x >= pause_botton_x) && (mouse.x <= pause_botton_x + pause_botton_size) &&
            (mouse.y >= pause_botton_y) && (mouse.y <= pause_botton_y + pause_botton_size)
        ) {
            mouse_in_cell = 18;
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (mouse_in_cell == 18)) {
            // pause when needed
            pause = pause ? 0 : 1;
        } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (mouse_in_cell >= 0)) {
            // update rules
            rule[mouse_in_cell / 9][mouse_in_cell % 9] ^= 1;
        }


        // begain drawing
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawTexture(texture, 0, screen_height - image_height, WHITE);

        // draw rules
        for (int32_t i = 0; i < 18; i++) {
            DrawRectangleLines(
                draw_rule_start_x + draw_rule_spacing * (i % 9),
                draw_rule_start_y + draw_rule_spacing * (i < 9 ? 0 : 1),
                draw_rule_size,
                draw_rule_size,
                GRAY
            );
            
            // draw selected rule
            if (rule[i / 9][i % 9]) {
                DrawRectangle(
                    draw_rule_start_x + draw_rule_spacing * (i % 9),
                    draw_rule_start_y + draw_rule_spacing * (i < 9 ? 0 : 1),
                    draw_rule_size,
                    draw_rule_size,
                    BLACK
                );
            }

            // highlight rule cell when mouse hover on it
            if (mouse_in_cell == i) {
                DrawRectangleLinesEx(
                    (Rectangle) {
                        draw_rule_start_x + draw_rule_spacing * (i % 9) - 2.0f,
                        draw_rule_start_y + draw_rule_spacing * (i < 9 ? 0 : 1) - 2.0f,
                        draw_rule_size + 4.0f,
                        draw_rule_size + 4.0f,
                    }, 3, RED
                );
            }
        }

        // draw pause botton
        if (!pause) {
            DrawRectangleLines(
                pause_botton_x,
                pause_botton_y,
                pause_botton_size,
                pause_botton_size,
                GRAY
            );
        } else {
            DrawRectangle(
                pause_botton_x,
                pause_botton_y,
                pause_botton_size,
                pause_botton_size,
                BLACK
            );
        };

        // highlight pause botton when hover on it
        if (mouse_in_cell == 18) {
            DrawRectangleLinesEx(
                (Rectangle) {
                    pause_botton_x - 2.0f,
                    pause_botton_y - 2.0f,
                    pause_botton_size + 4.0f,
                    pause_botton_size + 4.0f,
                }, 3, RED
            );
        }

        display_gen(&image, world_height, world_width, world);
        EndDrawing();
        frame_cnt++;
    }

    UnloadImage(image);
    UnloadTexture(texture);
    CloseWindow();
    free(world);
    free(neighbors);

    return 0;

cleanup:
    UnloadImage(image);
    UnloadTexture(texture);
    CloseWindow();
    free(neighbors);
    free(world);

    return 1;
}

Color color_from_hue(float h) {
    Color c;
    c.a = 255;
    
    float r, g, b;
    int i = (int) floorf(h * 6);
    float f = h * 6 - i;
    float q = 1 - f;
    float t = f;

    switch (i % 6) {
        case 0: r = 1; g = t; b = 0; break;
        case 1: r = q; g = 1; b = 0; break;
        case 2: r = 0; g = 1; b = t; break;
        case 3: r = 0; g = q; b = 1; break;
        case 4: r = t; g = 0; b = 1; break;
        case 5: r = 1; g = 0; b = q; break;
    }

    c.r = (unsigned char) (r * 255);
    c.g = (unsigned char) (g * 255);
    c.b = (unsigned char) (b * 255);
    return c;
}

int init_colors(Color colors[20]) {
    colors[0] = (Color) { .r = 0, .g = 0, .b = 0, .a = 255 };
    for (int i = 1; i < 20; i++) {
        float hue = (float) (i - 1) / 25.0f; 
        colors[i] = color_from_hue(hue);
    }
    return 0;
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

int display_gen(Image *image, size_t row, size_t col, Cell world[row][col]) {
    for (size_t i = 0; i < row; i++) {
        for (size_t j = 0; j < col; j++) {
            const uint32_t lz = __builtin_clz(world[i][j].state);
            DrawRectangle(
                cell_start_x + cell_size * i,
                cell_start_y + cell_size * j,
                cell_size,
                cell_size,
                world[i][j].state ? colors[(lz >= 20) ? 0 : 20 - lz] : RAYWHITE
            );
            // printf("%s", world[i][j].state ? CELL_ALIVE : CELL_DEAD);
        }
        // printf("\n");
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
