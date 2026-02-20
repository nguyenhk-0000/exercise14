#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include <stdio.h>

#define LOOP_DELAY_MS 10
#define DEBOUNCE_TIME 40
#define NROWS 4
#define NCOLS 4
#define ACTIVE 0 
#define NOPRESS '\0'

// GPIO and keypad layout definitions
int row_pins[] = {GPIO_NUM_3, GPIO_NUM_8, GPIO_NUM_18, GPIO_NUM_17}; 
int col_pins[] = {GPIO_NUM_16, GPIO_NUM_15, GPIO_NUM_7, GPIO_NUM_6}; 

char keypad_array[NROWS][NCOLS] = { 
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

// Initialize pins
void init_keypad() {
    for (int i = 0; i < NROWS; i++) {
        gpio_reset_pin(row_pins[i]);
        gpio_set_direction(row_pins[i], GPIO_MODE_OUTPUT);
        gpio_set_level(row_pins[i], !ACTIVE);
    }
    for (int i = 0; i < NCOLS; i++) {
        gpio_reset_pin(col_pins[i]);
        gpio_set_direction(col_pins[i], GPIO_MODE_INPUT);
        if (ACTIVE == 0) {
            gpio_set_pull_mode(col_pins[i], GPIO_PULLUP_ONLY);
        } else {
            gpio_set_pull_mode(col_pins[i], GPIO_PULLDOWN_ONLY);
        }
    }
}

// Scan for a key press
char scan_keypad() {
    for (int r = 0; r < NROWS; r++) {
        gpio_set_level(row_pins[r], ACTIVE);
        for (int c = 0; c < NCOLS; c++) {
            if (gpio_get_level(col_pins[c]) == ACTIVE) {
                gpio_set_level(row_pins[r], !ACTIVE);
                return keypad_array[r][c];
            }
        }
        gpio_set_level(row_pins[r], !ACTIVE);
    }
    return NOPRESS;
}

//  implementation of the fsm
void app_main() {
    init_keypad();

    int current_state = 0;    // 0 = WAIT_FOR_PRESS, 1 = DEBOUNCE, 2 = WAIT_FOR_RELEASE
    char stored_char = '\0';  // Remembers the first key detected
    int ms_elapsed = 0;       // The counter for debouncing

    while (1) {
        // Update the FSM inputs 
        char new_key = scan_keypad();
        bool is_stable = (ms_elapsed >= DEBOUNCE_TIME);

        
        if (current_state == 0) { // WAIT_FOR_PRESS
            if (new_key != NOPRESS) {
                ms_elapsed = 0;
                stored_char = new_key;
                current_state = 1; // Move to DEBOUNCE
            }
        } 
        else if (current_state == 1) { // DEBOUNCE
            if (!is_stable) {
                ms_elapsed += LOOP_DELAY_MS;
            } else {
                if (new_key == stored_char) {
                    current_state = 2; // Valid press confirmed
                } else {
                    current_state = 0; // Glitch detected, reset
                }
            }
        } 
        else if (current_state == 2) { // WAIT_FOR_RELEASE
            if (new_key == NOPRESS) {
                // Output action: Echo the validated key
                printf("Key pressed: %c\n", stored_char);
                current_state = 0; // Back to initial state
            }
        }

    
        vTaskDelay(pdMS_TO_TICKS(LOOP_DELAY_MS));
    }
}