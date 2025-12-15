/**
 * @file pwm_lib.h
 * @brief PWM Configuration Library for PIC16F17146
 * @description Calculates and configures PWM module based on desired frequency and duty cycle
 * @author Embedded C Library
 * @version 1.0
 */

#ifndef PWM_LIB_H
#define PWM_LIB_H

#include <stdint.h>
#include <stdbool.h>

/*****************************************************************************
 * Configuration Constants
 *****************************************************************************/

// System clock frequency - MUST BE DEFINED by user before using library
#ifndef _XTAL_FREQ
#warning "Please define _XTAL_FREQ for your oscillator frequency"
#define _XTAL_FREQ 4000000UL  // Default to 4MHz if not defined
#endif

/*****************************************************************************
 * Type Definitions
 *****************************************************************************/

/**
 * @brief TMR2 Prescaler options
 */
typedef enum {
    PWM_TMR2_PRESCALE_1   = 0,  // 1:1 Prescaler
    PWM_TMR2_PRESCALE_4   = 1,  // 1:4 Prescaler
    PWM_TMR2_PRESCALE_16  = 2,  // 1:16 Prescaler
    PWM_TMR2_PRESCALE_64  = 3   // 1:64 Prescaler
} pwm_prescaler_t;

/**
 * @brief PWM Configuration Structure
 * Contains all calculated register values for PWM operation
 */
typedef struct {
    uint8_t pr2_value;           // Period Register value
    uint8_t ccpr1l_value;        // 8 MSB of duty cycle
    uint8_t ccp1con_dc_bits;     // 2 LSB of duty cycle (bits 5:4)
    uint8_t t2con_value;         // Timer2 control register value
    pwm_prescaler_t prescaler;   // Selected prescaler
    uint32_t actual_freq_hz;     // Actual achieved frequency
    float actual_duty_cycle;     // Actual achieved duty cycle
    bool valid;                  // Configuration validity flag
} pwm_config_t;

/**
 * @brief PWM Module Selection
 */
typedef enum {
    PWM_MODULE_CCP1 = 1,
    PWM_MODULE_CCP2 = 2
} pwm_module_t;

/**
 * @brief Error codes
 */
typedef enum {
    PWM_SUCCESS = 0,
    PWM_ERROR_FREQ_TOO_HIGH,
    PWM_ERROR_FREQ_TOO_LOW,
    PWM_ERROR_INVALID_DUTY,
    PWM_ERROR_INVALID_MODULE
} pwm_error_t;

/*****************************************************************************
 * Function Prototypes
 *****************************************************************************/

/**
 * @brief Calculate PWM configuration for desired frequency and duty cycle
 * @param freq_hz Desired PWM frequency in Hz
 * @param duty_cycle Desired duty cycle (0.0 to 100.0)
 * @param config Pointer to configuration structure to be filled
 * @return Error code
 */
pwm_error_t PWM_Calculate(uint32_t freq_hz, float duty_cycle, pwm_config_t *config);

/**
 * @brief Initialize and configure PWM module
 * @param module PWM module to configure (CCP1 or CCP2)
 * @param config Configuration structure with calculated values
 * @return Error code
 */
pwm_error_t PWM_Init(pwm_module_t module, const pwm_config_t *config);

/**
 * @brief Update only the duty cycle of an already configured PWM
 * @param module PWM module to update
 * @param duty_cycle New duty cycle (0.0 to 100.0)
 * @param config Current configuration (must have valid PR2 and prescaler)
 * @return Error code
 */
pwm_error_t PWM_SetDutyCycle(pwm_module_t module, float duty_cycle, pwm_config_t *config);

/**
 * @brief Start PWM output
 * @param module PWM module to start
 */
void PWM_Start(pwm_module_t module);

/**
 * @brief Stop PWM output
 * @param module PWM module to stop
 */
void PWM_Stop(pwm_module_t module);

/**
 * @brief Get maximum achievable PWM frequency for current system clock
 * @return Maximum frequency in Hz
 */
uint32_t PWM_GetMaxFrequency(void);

/**
 * @brief Get PWM resolution in bits for given frequency
 * @param freq_hz PWM frequency
 * @param prescaler Prescaler being used
 * @return Resolution in bits (typically 8-10)
 */
uint8_t PWM_GetResolution(uint32_t freq_hz, pwm_prescaler_t prescaler);

#endif // PWM_LIB_H