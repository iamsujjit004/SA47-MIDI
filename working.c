#include "pico/stdlib.h"
#include "bsp/board.h"
#include "tusb.h"

#define DEBOUNCE_DELAY_MS 5
#define NUM_ROWS 4
#define NUM_COLS 8
#define MIDI_NOTE_OFFSET 65

// Define GPIO pins for the 4 rows and 8 columns
const uint8_t row_pins[NUM_ROWS] = {2, 3, 4, 5};  // Set appropriate GPIO pins
const uint8_t col_pins[NUM_COLS] = {6, 7, 8, 9, 10, 11, 12, 13};  // Set appropriate GPIO pins

// State tracking for debouncing and polyphony
uint8_t key_state[NUM_ROWS][NUM_COLS] = {0};  // Store key state
uint8_t key_state_last[NUM_ROWS][NUM_COLS] = {0};  // Store last key state

void midi_send_note_on(uint8_t note) {
    uint8_t msg[3] = {0x90, note, 127};  // Note on (channel 0) with max velocity
    tud_midi_stream_write(0, msg, 3);
}

void midi_send_note_off(uint8_t note) {
    uint8_t msg[3] = {0x80, note, 0};  // Note off (channel 0)
    tud_midi_stream_write(0, msg, 3);
}

void scan_matrix(void) {
    for (int col = 0; col < NUM_COLS; col++) {
        // Set all columns to high
        for (int c = 0; c < NUM_COLS; c++) {
            gpio_put(col_pins[c], 0);
        }

        // Set current column to low
        gpio_put(col_pins[col], 1);

        // Check each row
        for (int row = 0; row < NUM_ROWS; row++) {
            bool key_pressed = gpio_get(row_pins[row]) == 1;  // Active high with pull-down

            if (key_pressed && !key_state[row][col]) {
                // Key was just pressed
                uint8_t note = MIDI_NOTE_OFFSET + row * NUM_COLS + col;
                midi_send_note_on(note);
                key_state[row][col] = 1;
            } else if (!key_pressed && key_state[row][col]) {
                // Key was just released
                uint8_t note = MIDI_NOTE_OFFSET + row * NUM_COLS + col;
                midi_send_note_off(note);
                key_state[row][col] = 0;
            }

            // Debounce delay
            sleep_ms(DEBOUNCE_DELAY_MS);
        }
    }
}

void setup_pins(void) {
    // Initialize row pins as inputs with pull-downs
    for (int i = 0; i < NUM_ROWS; i++) {
        gpio_init(row_pins[i]);
        gpio_set_dir(row_pins[i], GPIO_IN);
        gpio_pull_down(row_pins[i]);  // Use pull-down resistors
    }

    // Initialize column pins as outputs
    for (int i = 0; i < NUM_COLS; i++) {
        gpio_init(col_pins[i]);
        gpio_set_dir(col_pins[i], GPIO_OUT);
        gpio_put(col_pins[i], 1);  // Set columns high by default
    }
}

int main() {
    // Board initialization and USB MIDI setup
    board_init();
    tud_init(BOARD_TUD_RHPORT);

    setup_pins();

    while (true) {
        tud_task();  // Handle USB events
        scan_matrix();  // Scan the keyboard matrix
    }

    return 0;
}

