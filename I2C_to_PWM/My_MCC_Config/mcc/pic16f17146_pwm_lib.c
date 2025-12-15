/**
 * @file pwm_lib.c
 * @brief PWM Configuration Library Implementation for PIC16F17146
 */

#include <xc.h>
#include "pic16f17146_pwm_lib.h"
#include <math.h>

/*****************************************************************************
 * Private Helper Functions
 *****************************************************************************/

/**
 * @brief Get prescaler divider value
 */
static uint16_t get_prescaler_value(pwm_prescaler_t prescaler) {
    switch(prescaler) {
        case PWM_TMR2_PRESCALE_1:  return 1;
        case PWM_TMR2_PRESCALE_4:  return 4;
        case PWM_TMR2_PRESCALE_16: return 16;
        case PWM_TMR2_PRESCALE_64: return 64;
        default: return 1;
    }
}

/**
 * @brief Calculate PR2 value for given frequency and prescaler
 * Formula: PR2 = (FOSC / (4 * freq * prescaler)) - 1
 */
static bool calculate_pr2(uint32_t freq_hz, pwm_prescaler_t prescaler, uint8_t *pr2_val) {
    uint16_t prescaler_val = get_prescaler_value(prescaler);
    uint32_t fosc_div_4 = _XTAL_FREQ / 4;
    
    // Calculate PR2 = (Fosc/4) / (freq * prescaler) - 1
    uint32_t pr2_calc = (fosc_div_4 / (freq_hz * prescaler_val));
    
    if (pr2_calc == 0 || pr2_calc > 256) {
        return false;
    }
    
    *pr2_val = (uint8_t)(pr2_calc - 1);
    return true;
}

/**
 * @brief Calculate actual achievable frequency
 */
static uint32_t calculate_actual_freq(uint8_t pr2_val, pwm_prescaler_t prescaler) {
    uint16_t prescaler_val = get_prescaler_value(prescaler);
    uint32_t fosc_div_4 = _XTAL_FREQ / 4;
    
    // Actual freq = (Fosc/4) / ((PR2+1) * prescaler)
    return fosc_div_4 / ((uint32_t)(pr2_val + 1) * prescaler_val);
}

/**
 * @brief Calculate 10-bit duty cycle value
 * Formula: DC = (duty%/100) * 4 * (PR2 + 1)
 */
static uint16_t calculate_duty_value(float duty_cycle, uint8_t pr2_val) {
    // 10-bit duty cycle = (duty_cycle / 100) * 4 * (PR2 + 1)
    float dc_float = (duty_cycle / 100.0f) * 4.0f * (float)(pr2_val + 1);
    
    // Clamp to 10-bit maximum
    uint16_t dc_value = (uint16_t)dc_float;
    uint16_t max_dc = 4 * ((uint16_t)pr2_val + 1);
    
    if (dc_value > max_dc) {
        dc_value = max_dc;
    }
    
    return dc_value;
}

/*****************************************************************************
 * Public Function Implementations
 *****************************************************************************/

pwm_error_t PWM_Calculate(uint32_t freq_hz, float duty_cycle, pwm_config_t *config) {
    // Validate inputs
    if (config == NULL) {
        return PWM_ERROR_INVALID_MODULE;
    }
    
    if (duty_cycle < 0.0f || duty_cycle > 100.0f) {
        config->valid = false;
        return PWM_ERROR_INVALID_DUTY;
    }
    
    // Try prescalers in order: 1, 4, 16, 64
    pwm_prescaler_t prescalers[] = {
        PWM_TMR2_PRESCALE_1,
        PWM_TMR2_PRESCALE_4,
        PWM_TMR2_PRESCALE_16,
        PWM_TMR2_PRESCALE_64
    };
    
    bool found_valid = false;
    uint8_t pr2_val = 0;
    pwm_prescaler_t selected_prescaler = PWM_TMR2_PRESCALE_1;
    
    // Find appropriate prescaler
    for (uint8_t i = 0; i < 4; i++) {
        if (calculate_pr2(freq_hz, prescalers[i], &pr2_val)) {
            selected_prescaler = prescalers[i];
            found_valid = true;
            break;
        }
    }
    
    if (!found_valid) {
        config->valid = false;
        // Determine if freq is too high or too low
        uint8_t test_pr2;
        if (!calculate_pr2(freq_hz, PWM_TMR2_PRESCALE_1, &test_pr2)) {
            return PWM_ERROR_FREQ_TOO_HIGH;
        } else {
            return PWM_ERROR_FREQ_TOO_LOW;
        }
    }
    
    // Calculate duty cycle value (10-bit)
    uint16_t dc_10bit = calculate_duty_value(duty_cycle, pr2_val);
    
    // Split into CCPR1L (8 MSB) and CCP1CON<5:4> (2 LSB)
    uint8_t ccpr1l = (uint8_t)(dc_10bit >> 2);
    uint8_t dc_lsb = (uint8_t)(dc_10bit & 0x03);
    
    // Build CCP1CON DC bits (bits 5:4) and PWM mode bits (bits 3:0 = 0x0C)
    uint8_t ccp1con_dc = (dc_lsb << 4);
    
    // Build T2CON value
    // Bit 7-3: Unimplemented or postscaler (unused in PWM)
    // Bit 2: TMR2ON (will be set when starting PWM)
    // Bit 1-0: Prescaler select
    uint8_t t2con = ((uint8_t)selected_prescaler & 0x03);
    
    // Fill configuration structure
    config->pr2_value = pr2_val;
    config->ccpr1l_value = ccpr1l;
    config->ccp1con_dc_bits = ccp1con_dc;
    config->t2con_value = t2con;
    config->prescaler = selected_prescaler;
    config->actual_freq_hz = calculate_actual_freq(pr2_val, selected_prescaler);
    
    // Calculate actual duty cycle achieved
    float actual_dc_float = ((float)dc_10bit / (4.0f * (float)(pr2_val + 1))) * 100.0f;
    config->actual_duty_cycle = actual_dc_float;
    
    config->valid = true;
    
    return PWM_SUCCESS;
}

pwm_error_t PWM_Init(pwm_module_t module, const pwm_config_t *config) {
    if (config == NULL || !config->valid) {
        return PWM_ERROR_INVALID_MODULE;
    }
    
    if (module == PWM_MODULE_CCP1) {
        // Configure CCP1 for PWM mode
        // Disable CCP1 first
        CCP1CON = 0x00;
        
        // Set PWM period
        PR2 = config->pr2_value;
        
        // Set duty cycle
        CCPR1L = config->ccpr1l_value;
        
        // Configure CCP1CON: PWM mode (bits 3:0 = 0x0C) + DC LSBs
        CCP1CON = 0x0C | config->ccp1con_dc_bits;
        
        // Make CCP1 pin output (typically RC2 - check your device pinout)
        // User should configure TRIS register in their code
        
        // Configure Timer2 (don't start yet)
        T2CON = config->t2con_value;
        TMR2 = 0x00;
        
    } else if (module == PWM_MODULE_CCP2) {
        // Configure CCP2 for PWM mode
        // Disable CCP2 first
        CCP2CON = 0x00;
        
        PR2 = config->pr2_value;

        // Set duty cycle
        CCPR2L = config->ccpr1l_value;

        // Configure CCP2CON: PWM mode (bits 3:0 = 0x0C) + DC LSBs
        CCP2CON = 0x0C | config->ccp1con_dc_bits;
        
        // Make CCP2 pin output (typically RC1)
        
        T2CON = config->t2con_value;
        TMR2 = 0x00;
        
    } else {
        return PWM_ERROR_INVALID_MODULE;
    }
    
    return PWM_SUCCESS;
}

pwm_error_t PWM_SetDutyCycle(pwm_module_t module, float duty_cycle, pwm_config_t *config) {
    if (config == NULL || !config->valid) {
        return PWM_ERROR_INVALID_MODULE;
    }
    
    if (duty_cycle < 0.0f || duty_cycle > 100.0f) {
        return PWM_ERROR_INVALID_DUTY;
    }
    
    // Recalculate duty cycle value
    uint16_t dc_10bit = calculate_duty_value(duty_cycle, config->pr2_value);
    
    uint8_t ccpr1l = (uint8_t)(dc_10bit >> 2);
    uint8_t dc_lsb = (uint8_t)(dc_10bit & 0x03);
    uint8_t ccp1con_dc = (dc_lsb << 4);
    
    // Update configuration
    config->ccpr1l_value = ccpr1l;
    config->ccp1con_dc_bits = ccp1con_dc;
    
    float actual_dc_float = ((float)dc_10bit / (4.0f * (float)(config->pr2_value + 1))) * 100.0f;
    config->actual_duty_cycle = actual_dc_float;
    
    // Update registers
    if (module == PWM_MODULE_CCP1) {
        CCPR1L = ccpr1l;
        // Preserve PWM mode bits, update DC bits
        CCP1CON = (CCP1CON & 0x0F) | ccp1con_dc;
    } else if (module == PWM_MODULE_CCP2) {
        CCPR2L = ccpr1l;
        CCP2CON = (CCP2CON & 0x0F) | ccp1con_dc;
    } else {
        return PWM_ERROR_INVALID_MODULE;
    }
    
    return PWM_SUCCESS;
}

void PWM_Start(pwm_module_t module) {
    // Start Timer2 to enable PWM output
    T2CONbits.TMR2ON = 1;
    
    // Note: CCP1CON/CCP2CON should already be configured in PWM mode
}

void PWM_Stop(pwm_module_t module) {
    // Stop Timer2
    T2CONbits.TMR2ON = 0;
    
    // Optionally disable CCP module
    if (module == PWM_MODULE_CCP1) {
        CCP1CON = 0x00;
    } else if (module == PWM_MODULE_CCP2) {
        CCP2CON = 0x00;
    }
}

uint32_t PWM_GetMaxFrequency(void) {
    // Max frequency with prescaler 1:1 and PR2 = 0 (count to 1)
    // Freq = Fosc / (4 * 1 * 1) = Fosc / 4
    return (_XTAL_FREQ / 4);
}

uint8_t PWM_GetResolution(uint32_t freq_hz, pwm_prescaler_t prescaler) {
    uint8_t pr2_val;
    if (!calculate_pr2(freq_hz, prescaler, &pr2_val)) {
        return 0;
    }
    
    // Resolution = log2(4 * (PR2 + 1))
    uint16_t max_steps = 4 * ((uint16_t)pr2_val + 1);
    uint8_t bits = 0;
    
    while (max_steps > 0) {
        max_steps >>= 1;
        bits++;
    }
    
    return bits;
}


/*****************************************************************************
 * EXAMPLE USAGE
 *****************************************************************************/

/*
// Example 1: Basic PWM configuration
// Configure 1kHz PWM with 50% duty cycle on CCP1

#define _XTAL_FREQ 32000000UL  // 32MHz system clock

void main(void) {
    pwm_config_t pwm_cfg;
    pwm_error_t error;
    
    // Calculate PWM settings for 1kHz, 50% duty cycle
    error = PWM_Calculate(1000, 50.0, &pwm_cfg);
    
    if (error == PWM_SUCCESS) {
        // Configure CCP1 pin as output
        TRISCbits.TRISC2 = 0;  // CCP1 output (check your pinout)
        
        // Initialize PWM
        PWM_Init(PWM_MODULE_CCP1, &pwm_cfg);
        
        // Start PWM
        PWM_Start(PWM_MODULE_CCP1);
        
        // Print actual values (for debugging)
        // printf("Requested: 1000Hz, 50%%\n");
        // printf("Actual: %lu Hz, %.2f%%\n", pwm_cfg.actual_freq_hz, pwm_cfg.actual_duty_cycle);
        // printf("PR2=%u, CCPR1L=%u\n", pwm_cfg.pr2_value, pwm_cfg.ccpr1l_value);
    }
    
    while(1) {
        // Main loop
    }
}


// Example 2: Variable duty cycle
// Sweep duty cycle from 0% to 100%

void main(void) {
    pwm_config_t pwm_cfg;
    float duty = 0.0;
    
    // Calculate for 5kHz
    PWM_Calculate(5000, 50.0, &pwm_cfg);
    
    TRISCbits.TRISC2 = 0;
    PWM_Init(PWM_MODULE_CCP1, &pwm_cfg);
    PWM_Start(PWM_MODULE_CCP1);
    
    while(1) {
        // Sweep duty cycle
        for (duty = 0.0; duty <= 100.0; duty += 1.0) {
            PWM_SetDutyCycle(PWM_MODULE_CCP1, duty, &pwm_cfg);
            __delay_ms(10);
        }
        
        for (duty = 100.0; duty >= 0.0; duty -= 1.0) {
            PWM_SetDutyCycle(PWM_MODULE_CCP1, duty, &pwm_cfg);
            __delay_ms(10);
        }
    }
}


// Example 3: Two independent PWM channels
// Different frequencies on CCP1 and CCP2

void main(void) {
    pwm_config_t pwm1_cfg, pwm2_cfg;
    
    // CCP1: 2kHz, 25% duty
    PWM_Calculate(2000, 25.0, &pwm1_cfg);
    TRISCbits.TRISC2 = 0;  // CCP1
    PWM_Init(PWM_MODULE_CCP1, &pwm1_cfg);
    
    // CCP2: 3kHz, 75% duty
    // Note: CCP1 and CCP2 share Timer2, so this will use CCP1's frequency
    // For truly independent frequencies, you'd need Timer4 or Timer6
    PWM_Calculate(2000, 75.0, &pwm2_cfg);
    TRISCbits.TRISC1 = 0;  // CCP2
    PWM_Init(PWM_MODULE_CCP2, &pwm2_cfg);
    
    PWM_Start(PWM_MODULE_CCP1);
    
    while(1) {
        // Both PWMs running
    }
}


// Example 4: Error handling and frequency limits

void main(void) {
    pwm_config_t pwm_cfg;
    pwm_error_t error;
    uint32_t max_freq;
    
    // Get maximum possible frequency
    max_freq = PWM_GetMaxFrequency();
    // At 32MHz, max_freq = 8MHz
    
    // Try an impossible frequency
    error = PWM_Calculate(10000000, 50.0, &pwm_cfg);  // 10MHz
    
    if (error == PWM_ERROR_FREQ_TOO_HIGH) {
        // Frequency too high, reduce it
        error = PWM_Calculate(max_freq / 2, 50.0, &pwm_cfg);
    }
    
    if (error == PWM_SUCCESS) {
        TRISCbits.TRISC2 = 0;
        PWM_Init(PWM_MODULE_CCP1, &pwm_cfg);
        PWM_Start(PWM_MODULE_CCP1);
    }
    
    while(1);
}


// Example 5: Motor speed control with ADC
// Read potentiometer and control motor speed

void main(void) {
    pwm_config_t pwm_cfg;
    uint16_t adc_result;
    float duty;
    
    // Initialize ADC (user code)
    // ADC_Init();
    
    // Configure PWM at 20kHz for motor control
    PWM_Calculate(20000, 0.0, &pwm_cfg);
    TRISCbits.TRISC2 = 0;
    PWM_Init(PWM_MODULE_CCP1, &pwm_cfg);
    PWM_Start(PWM_MODULE_CCP1);
    
    while(1) {
        // Read ADC (0-1023)
        // adc_result = ADC_Read();
        
        // Convert to duty cycle (0-100%)
        // duty = (float)adc_result / 1023.0 * 100.0;
        
        // Update PWM
        // PWM_SetDutyCycle(PWM_MODULE_CCP1, duty, &pwm_cfg);
        
        // __delay_ms(50);
    }
}

*/