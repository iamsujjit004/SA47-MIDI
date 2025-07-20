#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "bsp/board.h"
#include "tusb.h"

const uint rowPins[4] = {5, 4, 3, 2};
const uint colPins[8] = {13, 12, 11, 10, 9, 8, 7, 6};

int key_state[4][8] = {0};
int previous_state[4][8] = {0};

const uint OUTPUT_A = 15;
const uint OUTPUT_B = 14;

int octave_offset = 0;
int aState;
int aLastState;

const uint8_t base_note = 36;
const uint8_t max_note = 108;

void send_note_on(uint8_t note);
void send_note_off(uint8_t note);

const uint DEBOUNCE_DELAY = 10;
absolute_time_t last_scan_time;

void scan_key_matrix(void);
void update_octave_shift(void);

void setup() {
    stdio_init_all();
    tud_init(BOARD_TUD_RHPORT);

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

    gpio_init(OUTPUT_A);
    gpio_set_dir(OUTPUT_A, GPIO_IN);
    gpio_pull_up(OUTPUT_A);

    gpio_init(OUTPUT_B);
    gpio_set_dir(OUTPUT_B, GPIO_IN);
    gpio_pull_up(OUTPUT_B);

    aLastState = gpio_get(OUTPUT_A);
    last_scan_time = get_absolute_time();
}

int main() {
    setup();

    while (1) {
        scan_key_matrix();
        update_octave_shift();
        tud_task();
    }

    return 0;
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

            if (current_value == 1 && previous_state[row_num][col_num] == 0) {
                send_note_on(base_note + (row_num * 8) + col_num + (octave_offset * 12));
            }

            if (current_value == 0 && previous_state[row_num][col_num] == 1) {
                send_note_off(base_note + (row_num * 8) + col_num + (octave_offset * 12));
            }

            previous_state[row_num][col_num] = current_value;
        }
        gpio_put(colPins[col_num], 0);
    }
}

void update_octave_shift() {
    aState = gpio_get(OUTPUT_A);
    
    if (aState != aLastState) {
        if (gpio_get(OUTPUT_B) != aState) {
            octave_offset++;
            if (octave_offset > 6) {
                octave_offset = 0;
            }
        } else {
            octave_offset--;
            if (octave_offset < 0) {
                octave_offset = 6;
            }
        }
    }

    aLastState = aState;
}

