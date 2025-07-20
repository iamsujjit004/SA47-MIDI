#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "bsp/board.h"
#include "tusb.h"

#define OUTPUT_A 14
#define OUTPUT_B 15
volatile int octave_offset = 0;
volatile int aLastState;

const uint8_t base_note = 29;

const uint rowPins[4] = {5, 4, 3, 2};
const uint colPins[8] = {13, 12, 11, 10, 9, 8, 7, 6};

int key_state[4][8] = {0};
int previous_state[4][8] = {0};

const uint DEBOUNCE_DELAY = 10;
absolute_time_t last_scan_time;

void send_note_on(uint8_t note);
void send_note_off(uint8_t note);
void scan_key_matrix(void);
void setup_rotary_encoder(void);
void setup_key_matrix(void);
void gpio_callback(uint gpio, uint32_t events);

int main() {
    stdio_init_all();
    tud_init(BOARD_TUD_RHPORT);
    
    setup_rotary_encoder();
    setup_key_matrix();

    while (1) {
        scan_key_matrix();
        tud_task();
    }

    return 0;
}

void setup_rotary_encoder() {
    gpio_init(OUTPUT_A);
    gpio_set_dir(OUTPUT_A, GPIO_IN);
    gpio_pull_up(OUTPUT_A);

    gpio_init(OUTPUT_B);
    gpio_set_dir(OUTPUT_B, GPIO_IN);
    gpio_pull_up(OUTPUT_B);

    aLastState = gpio_get(OUTPUT_A);

    gpio_set_irq_enabled_with_callback(OUTPUT_A, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, &gpio_callback);
}

void gpio_callback(uint gpio, uint32_t events) {
    int aState = gpio_get(OUTPUT_A);

    if (aState != aLastState) {
        if (gpio_get(OUTPUT_B) != aState) {
            octave_offset++;
            if (octave_offset > 4) {
                octave_offset = 0;
            }
        } else {
            octave_offset--;
            if (octave_offset < 0) {
                octave_offset = 4;
            }
        }
    }

    aLastState = aState;
}

void setup_key_matrix() {
    for (int row = 0; row < 4; row++) {
        gpio_init(rowPins[row]);
        gpio_set_dir(rowPins[row], GPIO_IN);
        gpio_pull_down(rowPins[row]);
    }

    for (int col = 0; col < 8; col++) {
        gpio_init(colPins[col]);
        gpio_set_dir(colPins[col], GPIO_OUT);
        gpio_put(colPins[col], 0);
    }
}

void send_note_on(uint8_t note) {
    uint8_t midi_data[3] = {0x90, note, 127};
    tud_midi_stream_write(0, midi_data, 3);
}

void send_note_off(uint8_t note) {
    uint8_t midi_data[3] = {0x80, note, 0};
    tud_midi_stream_write(0, midi_data, 3);
}

void scan_key_matrix() {
    if (absolute_time_diff_us(last_scan_time, get_absolute_time()) < DEBOUNCE_DELAY * 1000) {
        return;
    }
    last_scan_time = get_absolute_time();

    for (int col_num = 0; col_num < 8; col_num++) {
        gpio_put(colPins[col_num], 1);
        sleep_ms(1);

        for (int row_num = 0; row_num < 4; row_num++) {
            int current_value = gpio_get(rowPins[row_num]);

            uint8_t note_to_play = base_note + (row_num * 8) + col_num + (octave_offset * 12);

            if (current_value == 1 && previous_state[row_num][col_num] == 0) {
                send_note_on(note_to_play);
            }

            if (current_value == 0 && previous_state[row_num][col_num] == 1) {
                send_note_off(note_to_play);
            }

            previous_state[row_num][col_num] = current_value;
        }

        gpio_put(colPins[col_num], 0);
    }
}

