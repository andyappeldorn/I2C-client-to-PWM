/*
 * MAIN Generated Driver File
 *
 * @file main.c
 *
 * @defgroup main MAIN
 *
 * @brief This is the generated driver implementation file for the MAIN driver.
 *
 * @version MAIN Driver Version 1.0.2
 *
 * @version Package Version: 3.1.2
 */

/*
� [2025] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip
    software and any derivatives exclusively with Microchip products.
    You are responsible for complying with 3rd party license terms
    applicable to your use of 3rd party software (including open source
    software) that may accompany Microchip software. SOFTWARE IS ?AS IS.?
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE,
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR
    THIS SOFTWARE.
*/
#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/uart/eusart1.h"
#include "pic16f17146_pwm_lib.h"
#include <pic16f17146.h>
#include <stdint.h>

#define _XTAL_FREQ 32000000UL // 32MHz system clock

/*
    Main application
*/
volatile uint32_t tick_ms = 0;
volatile uint32_t tick_pwmChange = 0;
volatile uint8_t myPwmVal = 0;
// tick timer callback
void myTickTimerCB(void) {
  tick_ms++;
  tick_pwmChange++;
}

void sendDvPacket(void) {
  // start frame
  UART1_Write(0xAA);
  while (!EUSART1_IsTxDone())
    ;
  // pwmval
  UART1_Write(myPwmVal);
  while (!EUSART1_IsTxDone())
    ;
  // end frame
  UART1_Write(0x55);
  while (!EUSART1_IsTxDone())
    ;
}

int main(void) {
  SYSTEM_Initialize();

  INTERRUPT_GlobalInterruptEnable();     // Enable the Global Interrupts
  INTERRUPT_PeripheralInterruptEnable(); // Enable the Peripheral Interrupts

  TMR0_PeriodMatchCallbackRegister(myTickTimerCB);

  /*
  PWM Requirements:
  100Hz to 30kHz, 0-100% duty cycle in 1% steps
  100-1kHz = 1-100% duty
  1kHz-10kHz = 5-100% duty
  10kHz-30kHz = 3-100%
  */

  pwm_config_t pwm_cfg;
  pwm_error_t error;

  // Calculate PWM settings for 1kHz, 50% duty cycle
  error = PWM_Calculate(30000, 50.0, &pwm_cfg);

  if (error == PWM_SUCCESS) {
    // Initialize PWM
    PWM_Init(PWM_MODULE_CCP2, &pwm_cfg);
    PWM_SetDutyCycle(PWM_MODULE_CCP2, 50.0, &pwm_cfg);
    PWM2_16BIT_LoadBufferRegisters();
    
    // Start PWM
    PWM_Start(PWM_MODULE_CCP2);

    // Print actual values (for debugging)
    // printf("Requested: 1000Hz, 50%%\n");
    // printf("Actual: %lu Hz, %.2f%%\n", pwm_cfg.actual_freq_hz,
    // pwm_cfg.actual_duty_cycle); printf("PR2=%u, CCPR1L=%u\n",
    // pwm_cfg.pr2_value, pwm_cfg.ccpr1l_value);
  }

  while (1) {
    if (tick_pwmChange > 5) {
      tick_pwmChange = 0;

#if 0
            if(myPwmVal<0xFF){
                myPwmVal++;
                PWM2_16BIT_SetSlice1Output1DutyCycleRegister(myPwmVal);
                PWM2_16BIT_LoadBufferRegisters();
                sendDvPacket();
            }
            else{
                myPwmVal=0;
                PWM2_16BIT_SetSlice1Output1DutyCycleRegister(myPwmVal);
                PWM2_16BIT_LoadBufferRegisters();
                sendDvPacket();
            }
#endif
#if 0 
      // PWM2_16BIT_SetSlice1Output1DutyCycleRegister((PWM2PRL / 2));
      // PWM2_16BIT_LoadBufferRegisters();
#endif
    }
  }
}