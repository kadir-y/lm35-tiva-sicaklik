/*
 * lcd.h
 *
 *  Created on: 4 Nov 2026
 *      Author: kdryl
 */

#ifndef LCD_H_
#define LCD_H_

#define LCDPORT         GPIO_PORTB_BASE
#define LCDPORTENABLE   SYSCTL_PERIPH_GPIOB
#define RS              GPIO_PIN_0
#define E               GPIO_PIN_1
#define D4              GPIO_PIN_4
#define D5              GPIO_PIN_5
#define D6              GPIO_PIN_6
#define D7              GPIO_PIN_7

void LCD_Command(uint8_t command);
// rs = 0
// write data on d4 - d7
// and pulse enable

void LCD_Char(char);
// rs = 1
// write data on d4 - d7
// and pulse enable

void LCD_Init();
// Entry mode set   0 0 0 0 0 0 0 1 I/D S   40uS
// Display on/off   0 0 0 0 0 0 1 D C B     40uS
// Cursor shift     0 0 0 0 0 1 S/C R/L * * 40uS

void LCD_FunctionSet(uint8_t, uint8_t, uint8_t); // DL, N, F
// dl = 0 1
// n = 0 1
// f = 0 1

void LCD_Clear();
// rs = 0
// write 01h on d4 - d7
// and pulse enable

void LCD_GoTo(uint8_t, uint8_t);
// LCD_GoTo(1,5) => go to address 85h
// LCD_GoTo(2,7) => go to address C7h

void LCD_Print(char[], uint8_t, uint8_t);

void LCD_ScrollText(char[], uint8_t);

void LCD_ScrollText2(char[], uint8_t);

void LCD_SetCursor(uint8_t);

#endif /* LCD_H_ */
