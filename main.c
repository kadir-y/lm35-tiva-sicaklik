// LM35: +Vs -> VBUS (5V), Vout -> PE3 (AIN0), GND -> GND

#include "stdint.h"
#include "stdbool.h"
#include <stdio.h>
#include <string.h>

#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "inc/hw_gpio.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"
#include "driverlib/timer.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/uart.h"
#include "driverlib/adc.h"
#include "driverlib/debug.h"
#include "lcd.h"
#include "lib.h"

// ---------------- CLOCK ----------------
volatile int second, minute, hour;
volatile char clock_redraw = 0;
char clock_buffer[9];

void clock_update() {
    sprintf(clock_buffer, "%02d:%02d:%02d", hour, minute, second);
    LCD_GoTo(2, 0);
    LCD_Print(clock_buffer, 2, 0);
}

void clock_reset() {
    hour = 0; minute = 0; second = 0;
    clock_update();
}

void clock_set(uint8_t _hour, uint8_t _minute, uint8_t _second) {
    TimerDisable(TIMER0_BASE, TIMER_A);
    hour = _hour; minute = _minute; second = _second;
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerEnable(TIMER0_BASE, TIMER_A);
}

void timer_isr() {
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    if (++second == 60) {
        second = 0;
        if (++minute == 60) {
            minute = 0;
            if (++hour == 24) hour = 0;
        }
    }
    clock_redraw = 1;
}

// ---------------- ADC ----------------
uint32_t ui32ADC0Value[4];
volatile uint32_t ui32TempValueC;
volatile uint32_t ui32TempAvg;
volatile char temp_redraw = 0;

void adc_isr() {
    uint32_t avg;
    ADCIntClear(ADC0_BASE, 1);
    ADCSequenceDataGet(ADC0_BASE, 1, ui32ADC0Value);
    avg = (ui32ADC0Value[0] + ui32ADC0Value[1] + ui32ADC0Value[2] + ui32ADC0Value[3] + 2) / 4;
    ui32TempAvg = avg;
    ui32TempValueC = (avg * 330) / 4096;     // LM35 10 mV/°C, 3.3 V, 12 bit
    temp_redraw = 1;
}

void UART_Print(const char *s) {
    while (*s) UARTCharPut(UART0_BASE, *s++);
}

void main() {
    char temp_buffer[17];
    char buffer[32];
    char op = 0;
    char i = 0;

    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);

    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0));
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0));
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE));

    // ADC: PE3 (CH0), SS1, timer triggered, 4 samples
    GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_3);
    ADCSequenceDisable(ADC0_BASE, 1);
    ADCSequenceConfigure(ADC0_BASE, 1, ADC_TRIGGER_TIMER, 0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 0, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 1, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 2, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 3, ADC_CTL_CH0 | ADC_CTL_IE | ADC_CTL_END);
    ADCSequenceEnable(ADC0_BASE, 1);
    ADCIntClear(ADC0_BASE, 1);
    ADCIntRegister(ADC0_BASE, 1, adc_isr);
    ADCIntEnable(ADC0_BASE, 1);

    // UART0: 9600 8N1
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600,
        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);

    // Timer0A: 1 s, clock + ADC trigger
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
    TimerControlTrigger(TIMER0_BASE, TIMER_A, true);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerIntRegister(TIMER0_BASE, TIMER_A, timer_isr);

    LCD_Init();
    clock_reset();

    IntMasterEnable();
    TimerEnable(TIMER0_BASE, TIMER_A);

    while (1) {
        if (UARTCharsAvail(UART0_BASE)) {
            char c = UARTCharGet(UART0_BASE);

            // PC "Get Temperature": '?' -> "T:25,310\n"
            if (c == '?') {
                unsigned int t, raw;
                ADCIntDisable(ADC0_BASE, 1);
                t   = (unsigned int)ui32TempValueC;
                raw = (unsigned int)ui32TempAvg;
                ADCIntEnable(ADC0_BASE, 1);

                sprintf(temp_buffer, "T:%u,%u\n", t, raw);
                UART_Print(temp_buffer);
                continue;
            }

            if (i == 31 || c == '!' || c == '*') {
                memset(buffer, 0, sizeof(buffer));
                i = 0;
            }

            if (c != '!' && c != '*' && c != '=') {
                buffer[i++] = c;
            } else if (c == '!' || c == '*') {
                op = c;
            }

            if (c == '=') {
                if (op == '!') {                 // !12:34:56=
                    clock_set(
                        (buffer[0] - '0') * 10 + (buffer[1] - '0'),
                        (buffer[3] - '0') * 10 + (buffer[4] - '0'),
                        (buffer[6] - '0') * 10 + (buffer[7] - '0'));
                    clock_update();
                } else if (op == '*') {          // *hello=
                    LCD_Print("                ", 1, 1);
                    LCD_Print(buffer, 1, 1);
                }
            }
        }

        if (clock_redraw) {
            clock_redraw = 0;
            clock_update();
        }

        // New measurement: LCD only (no automatic send to PC)
        if (temp_redraw) {
            temp_redraw = 0;
            sprintf(temp_buffer, "%5u", (unsigned int)ui32TempAvg);   // raw ADC, 0-4095
            LCD_GoTo(2, 11);
            LCD_Print(temp_buffer, 2, 0);
        }
    }
}
