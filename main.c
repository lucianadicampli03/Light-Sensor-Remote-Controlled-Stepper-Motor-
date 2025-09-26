#include "driverlib.h"

// Global variables
unsigned int motorSeq = 0;
typedef enum { off, CW, CCW } MotorMode;
MotorMode currentMode = off;
Timer_A_initUpModeParam MyTimerA; // Timer A settings

// Function prototypes
void config(void);
void configTimerA(uint16_t, uint16_t);
void myMotorDriver(void);
void myMotorController(void);

// Main
void main(void)
{
    WDT_A_hold(WDT_A_BASE); // Stop watchdog timer
    config(); // Set up GPIOs
    configTimerA(62500, TIMER_A_CLOCKSOURCE_DIVIDER_8); // ~1s delay if SMCLK = 1MHz
    Timer_A_initUpMode(TIMER_A0_BASE, &MyTimerA);
    Timer_A_enableInterrupt(TIMER_A0_BASE);
    Timer_A_clearTimerInterrupt(TIMER_A0_BASE);
    Timer_A_startCounter(TIMER_A0_BASE, TIMER_A_UP_MODE);

    __enable_interrupt(); // Enable global interrupts

    while (1)
    {
        __low_power_mode_0(); // Sleep until timer interrupt
    }
}

// GPIO and button setup
void config(void)
{
    // Output LEDs
    GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN0); // RED LP
    GPIO_setAsOutputPin(GPIO_PORT_P3, GPIO_PIN6); // RED MKII
    GPIO_setAsOutputPin(GPIO_PORT_P3, GPIO_PIN5); // GREEN MKII
    GPIO_setAsOutputPin(GPIO_PORT_P3, GPIO_PIN4); // BLUE MKII
    GPIO_setAsOutputPin(GPIO_PORT_P3, GPIO_PIN7); // mirror RED LP

    // Input buttons
    GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P4, GPIO_PIN3); // S1
    GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P4, GPIO_PIN2); // S2

    PMM_unlockLPM5();

    // Clear LEDs
    GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
    GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
    GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN5);
    GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN4);
    GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
}

// Stepper motor driver
void myMotorDriver(void)
{
    switch (motorSeq)
    {
    case 0:
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7); // A = ON
        GPIO_setOutputHighOnPin(GPIO_PORT_P1, GPIO_PIN0); // LP RED
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN5);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN4);
        break;

    case 1:
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7);
        GPIO_setOutputHighOnPin(GPIO_PORT_P1, GPIO_PIN0);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6); // B = ON
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN5);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN4);
        break;

    case 2:
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
        GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN5);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN4);
        break;

    case 3:
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
        GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN5);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN4); // ABAR = ON
        break;

    case 4:
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
        GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN5);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN4);
        break;

    case 5:
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
        GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN5);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN4);
        break;

    case 6:
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
        GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN5);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN4);
        break;

    case 7:
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7);
        GPIO_setOutputHighOnPin(GPIO_PORT_P1, GPIO_PIN0);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
        GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN5);
        GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN4);
        break;

    default:
        break;
    }
}

// Handles step logic based on buttons
void myMotorController(void)
{
    uint8_t s1 = GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN3);
    uint8_t s2 = GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN2);

    if (!s1 && !s2) // both LOW
    {
        currentMode = off;
        motorSeq = 0;
    }
    else if (!s1 && s2) // CW
    {
        currentMode = CW;
        motorSeq = (motorSeq + 1) % 8;
    }
    else if (s1 && !s2) // CCW
    {
        currentMode = CCW;
        motorSeq = (motorSeq - 1 + 8) % 8;
    }
    else // both HIGH (standby)
    {
        currentMode = off;
    }

    myMotorDriver(); // update LEDs
}

// Timer configuration for interrupt delay
void configTimerA(uint16_t delayValue, uint16_t clockDividerValue)
{
    MyTimerA.clockSource = TIMER_A_CLOCKSOURCE_SMCLK;
    MyTimerA.clockSourceDivider = clockDividerValue;
    MyTimerA.timerPeriod = delayValue;
    MyTimerA.timerClear = TIMER_A_DO_CLEAR;
    MyTimerA.timerInterruptEnable_TAIE = TIMER_A_TAIE_INTERRUPT_ENABLE;
    MyTimerA.startTimer = false;
}

// Timer A0 ISR
#pragma vector = TIMER0_A1_VECTOR
__interrupt void Timer_A_ISR(void)
{
    Timer_A_clearTimerInterrupt(TIMER_A0_BASE);
    Timer_A_stop(TIMER_A0_BASE);
    myMotorController(); // call logic
    __low_power_mode_off_on_exit(); // wake CPU
}
