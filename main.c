#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "ws2812.pio.h"

#define WS2812_PIN 15
#define NUM_PIXELS 16
#define LENGTH 6

static PIO pio;
static uint sm;

static inline void put_pixel_grb(uint32_t grb)
{
    // Align 24-bit GRB to MSB for left-shift output
    pio_sm_put_blocking(pio, sm, grb << 8);
}

static inline uint32_t rgb_to_grb(uint32_t rgb)
{
    // RGB -> GRB (datasheet requires GRB, MSB-first)
    return ((rgb & 0x00FF00) << 8) | // R -> middle
           ((rgb & 0xFF0000) >> 8) | // G -> top
           (rgb & 0x0000FF);         // B -> bottom
}

int main()
{
    stdio_init_all();
    sleep_ms(2000); // time to attach serial

    pio = pio0;

    // Optional: start with a clean instruction memory so offset is small (e.g., 0)
    pio_clear_instruction_memory(pio);

    sm = pio_claim_unused_sm(pio, true);
    uint offset = pio_add_program(pio, &ws2812_program);
    printf("PIO0, SM=%u, offset=%u\n", sm, offset);

    ws2812_program_init(pio, sm, offset, WS2812_PIN, 800000.0f);
    
    // Create gradient colors from red (head) to blue (tail)
    // For 6 LEDs, we'll create a smooth gradient
    uint32_t snake_colors[LENGTH];
    for (int i = 0; i < LENGTH; i++)
    {
        // Calculate gradient: red decreases, blue increases
        uint8_t red = 255 - (255 * i / (LENGTH - 1));
        uint8_t blue = 255 * i / (LENGTH - 1);
        uint32_t rgb = (red << 16) | blue;  // R in high byte, B in low byte, G=0
        snake_colors[i] = rgb_to_grb(rgb);
    }
    
    int offset_led = 0;
    while (true)
    {
        if (offset_led == NUM_PIXELS)
            offset_led = 0;
        for (int i = 0; i < NUM_PIXELS; i++)
        {
            int snake_segment = -1;  // -1 means not part of snake
            for (int j = 0; j < LENGTH; j++)
            {
                int snake_pos = (offset_led + j) % NUM_PIXELS;
                if (i == snake_pos)
                {
                    snake_segment = j;  // Store which segment this pixel is
                    break;
                }
            }
            if (snake_segment >= 0)
            {
                put_pixel_grb(snake_colors[snake_segment]);  // Use gradient color
            }
            else
            {
                put_pixel_grb(0x000000);  // Black/off
            }
        }
        
        sleep_ms(500);
        offset_led++;
    }

    // Hold reset low time (line is low while SM stalls at next OUT with an empty FIFO)

    // while (true) {
    //     // Cycle colors
    //     uint32_t colors[] = { 0x00FF00, 0xFF0000, 0x0000FF };
    //     uint32_t g = rgb_to_grb(0x0000FF);
    //         sleep_ms(500);
    // }
}
