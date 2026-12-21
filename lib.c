#include <stdint.h>
#include <stdbool.h>
#include "driverlib/sysctl.h"
#include "lib.h"

void delay_ms(uint32_t ms) { SysCtlDelay((SysCtlClockGet() / 3000) * ms); }
void delay_us(uint32_t us) { SysCtlDelay((SysCtlClockGet() / 3000 / 1000) * us); };
