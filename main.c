#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "ws2812.pio.h"

#define WS2812_PIN 15
#define NUM_PIXELS 16
#define SNAKE_LENGTH 6
#define BRIGHTNESS_FACTOR 10
#define ANIMATION_SPEED 0.02f
#define REFRESH_RATE_MS 20

static PIO pio;
static uint sm;

static inline void put_pixel_grb(uint32_t grb)
{
    pio_sm_put_blocking(pio, sm, grb << 8);
}

static inline uint32_t rgb_to_grb(uint32_t rgb)
{
    return ((rgb & 0x00FF00) << 8) |
           ((rgb & 0xFF0000) >> 8) |
           (rgb & 0x0000FF);
}

int main()
{
    stdio_init_all();
    sleep_ms(2000);

    pio = pio0;
    pio_clear_instruction_memory(pio);

    sm = pio_claim_unused_sm(pio, true);
    uint offset = pio_add_program(pio, &ws2812_program);
    printf("PIO0, SM=%u, offset=%u\n", sm, offset);

    ws2812_program_init(pio, sm, offset, WS2812_PIN, 800000.0f);

    uint8_t red_gradient[SNAKE_LENGTH];
    uint8_t blue_gradient[SNAKE_LENGTH];

    for (int i = 0; i < SNAKE_LENGTH; i++)
    {
        red_gradient[i] = (255 - (255 * i / (SNAKE_LENGTH - 1))) / BRIGHTNESS_FACTOR;
        blue_gradient[i] = (255 * i / (SNAKE_LENGTH - 1)) / BRIGHTNESS_FACTOR;
    }

    float snake_position = 0.0f;

    while (true)
    {
        snake_position += ANIMATION_SPEED;
        if (snake_position >= NUM_PIXELS)
            snake_position -= NUM_PIXELS;

        for (int pixel = 0; pixel < NUM_PIXELS; pixel++)
        {
            uint8_t red_value = 0;
            uint8_t blue_value = 0;

            for (int segment = 0; segment < SNAKE_LENGTH; segment++)
            {
                float segment_position = snake_position + segment;
                if (segment_position >= NUM_PIXELS)
                    segment_position -= NUM_PIXELS;

                int current_pixel = (int)segment_position;
                float fade_amount = segment_position - current_pixel;

                if (pixel == current_pixel)
                {
                    float brightness = 1.0f - fade_amount;
                    red_value += (uint8_t)(red_gradient[segment] * brightness);
                    blue_value += (uint8_t)(blue_gradient[segment] * brightness);
                }

                int next_pixel = (current_pixel + 1) % NUM_PIXELS;
                if (pixel == next_pixel)
                {
                    red_value += (uint8_t)(red_gradient[segment] * fade_amount);
                    blue_value += (uint8_t)(blue_gradient[segment] * fade_amount);
                }
            }

            if (red_value > 51)
                red_value = 51;
            if (blue_value > 51)
                blue_value = 51;

            uint32_t pixel_color = (red_value << 16) | blue_value;
            put_pixel_grb(rgb_to_grb(pixel_color));
        }

        sleep_ms(REFRESH_RATE_MS);
    }
}