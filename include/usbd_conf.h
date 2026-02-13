#ifndef __USBD_CONF__H__
#define __USBD_CONF__H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stm32f1xx.h"
#include "stm32f1xx_hal.h"

#define USBD_MAX_NUM_INTERFACES     1
#define USBD_MAX_NUM_CONFIGURATION     1
#define USBD_MAX_STR_DESC_SIZ     512
#define USBD_DEBUG_LEVEL     0
#define USBD_SELF_POWERED     1
#define HID_FS_BINTERVAL     0xA

#define DEVICE_FS 		0

#define USBD_malloc         (uint32_t *)USBD_static_malloc
#define USBD_free           USBD_static_free
#define USBD_memset         /* Not used */
#define USBD_memcpy         /* Not used */
#define USBD_Delay          HAL_Delay

void *USBD_static_malloc(uint32_t size);
void USBD_static_free(void *p);

#endif
