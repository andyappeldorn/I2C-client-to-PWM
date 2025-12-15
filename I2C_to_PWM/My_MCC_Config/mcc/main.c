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
volatile uint32_t dutyCycleVal;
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
  // PWM2PR, 16b
  UART1_Write(PWM2PR >> 8); // high byte
  while (!EUSART1_IsTxDone())
    ;
  UART1_Write(PWM2PR & 0xFF); // low byte
  while (!EUSART1_IsTxDone())
    ;
  // dutyCycleVal, 16b
  UART1_Write(dutyCycleVal >> 8); // high byte
  while (!EUSART1_IsTxDone())
    ;
  UART1_Write(dutyCycleVal & 0xFF); // low byte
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
  100Hz: PR2
  */

#if 0 // testing _pwm_lib.c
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
  }
#endif

  while (1) {
    if (tick_pwmChange > 50) {
      tick_pwmChange = 0;
#if 1
      if (myPwmVal++ >= 100) {
        myPwmVal = 1;
      }
      dutyCycleVal = myPwmVal * PWM2PR;
      dutyCycleVal /= 100;
      PWM2_16BIT_SetSlice1Output1DutyCycleRegister((uint16_t)dutyCycleVal);
      PWM2_16BIT_LoadBufferRegisters();
      sendDvPacket();
#endif
    }
  }
}