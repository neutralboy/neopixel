#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "hardware/pio.h"
#include "ws2812.pio.h"
#include "hardware/clocks.h"

#define IS_RGBW true
#define NUM_PIXELS 16
#define WS2812_PIN 0

/*
24 bits of data for the color - 8 bit chunks for three primary color

*/
PIO pio;
uint sm;

void put_pixel(uint32_t pixel_grb){
    pio_sm_put_blocking(pio, sm, pixel_grb << 8);
}

int main()
{
    stdio_init_all();
    // Initialise the Wi-Fi chip
    if (cyw43_arch_init()) {
        return -1;
    }
    // Example to turn on the Pico W LED
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);


    pio = pio0;
    sm = pio_claim_unused_sm(pio, true);
    uint offset = pio_add_program(pio, &ws2812_program);
    ws2812_program_init(pio, sm, offset, WS2812_PIN, 800000, IS_RGBW);
    put_pixel(0x00ff00);

    while (true) {
        sleep_ms(1000);
    }
}
