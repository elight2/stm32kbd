
#include "usbd_desc.h"
#include "usbd_ctlreq.h"

uint8_t * my_GetDeviceDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * my_GetLangIDStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * my_GetManufacturerStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * my_GetProductStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * my_GetSerialStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * my_GetConfigurationStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * my_GetInterfaceStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);

USBD_DescriptorsTypeDef my_UsbDesc = {
    my_GetDeviceDescriptor,
    my_GetLangIDStrDescriptor,
    my_GetManufacturerStrDescriptor,
    my_GetProductStrDescriptor,
    my_GetSerialStrDescriptor,
    my_GetConfigurationStrDescriptor,
    my_GetInterfaceStrDescriptor
};

const uint16_t my_USBD_VID = 0;
const uint16_t my_USBD_LANGID_STRING = 2052;
const uint16_t my_USBD_MANUFACTURER_STRING[] = {8 | (USB_DESC_TYPE_STRING << 8), L'罗', L'德', L'岛'};
const uint16_t my_USBD_PID_FS = 0;
const uint16_t my_USBD_PRODUCT_STRING_FS[] = {14 | (USB_DESC_TYPE_STRING << 8), L'P', L'R', L'T', L'S', L'终', L'端'};
const uint16_t my_USBD_CONFIGURATION_STRING_FS[] = {8 | (USB_DESC_TYPE_STRING << 8), L'不', L'知', L'道'};
const uint16_t my_USBD_INTERFACE_STRING_FS[] = {8 | (USB_DESC_TYPE_STRING << 8), L'不', L'知', L'道'};
const uint16_t my_Seriel[] = {18 | (USB_DESC_TYPE_STRING << 8), L'你', L'见', L'过', L'中', L'文', L'串', L'号', L'吗'};

__ALIGN_BEGIN uint8_t USBD_FS_DeviceDesc[USB_LEN_DEV_DESC] __ALIGN_END = {
  0x12,                       /*bLength */
  USB_DESC_TYPE_DEVICE,       /*bDescriptorType*/
  0x00,                       /*bcdUSB */
  0x02,
  0x00,                       /*bDeviceClass*/
  0x00,                       /*bDeviceSubClass*/
  0x00,                       /*bDeviceProtocol*/
  USB_MAX_EP0_SIZE,           /*bMaxPacketSize*/
  LOBYTE(my_USBD_VID),           /*idVendor*/
  HIBYTE(my_USBD_VID),           /*idVendor*/
  LOBYTE(my_USBD_PID_FS),        /*idProduct*/
  HIBYTE(my_USBD_PID_FS),        /*idProduct*/
  0x00,                       /*bcdDevice rel. 2.00*/
  0x02,
  USBD_IDX_MFC_STR,           /*Index of manufacturer  string*/
  USBD_IDX_PRODUCT_STR,       /*Index of product string*/
  USBD_IDX_SERIAL_STR,        /*Index of serial number string*/
  USBD_MAX_NUM_CONFIGURATION  /*bNumConfigurations*/
};

__ALIGN_BEGIN uint8_t USBD_LangIDDesc[USB_LEN_LANGID_STR_DESC] __ALIGN_END = {
     USB_LEN_LANGID_STR_DESC,
     USB_DESC_TYPE_STRING,
     LOBYTE(my_USBD_LANGID_STRING),
     HIBYTE(my_USBD_LANGID_STRING)
};

uint8_t * my_GetDeviceDescriptor(USBD_SpeedTypeDef speed, uint16_t *length) {
    *length=sizeof(USBD_FS_DeviceDesc);
    return USBD_FS_DeviceDesc;
}

uint8_t  * my_GetLangIDStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length) {
    *length=sizeof(USBD_LangIDDesc);
    return USBD_LangIDDesc;
}

uint8_t  * my_GetManufacturerStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length) {
    *length=my_USBD_MANUFACTURER_STRING[0] & 0xFF;
    return (uint8_t*)my_USBD_MANUFACTURER_STRING;
}

uint8_t  * my_GetProductStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length) {
    *length=my_USBD_PRODUCT_STRING_FS[0] & 0xFF;
    return (uint8_t*)my_USBD_PRODUCT_STRING_FS;
}

uint8_t  * my_GetSerialStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length) {
    *length=my_Seriel[0] & 0xFF;
    return (uint8_t*)my_Seriel;
}

uint8_t  * my_GetConfigurationStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length) {
    *length=my_USBD_CONFIGURATION_STRING_FS[0] & 0xFF;
    return (uint8_t*)my_USBD_CONFIGURATION_STRING_FS;
}

uint8_t  * my_GetInterfaceStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length) {
    *length=my_USBD_INTERFACE_STRING_FS[0] & 0xFF;
    return (uint8_t*)my_USBD_INTERFACE_STRING_FS;
}
