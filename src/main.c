#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_rcc.h"
#include "usbd_core.h"
#include "usbd_hid.h"
#include <sys/_types.h>
#include "KbdScanner.h"

void SysTick_Handler(void) {
  	HAL_IncTick();
}

void my_SystemClock_Config(void) {
	RCC_OscInitTypeDef oscInit = {0};
	oscInit.OscillatorType = RCC_OSCILLATORTYPE_HSE;
	oscInit.HSEState = RCC_HSE_ON;
	oscInit.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
	oscInit.PLL.PLLState = RCC_PLL_ON;
	oscInit.PLL.PLLSource = RCC_PLLSOURCE_HSE;
	oscInit.PLL.PLLMUL = RCC_PLL_MUL9;
	HAL_RCC_OscConfig(&oscInit);

	RCC_ClkInitTypeDef clkInit = {0};
	clkInit.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_SYSCLK;
	clkInit.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	clkInit.AHBCLKDivider = RCC_SYSCLK_DIV1;
	clkInit.APB1CLKDivider = RCC_HCLK_DIV2;
	clkInit.APB2CLKDivider = RCC_HCLK_DIV1;
	HAL_RCC_ClockConfig(&clkInit, FLASH_LATENCY_2);

	RCC_PeriphCLKInitTypeDef periphInit = {0};
	periphInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
	periphInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
	HAL_RCCEx_PeriphCLKConfig(&periphInit);
}

void pc13LedFlash500ms(void) {
	HAL_Init();
	__HAL_RCC_GPIOC_CLK_ENABLE();
	GPIO_InitTypeDef init;
	init.Pin=GPIO_PIN_13;
	init.Mode=GPIO_MODE_OUTPUT_PP;
	init.Pull=GPIO_NOPULL;
	init.Speed=GPIO_SPEED_LOW;
	HAL_GPIO_Init(GPIOC, &init);
	while (1) {
		HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
		HAL_Delay(500);
	}
}

extern USBD_DescriptorsTypeDef my_UsbDesc;
USBD_HandleTypeDef my_UsbHandle;
extern PCD_HandleTypeDef my_UsbPcdHandle;
void USB_LP_CAN1_RX0_IRQHandler(void) {
	HAL_PCD_IRQHandler(&my_UsbPcdHandle);
}

void Error_Handler(void) {}

const unsigned char UsbIndex = 0;

int main(void)
{
	HAL_Init();
	my_SystemClock_Config();
	
	USBD_Init(&my_UsbHandle, &my_UsbDesc, UsbIndex);
	USBD_RegisterClass(&my_UsbHandle, &USBD_HID);
	USBD_Start(&my_UsbHandle);

	startKbdScan(&my_UsbHandle);
}
