#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "ws2812.pio.h"

#define WS2812_PIN 15
#define NUM_PIXELS 16

static PIO pio;
static uint sm;

static inline void put_pixel_grb(uint32_t grb) {
    // Align 24-bit GRB to MSB for left-shift output
    pio_sm_put_blocking(pio, sm, grb << 8);
}

static inline uint32_t rgb_to_grb(uint32_t rgb) {
    // RGB -> GRB (datasheet requires GRB, MSB-first)
    return ((rgb & 0x00FF00) << 8)  |  // R -> middle
           ((rgb & 0xFF0000) >> 8)  |  // G -> top
            (rgb & 0x0000FF);          // B -> bottom
}

int main() {
    stdio_init_all();
    sleep_ms(2000); // time to attach serial

    pio = pio0;

    // Optional: start with a clean instruction memory so offset is small (e.g., 0)
    pio_clear_instruction_memory(pio);

    sm = pio_claim_unused_sm(pio, true);
    uint offset = pio_add_program(pio, &ws2812_program);
    printf("PIO0, SM=%u, offset=%u\n", sm, offset);

    ws2812_program_init(pio, sm, offset, WS2812_PIN, 800000.0f);
    printf("clk_sys=%u, div=%.6f\n",
           clock_get_hz(clk_sys),
           (double)clock_get_hz(clk_sys) / (800000.0 * (ws2812_T1 + ws2812_T2 + ws2812_T3)));

    // Send one pixel first: GREEN in RGB, convert to GRB
    uint32_t grb = rgb_to_grb(0x00FF00);
    put_pixel_grb(grb);

    // Send a full frame of 16 pixels (all green)
    for (int i = 0; i < NUM_PIXELS; ++i) put_pixel_grb(grb);

    // Hold reset low time (line is low while SM stalls at next OUT with an empty FIFO)
    sleep_ms(60);

    while (true) {
        // Cycle colors
        uint32_t colors[] = { 0x00FF00, 0xFF0000, 0x0000FF };
        for (int c = 0; c < 3; ++c) {
            uint32_t g = rgb_to_grb(colors[c]);
            for (int i = 0; i < NUM_PIXELS; ++i) put_pixel_grb(g);
            sleep_ms(500);
        }
    }
}
