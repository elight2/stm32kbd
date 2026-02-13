#include "KbdScanner.h"
#include "cmsis_gcc.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_def.h"
#include "stm32f1xx_hal_gpio.h"
#include "usbd_def.h"
#include "usbd_hid.h"
#include <string.h>
#include <sys/_intsup.h>

// args per pin
typedef struct {
	GPIO_TypeDef* gpioGroup;
	unsigned short gpioPin;
} KbdPinArg;

// locations of all pins
#define KbdPinCount 26
const KbdPinArg kbdPins[KbdPinCount] = {
    {GPIOC, GPIO_PIN_13},
	{GPIOA, GPIO_PIN_0},
	{GPIOA, GPIO_PIN_1},
	{GPIOA, GPIO_PIN_2},
	{GPIOA, GPIO_PIN_3},
	{GPIOA, GPIO_PIN_4},
	{GPIOA, GPIO_PIN_5},
	{GPIOA, GPIO_PIN_6},
    {GPIOA, GPIO_PIN_7},
	{GPIOB, GPIO_PIN_0},
	{GPIOB, GPIO_PIN_1},
	{GPIOB, GPIO_PIN_10},
	{GPIOB, GPIO_PIN_11},
	{GPIOB, GPIO_PIN_9},
	{GPIOB, GPIO_PIN_8},
	{GPIOB, GPIO_PIN_7},
	{GPIOB, GPIO_PIN_6},
	{GPIOB, GPIO_PIN_5},
	{GPIOB, GPIO_PIN_4},
	{GPIOB, GPIO_PIN_3},
	{GPIOA, GPIO_PIN_15},
	{GPIOA, GPIO_PIN_8},
	{GPIOB, GPIO_PIN_15},
	{GPIOB, GPIO_PIN_14},
	{GPIOB, GPIO_PIN_13},
	{GPIOB, GPIO_PIN_12}
};

// locations of write pins
#define KbdOutPinCount 8
const KbdPinArg KbdOutPins[KbdOutPinCount] = {
	kbdPins[11],
    kbdPins[12],
    kbdPins[14],
    kbdPins[15],
    kbdPins[18],
    kbdPins[20],
    kbdPins[21],
    kbdPins[22]
};

// locations of read pins
#define KbdInPinCount 18
const KbdPinArg KbdInPins[KbdInPinCount] = {
	kbdPins[0],
    kbdPins[1],
    kbdPins[2],
    kbdPins[3],
    kbdPins[4],
    kbdPins[5],
    kbdPins[6],
    kbdPins[7],
    kbdPins[8],
    kbdPins[9],
    kbdPins[10],
    kbdPins[13],
    kbdPins[16],
    kbdPins[17],
    kbdPins[19],
    kbdPins[23],
    kbdPins[24],
    kbdPins[25],
};

void kbdInitGpio(GPIO_TypeDef *group, unsigned short pin, unsigned char isOut) {
    GPIO_InitTypeDef init = {0};
	init.Pin = pin;
    if (isOut == 1) {
	    init.Mode = GPIO_MODE_OUTPUT_PP;
	    init.Pull = GPIO_NOPULL;
    }
    else {
	    init.Mode = GPIO_MODE_INPUT;
        init.Pull = GPIO_PULLUP;
    }
	init.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(group, &init);
}

unsigned char KeyMap[KbdOutPinCount][KbdInPinCount] = {
    {0,0x45,0x2A,0x21,0x3E,0x23,0x13,0x1F,0x05,0x3A,0x29,0,0x39,0,0x2C,0,0,0},
    {0x4F,0x44,0x20,0x4C,0x22,0x0C,0x1E,0x3F,0x34,0x25,0x2B,0x10,0x5E,0,0,0,0,0},
    {0x50,0x35,0x61,0x49,0x12,0x3C,0,0x41,0x58,0x40,0x33,0,0x5C,0,0,0,0,0},
    {0x59,0x51,0x18,0x5D,0x11,0,0,0x16,0,0x17,0,0,0x53,0x5A,0,0,0,0},
    {0,0x52,0x57,0x3D,0x42,0x38,0x07,0x2F,0x3B,0x26,0x15,0x0F,0,0x60,0,0,0,0},
    {0x5B,0x06,0x28,0x5F,0x46,0x04,0x24,0,0x0B,0x30,0x27,0x08,0,0,0,0,0,0},
    {0x2E,0x4A,0x1B,0x43,0x19,0,0x37,0x36,0x09,0x0D,0x1C,0x2D,0x1A,0x56,0,0,0,0},
    {0x0A,0x4D,0x65,0x14,0,0x31,0x55,0x54,0x63,0x62,0x0E,0x4E,0x4B,0x1D,0,0,0,0}
};
unsigned char KeyMapFn[KbdOutPinCount][KbdInPinCount] = {0};

/*f1-f12:
0 9
4 8
2 5
4 3
0 4
1 7
2 9
2 7
4 4
6 3
1 1
0 1
pgup/pause: 7 12
pgdn/break: 7 11
prtsc/sysrq: 5 4
ins/scrlk: 2 3*/
void initFnMap() {
    memcpy(KeyMapFn, KeyMap, KbdOutPinCount * KbdInPinCount);
    // f1-f12
    KeyMapFn[2][5] = 0x7F;
    // other
    KeyMapFn[5][4] = 0x46;
    KeyMapFn[2][3] = 0x47;
    KeyMapFn[7][12] = 0x48;
    KeyMapFn[7][11] = 0x48;
}

// scan vars
__ALIGN_BEGIN static uint8_t KbdReportT[8] __ALIGN_END = {0};
unsigned char countedKeys = 0;
unsigned char fnPressed = 0;
unsigned char pressedLines[6][2] = {0};

void recordKey(unsigned char outPinIndex, unsigned char inPinIndex) {
    if (outPinIndex == 1 && inPinIndex == 15) // l shift
        KbdReportT[0] |= 0x02;
    else if (outPinIndex == 0 && inPinIndex == 15) // r shift
        KbdReportT[0] |= 0x20;
    else if (outPinIndex == 1 && inPinIndex == 17) // l ctrl
        KbdReportT[0] |= 0x01;
    else if (outPinIndex == 0 && inPinIndex == 17) // r ctrl
        KbdReportT[0] |= 0x10;
    else if (outPinIndex == 1 && inPinIndex == 16) // l alt
        KbdReportT[0] |= 0x04;
    else if (outPinIndex == 0 && inPinIndex == 16) // r alt
        KbdReportT[0] |= 0x40;
    else if (outPinIndex == 7 && inPinIndex == 14) // l meta
        KbdReportT[0] |= 0x08;
    else if (outPinIndex == 4 && inPinIndex == 0)
        fnPressed = 1;
    else {
        // check full
        if (countedKeys == 6)
            return;

        if (KeyMap[outPinIndex][inPinIndex] == 0)
            return;
                    
        // add key
        pressedLines[countedKeys][0] = outPinIndex;
        pressedLines[countedKeys][1] = inPinIndex;
        countedKeys++;
    }
}

unsigned char connectedLines[KbdOutPinCount][KbdInPinCount] = {0};

void startKbdScan(USBD_HandleTypeDef *usbDeviceHandle) {
    //init
    __HAL_RCC_AFIO_CLK_ENABLE();
	__HAL_AFIO_REMAP_SWJ_NOJTAG();
    // init
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();
    // init
    for (unsigned char i = 0; i < KbdOutPinCount; i++) {
        kbdInitGpio(KbdOutPins[i].gpioGroup, KbdOutPins[i].gpioPin, 1);
        HAL_GPIO_WritePin(KbdOutPins[i].gpioGroup, KbdOutPins[i].gpioPin, GPIO_PIN_SET);
    }
    // init
    for (unsigned char i = 0; i < KbdInPinCount; i++)
        kbdInitGpio(KbdInPins[i].gpioGroup, KbdInPins[i].gpioPin, 0);
    // init
    initFnMap();

    // scan vars
    
    // main loop
    while (1) {
        // reset vars
        memset(KbdReportT, 0, 8);
        memset(pressedLines, 0, 12);
        memset(connectedLines, 0, KbdOutPinCount * KbdInPinCount);
        countedKeys = 0;
        fnPressed = 0;

        // scan single lines
        for (unsigned char i = 0; i < KbdOutPinCount; i++) {
            // reset out pins
            HAL_GPIO_WritePin(KbdOutPins[i].gpioGroup, KbdOutPins[i].gpioPin, GPIO_PIN_RESET);
            __NOP();

            for (unsigned char j = 0; j < KbdInPinCount; j++) {
                // check in pins
                if (HAL_GPIO_ReadPin(KbdInPins[j].gpioGroup, KbdInPins[j].gpioPin) == GPIO_PIN_RESET) {
                    connectedLines[i][j] = 1;
                    recordKey(i, j);
                }
            }

            HAL_GPIO_WritePin(KbdOutPins[i].gpioGroup, KbdOutPins[i].gpioPin, GPIO_PIN_SET);
        }

        // scan double lines
        // for (unsigned char i = 0; i < KbdOutPinCount; i++) {
        //     for (unsigned char j = i + 1; j < KbdOutPinCount; j++) {
        //         HAL_GPIO_WritePin(KbdOutPins[i].gpioGroup, KbdOutPins[i].gpioPin, GPIO_PIN_RESET);
        //         HAL_GPIO_WritePin(KbdOutPins[j].gpioGroup, KbdOutPins[j].gpioPin, GPIO_PIN_RESET);
        //         __NOP();

        //         for (unsigned char k = 0; k < KbdInPinCount; k++) {
        //             if (HAL_GPIO_ReadPin(KbdInPins[k].gpioGroup, KbdInPins[k].gpioPin) == GPIO_PIN_RESET) {
        //                 if (connectedLines[i][k] == 0 && connectedLines[j][k] == 0) {
        //                     recordKey(i, k);
        //                     recordKey(j, k);
        //                 }
        //             }
        //         }

        //         HAL_GPIO_WritePin(KbdOutPins[i].gpioGroup, KbdOutPins[i].gpioPin, GPIO_PIN_SET);
        //         HAL_GPIO_WritePin(KbdOutPins[j].gpioGroup, KbdOutPins[j].gpioPin, GPIO_PIN_SET);
        //     }
        // }

        // map keys
        for (unsigned char i = 0; i < countedKeys; i++) {
            if (fnPressed)
                KbdReportT[i + 2] = KeyMapFn[pressedLines[i][0]][pressedLines[i][1]];
            else
                KbdReportT[i + 2] = KeyMap[pressedLines[i][0]][pressedLines[i][1]];
        }

        USBD_HID_SendReport(usbDeviceHandle, KbdReportT, sizeof(KbdReportT));
        HAL_Delay(1);
    }
}
