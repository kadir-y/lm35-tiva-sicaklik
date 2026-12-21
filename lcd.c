/*
 * lcd.c
 *
 *  Created on: 4 Nov 2026
 *      Author: kdryl
 */

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "inc/hw_gpio.h"
#include "lcd.h"
#include "lib.h"

void send_0x30 () {
    SysCtlDelay(100000);

    // rs = 0
    GPIOPinWrite(LCDPORT, RS, 0);

    // send 30 hex
    GPIOPinWrite(LCDPORT, D4|D5|D6|D7, 0x30);

    // pulse enable
    GPIOPinWrite(LCDPORT, E, E);
    SysCtlDelay(1000);
    GPIOPinWrite(LCDPORT, E, 0);
}

void synchronize () {
    send_0x30();
    send_0x30();
    send_0x30();
}

void apply () {
    GPIOPinWrite(LCDPORT, E, E);
    delay_us(80);
    GPIOPinWrite(LCDPORT, E, 0);
    delay_us(80);
}

void LCD_Command (uint8_t command) {
    GPIOPinWrite(LCDPORT, RS, 0);
    GPIOPinWrite(LCDPORT, D4|D5|D6|D7, command); // high nibble first
    apply();

    GPIOPinWrite(LCDPORT, RS, 0);
    GPIOPinWrite(LCDPORT, D4|D5|D6|D7, (command & 0x0f) << 4); // then the low nibble
    apply();
}

void LCD_FunctionSet(uint8_t DL, uint8_t N, uint8_t F) {
    GPIOPinWrite(LCDPORT, D4|D5|D6|D7, D5); // switch to 4-bit mode 0x20 => 32
    apply();

    LCD_Command((1<<5 | DL<<4 | N<<3 | F<<2));
}

void LCD_Clear() {
    LCD_Command(0x1);
    delay_ms(3);
}

void LCD_Init () {
    SysCtlPeripheralEnable(LCDPORTENABLE);
    while (!SysCtlPeripheralReady(LCDPORTENABLE));

    GPIOPinTypeGPIOOutput(LCDPORT, 0xff); // set all pins as output

    synchronize();

    // continue with the settings
    // using lcd commands
    LCD_FunctionSet(0, 1, 0); // 2-line row/column setting, actually writes 0x40
    LCD_Command(0x6); // cursor moves right automatically each time // Entry mode 110
    LCD_Command(8|4|0|0); // TURN THE DISPLAY ON
    LCD_Clear();
}

void LCD_Char(char ASCII_CODE) {
    GPIOPinWrite(LCDPORT, RS, RS);
    GPIOPinWrite(LCDPORT, D7|D6|D5|D4, ASCII_CODE);
    apply();
    GPIOPinWrite(LCDPORT, D4|D5|D6|D7, ASCII_CODE << 4); // low nibble
    apply();
}

void LCD_GoTo (uint8_t row, uint8_t col) {
    uint8_t position = (row-1)*0x40+col;
    LCD_Command((1<<7) | position);
}

void LCD_Print(char text[], uint8_t row, uint8_t center) {
    uint8_t i = 0;
    for (; text[i] != '\0'; i++);
    if (center == 1) {
        LCD_GoTo(row, ((16 - i)/2 ));
    }
    i = 0;
    for (; text[i] != '\0'; i++) {
        LCD_Char(text[i]);
    }
}

void LCD_ScrollText(char text[], uint8_t row) {
    uint8_t length = 0;
    uint8_t i = 0;

    for (; text[length] != '\0'; length++);

    LCD_GoTo(row, 16);
    LCD_Print(text, 0, 0);

    for (; i < length + 16; i++) {
        LCD_Command(0b11000);
        delay_ms(300);
    }
    LCD_Command(0x02); // return cursor home
    delay_ms(3);
}

void LCD_ScrollText2(char text[], uint8_t row) {
    uint8_t length = 0;
    uint8_t i = 0;

    for (; text[length] != '\0'; length++);

    LCD_GoTo(row, 16);
    LCD_Print(text, 0, 0);

    for (; i < length + 16; i++) {
        LCD_Command(0b11000);
        delay_ms(200);
    }
    i = 0;
    for (; i < length + 16; i++) {
          LCD_Command(0b11100);
          delay_ms(200);
     }
    //LCD_Command(0x02); // return cursor home
}

void LCD_SetCursor(uint8_t on) {
    if (on == 1) {
        LCD_Command(0x0F);
    } else {
        LCD_Command(0x0C);
    }

}
