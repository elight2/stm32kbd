#include "usbd_hid.h"
#include "usbd_ctlreq.h"
#include "usbd_def.h"
#include <string.h>

#define CONFIG_DESC_SIZE 0x09
#define INTERFACE_DESC_SIZE 0x09
#define HID_DESC_SIZE 0x09
#define ENDPOINT_DESC_SIZE 0x07
#define REPORT_SIZE 63

#define EP_ADDR 0x81
#define EP_TYPE 0x03
#define EP_MAX_PKG_SIZE 0x08
#define HID_DESC_TYPE 0x21
#define REPORT_DESC_TYPE 0x22

static uint8_t  USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t  USBD_HID_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t  USBD_HID_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);
static uint8_t  *USBD_HID_GetFSCfgDesc(uint16_t *length);
static uint8_t  USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum);

USBD_ClassTypeDef USBD_HID = {
    USBD_HID_Init,
    USBD_HID_DeInit,
    USBD_HID_Setup,
    NULL,
    NULL,
    USBD_HID_DataIn,
    NULL,
    NULL,
    NULL,
    NULL,
    USBD_HID_GetFSCfgDesc,
    USBD_HID_GetFSCfgDesc,
    USBD_HID_GetFSCfgDesc,
    NULL
};

__ALIGN_BEGIN static uint8_t UsbHidReportDesc[REPORT_SIZE] __ALIGN_END = {
    0x05, 0x01,
    0x09, 0x06,
    0xa1, 0x01,
    0x05, 0x07,
    0x19, 0xe0,
    0x29, 0xe7,
    0x15, 0x00,
    0x25, 0x01,
    0x75, 0x01,
    0x95, 0x08,
    0x81, 0x02,
    0x95, 0x01,
    0x75, 0x08,
    0x81, 0x01,
    0x95, 0x05,
    0x75, 0x01,
    0x05, 0x08, 
    0x19, 0x01,
    0x29, 0x05,
    0x91, 0x02,
    0x95, 0x01,
    0x75, 0x03,
    0x91, 0x01,
    0x95, 0x06,
    0x75, 0x08,
    0x15, 0x00,
    0x25, 0x65,
    0x05, 0x07,
    0x19, 0x00,
    0x29, 0x65,
    0x81, 0x00,
    0xc0
};

__ALIGN_BEGIN static uint8_t UsbHidConfigDesc[CONFIG_DESC_SIZE + INTERFACE_DESC_SIZE + HID_DESC_SIZE + ENDPOINT_DESC_SIZE] __ALIGN_END = {
    // Configuration Descriptor
    CONFIG_DESC_SIZE,
    0x02,
    LOBYTE(sizeof(UsbHidConfigDesc)),
    HIBYTE(sizeof(UsbHidConfigDesc)),
    0x01,
    0x01,
    0x00,
    0xA0,
    0x32,

    // Interface Descriptor
    INTERFACE_DESC_SIZE,
    0x04,
    0x00,
    0x00,
    0x01,
    0x03,
    0x01,
    0x01,
    0x00,

    // HID Descriptor
    HID_DESC_SIZE,
    HID_DESC_TYPE,
    LOBYTE(0x0111),
    HIBYTE(0x0111),
    0x00,
    0x01,
    REPORT_DESC_TYPE,
    LOBYTE(REPORT_SIZE),
    HIBYTE(REPORT_SIZE),

    // Endpoint Descriptor
    ENDPOINT_DESC_SIZE,
    0x05,
    EP_ADDR,
    EP_TYPE,
    LOBYTE(EP_MAX_PKG_SIZE),
    HIBYTE(EP_MAX_PKG_SIZE),
    0x01
};

__ALIGN_BEGIN static uint8_t UsbHidHidDesc[HID_DESC_SIZE] __ALIGN_END  = {0};

static uint8_t USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx) {
    memcpy(UsbHidHidDesc, UsbHidConfigDesc + CONFIG_DESC_SIZE + INTERFACE_DESC_SIZE, HID_DESC_SIZE);
    USBD_LL_OpenEP(pdev, EP_ADDR, EP_TYPE, EP_MAX_PKG_SIZE);
    pdev->ep_in[EP_ADDR & 0xFU].is_used = 1U;
    pdev->pClassData = USBD_malloc(sizeof(USBD_HID_HandleTypeDef));
    if (pdev->pClassData == NULL)
        return USBD_FAIL;
    ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;
    return USBD_OK;
}

static uint8_t USBD_HID_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx){
    USBD_LL_CloseEP(pdev, EP_ADDR);
    pdev->ep_in[EP_ADDR & 0xFU].is_used = 0U;
    if (pdev->pClassData != NULL){
        USBD_free(pdev->pClassData);
        pdev->pClassData = NULL;
    }
    return USBD_OK;
}

static uint8_t USBD_HID_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req) {
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *) pdev->pClassData;
    uint16_t len = 0U;
    uint8_t *pbuf = NULL;
    uint16_t status_info = 0U;
    USBD_StatusTypeDef ret = USBD_OK;
    switch (req->bmRequest & USB_REQ_TYPE_MASK) {
        case USB_REQ_TYPE_CLASS :
        switch (req->bRequest) {
            case HID_REQ_SET_PROTOCOL:
            hhid->Protocol = (uint8_t)(req->wValue);
            break;
            case HID_REQ_GET_PROTOCOL:
            USBD_CtlSendData(pdev, (uint8_t *)(void *)&hhid->Protocol, 1U);
            break;
            case HID_REQ_SET_IDLE:
            hhid->IdleState = (uint8_t)(req->wValue >> 8);
            break;
            case HID_REQ_GET_IDLE:
            USBD_CtlSendData(pdev, (uint8_t *)(void *)&hhid->IdleState, 1U);
            break;
            default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;
        case USB_REQ_TYPE_STANDARD:
        switch (req->bRequest) {
            case USB_REQ_GET_STATUS:
            if (pdev->dev_state == USBD_STATE_CONFIGURED)
                USBD_CtlSendData(pdev, (uint8_t *)(void *)&status_info, 2U);
            else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;
            case USB_REQ_GET_DESCRIPTOR:
            if (req->wValue >> 8 == REPORT_DESC_TYPE) {
                len = MIN(REPORT_SIZE, req->wLength);
                pbuf = UsbHidReportDesc;
            }
            else if (req->wValue >> 8 == HID_DESC_TYPE) {
                pbuf = UsbHidHidDesc;
                len = MIN(HID_DESC_SIZE, req->wLength);
            }
            else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
                break;
            }
            USBD_CtlSendData(pdev, pbuf, len);
            break;
            case USB_REQ_GET_INTERFACE :
            if (pdev->dev_state == USBD_STATE_CONFIGURED)
                USBD_CtlSendData(pdev, (uint8_t *)(void *)&hhid->AltSetting, 1U);
            else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;
            case USB_REQ_SET_INTERFACE :
            if (pdev->dev_state == USBD_STATE_CONFIGURED)
                hhid->AltSetting = (uint8_t)(req->wValue);
            else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;
            default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;
        default:
        USBD_CtlError(pdev, req);
        ret = USBD_FAIL;
        break;
    }
    return ret;
}

uint8_t USBD_HID_SendReport(USBD_HandleTypeDef  *pdev, uint8_t *report, uint16_t len) {
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;
    if (pdev->dev_state == USBD_STATE_CONFIGURED) {
        if (hhid->state == HID_IDLE) {
        hhid->state = HID_BUSY;
        USBD_LL_Transmit(pdev, EP_ADDR, report, len);
        }
    }
    return USBD_OK;
}

static uint8_t  *USBD_HID_GetFSCfgDesc(uint16_t *length) {
    *length = sizeof(UsbHidConfigDesc);
    return UsbHidConfigDesc;
}

static uint8_t  USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum) {
    ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;
    return USBD_OK;
}
