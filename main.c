#include <stdint.h>
#include "tm4c123gh6pm.h"

// LED masks
#define LED_GREEN       (1 << 3)   // PF3
#define LED_BLUE        (1 << 2)   // PF2
#define LED_RED         (1 << 1)   // PF1
#define LED_MASK        ((unsigned long)0x0E)  // PF3–PF1 (LED pins)
#define LED_MASK_PCTL   0x0000FFF0UL   // 4 bits each for PF3–PF1

// Switch masks
#define SW1_MASK        0x10    // PF4 (Switch 1)
#define SW2_MASK        0x01    // PF0 (Switch 2)
#define SW_MASK         ((unsigned long)(SW1_MASK | SW2_MASK))
#define SW_MASK_PCTL    0x000F000FUL

void portf_init(void)
{
    volatile unsigned long delay;
    SYSCTL_RCGC2_R |= 0x20;        // Enable clock to Port F
    delay = SYSCTL_RCGC2_R;        // Delay

    // Unlock PF0
    GPIO_PORTF_LOCK_R = 0x4C4F434B;
    GPIO_PORTF_CR_R |= 0x01;       // Commit register for PF0
    GPIO_PORTF_LOCK_R = 0;         // Re-lock

    /* LED init */
    GPIO_PORTF_AFSEL_R &= ~LED_MASK;
    GPIO_PORTF_PCTL_R &= ~LED_MASK_PCTL;
    GPIO_PORTF_AMSEL_R &= ~LED_MASK;
    GPIO_PORTF_DIR_R  |= LED_MASK;
    GPIO_PORTF_DEN_R  |= LED_MASK;

    /* Switch init */
    GPIO_PORTF_AFSEL_R &= ~SW_MASK;
    GPIO_PORTF_PCTL_R  &= ~SW_MASK_PCTL;
    GPIO_PORTF_AMSEL_R &= ~SW_MASK;
    GPIO_PORTF_DIR_R  &= ~SW_MASK;
    GPIO_PORTF_PUR_R  |= SW_MASK;   // Pull-up resistors
    GPIO_PORTF_DEN_R  |= SW_MASK;

    /* Switch interrupts */
    GPIO_PORTF_IM_R  &= ~SW_MASK;   // Mask during config
    GPIO_PORTF_IS_R  &= ~SW_MASK;   // Edge-sensitive
#if 0
    GPIO_PORTF_IBE_R &= ~SW_MASK;   // Single edge
    GPIO_PORTF_IEV_R &= ~SW_MASK;   // Falling edge
#else
    GPIO_PORTF_IBE_R |= SW_MASK;    // Both edges
#endif

    // NVIC setup (interrupt 30 for GPIOF)
    NVIC_PRI7_R = (NVIC_PRI7_R & 0xFF00FFFF) | (3 << 21);  // Priority 3
    NVIC_EN0_R  = 1 << 30;          // Enable IRQ 30

    GPIO_PORTF_ICR_R = SW_MASK;     // Clear flags
    GPIO_PORTF_IM_R |= SW_MASK;     // Unmask
}

/* GPIOF ISR */
void GPIOF_Handler(void)
{
    if (GPIO_PORTF_MIS_R & SW1_MASK)
    {
        GPIO_PORTF_DATA_R ^= LED_BLUE;
        GPIO_PORTF_ICR_R = SW1_MASK;   // Clear interrupt
    }
    if (GPIO_PORTF_MIS_R & SW2_MASK)
    {
        GPIO_PORTF_DATA_R ^= LED_RED;
        GPIO_PORTF_ICR_R = SW2_MASK;
    }
}

int main(void)
{
    portf_init();

    // Example SysTick setup
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_RELOAD_R  = 16000 * 500;   // 500 ms at 16 MHz
    NVIC_ST_CTRL_R    = 7;             // Enable SysTick, interrupts, system clock

    while (1)
    {
        // Main loop
    }
}
