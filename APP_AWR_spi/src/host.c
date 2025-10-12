#include "xspips.h"
#include "xparameters.h"
#include "host.h"
#include <stdint.h>
#include <stdio.h>
#include "xgpiops.h"
#include "xil_exception.h"
#include "xscugic.h"
#include "ti/control/mmwavelink/include/rl_messages.h"
#include "./ti/control/mmwavelink/mmwavelink.h"

#define SPI0_DEVICE_ID   XPAR_XSPIPS_0_DEVICE_ID
#define SPI1_DEVICE_ID   XPAR_XSPIPS_1_DEVICE_ID
#define INTC_DEVICE_ID	 XPAR_SCUGIC_SINGLE_DEVICE_ID

#define GPIO_DEVICE_ID   XPAR_XGPIOPS_0_DEVICE_ID
#define RESET_PIN_0      54
#define RESET_PIN_1      56
#define IRQ_PIN_0        55
#define IRQ_PIN_1        57
#define GPIO_BANK	XGPIOPS_BANK0  /* Bank 0 of the GPIO Device */


static XSpiPs Spi0, Spi1;
static XGpioPs Gpio;
static XScuGic Intc;

uint64_t computeCRC(uint8_t *p, uint32_t len, uint8_t width);

// SPI打开
rlComIfHdl_t Host_spiOpen(rlUInt8_t deviceIndex, rlUInt32_t flags)
{
    XSpiPs_Config *Config = NULL;
    int status;
    XSpiPs *handle = NULL;

    // 根据设备索引选择 SPI
    if (deviceIndex == 0) {
        Config = XSpiPs_LookupConfig(SPI0_DEVICE_ID);
        if (!Config) return NULL;
        status = XSpiPs_CfgInitialize(&Spi0, Config, Config->BaseAddress);
        handle = &Spi0;
        printf("AWR2243 Host_spiOpen_0 done!\n");
    } else if (deviceIndex == 1) {
        Config = XSpiPs_LookupConfig(SPI1_DEVICE_ID);
        if (!Config) return NULL;
        status = XSpiPs_CfgInitialize(&Spi1, Config, Config->BaseAddress);
        handle = &Spi1;
        printf("AWR2243 Host_spiOpen_1 done!\n");
    } else {
        return NULL;
    }

    if (status != XST_SUCCESS) return NULL;

    // 配置 SPI 参数
    XSpiPs_SetOptions(handle, XSPIPS_MASTER_OPTION | XSPIPS_FORCE_SSELECT_OPTION);
    XSpiPs_SetClkPrescaler(handle, XSPIPS_CLK_PRESCALE_64); // 可根据速率需求调整
    XSpiPs_SetSlaveSelect(handle, 0);



    return (rlComIfHdl_t)handle;
}

// SPI关闭
rlInt32_t Host_spiClose(rlComIfHdl_t fd)
{
    // XSpiPs为裸机驱动，无需特殊关闭
	printf("AWR2243 Host_spiClose done!\n");
    return 0;
}

// SPI写
//int32_t Host_spiWrite(void *handle, uint8_t *buf, uint16_t len)
//{
//    XSpiPs *Spi = (XSpiPs *)handle;
//    return XSpiPs_PolledTransfer(Spi, buf, NULL, len) == XST_SUCCESS ? 0 : -1;
//}
//
//// SPI读
//int32_t Host_spiRead(void *handle, uint8_t *buf, uint16_t len)
//{
//    XSpiPs *Spi = (XSpiPs *)handle;
//    uint8_t dummy[256] = {0};
//    if (len > sizeof(dummy)) return -1;
//    return XSpiPs_PolledTransfer(Spi, dummy, buf, len) == XST_SUCCESS ? 0 : -1;
//}


// SPI写
rlInt32_t Host_spiWrite(rlComIfHdl_t fd, rlUInt8_t *pBuff, rlUInt16_t len)
{
    XSpiPs *Spi = (XSpiPs *)fd;

    if (len & 0x1) {
        // AWR2243 要求16-bit对齐
        xil_printf("SPI Write len not 16-bit aligned: %u\r\n", len);
        return -1;
    }

    for (uint16_t i = 0; i < len; i += 2) {
        uint8_t tx[2] = { pBuff[i], pBuff[i+1] };
        uint8_t rx[2] = { 0 };

        int status = XSpiPs_PolledTransfer(Spi, tx, rx, 2);
        if (status != XST_SUCCESS) {
            xil_printf("SPI Write failed at %u\r\n", i);
            return -1;
        }
    }

    return len;   // 返回实际写入字节数
}

// SPI读
rlInt32_t Host_spiRead(rlComIfHdl_t fd, rlUInt8_t *pBuff, rlUInt16_t len)
{
    XSpiPs *Spi = (XSpiPs *)fd;

    if (len & 0x1) {
        xil_printf("SPI Read len not 16-bit aligned: %u\r\n", len);
        return -1;
    }

    for (uint16_t i = 0; i < len; i += 2) {
        uint8_t tx[2] = { 0x00, 0x00 }; // dummy
        uint8_t rx[2] = { 0 };

        int status = XSpiPs_PolledTransfer(Spi, tx, rx, 2);
        if (status != XST_SUCCESS) {
            xil_printf("SPI Read failed at %u\r\n", i);
            return -1;
        }

        pBuff[i]   = rx[0];
        pBuff[i+1] = rx[1];
    }

    return len;   // 返回实际读到的字节数
}





int32_t Init_GPIO(void)
{
	XGpioPs_Config *ConfigPtr;

	ConfigPtr = XGpioPs_LookupConfig(GPIO_DEVICE_ID);
	if (ConfigPtr == NULL) {
		return -1;
	}
	int status = XGpioPs_CfgInitialize(&Gpio, ConfigPtr, ConfigPtr->BaseAddr);
	if (status != XST_SUCCESS) {
		return -1;
	}

	printf("AWR2243 Init_GPIO done!\n");
	return 0;
}

int32_t Init_INTR(void)
{
	int Status;
	XScuGic_Config *IntcConfig; /* Instance of the interrupt controller */
	Xil_ExceptionInit();
	/*
	 * Initialize the interrupt controller driver so that it is ready to
	 * use.
	 */
	IntcConfig = XScuGic_LookupConfig(INTC_DEVICE_ID);
	if (NULL == IntcConfig) {
		return XST_FAILURE;
	}

	Status = XScuGic_CfgInitialize(&Intc, IntcConfig,
				       IntcConfig->CpuBaseAddress);
	if (Status != XST_SUCCESS) {
		return XST_FAILURE;
	}

	Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_INT,(Xil_ExceptionHandler)XScuGic_InterruptHandler,&Intc);

	printf("AWR2243 Init_INTR done!\n");
}
// 设备使能（拉高nRESET）
int32_t Host_enableDevice(uint8_t deviceIndex)
{
    uint32_t pin = (deviceIndex == 0) ? RESET_PIN_0 : RESET_PIN_1;
    XGpioPs_SetDirectionPin(&Gpio, pin, 1); // 输出
    XGpioPs_SetOutputEnablePin(&Gpio, pin, 1);
    XGpioPs_WritePin(&Gpio, pin, 1); // 拉高nRESET

    printf("AWR2243 Host_enableDevice %d done!\n",pin);
    return 0;
}

// 设备失能（拉低nRESET）
int32_t Host_disableDevice(uint8_t deviceIndex)
{
    uint32_t pin = (deviceIndex == 0) ? RESET_PIN_0 : RESET_PIN_1;
    XGpioPs_SetDirectionPin(&Gpio, pin, 1); // 输出
    XGpioPs_SetOutputEnablePin(&Gpio, pin, 1);
    XGpioPs_WritePin(&Gpio, pin, 0); // 拉低nRESET

    printf("AWR2243 Host_disableDevice %d done!\n",pin);
    return 0;
}

void Host_asyncEventHandler(uint16_t msgId, uint16_t sbId,
		uint16_t sbLen, uint16_t* payload)
{
    /* 打印出来，确认收到 */
    printf("AsyncEvent: msgId=0x%04X, sbId=0x%04X, len=%u\n",
           msgId, sbId, sbLen);

    /* 例如检测 POWERUPDONE */
    if (msgId == RL_DEV_AE_MSSPOWERUPDONE_SB) {
        printf("AWR2243 Power up done!\n");
    }
}

int32_t Host_osiSleep(uint32_t delayInMs)
{
    usleep(delayInMs * 1000);   // 转换成微秒
    return 0;
}

int Host_computeCRC(unsigned char* data, unsigned int dataLen, unsigned char crcLen,
                        unsigned char* outCrc)
{
    uint64_t crcResult = computeCRC(data, dataLen, (16 << crcLen));
    memcpy(outCrc, &crcResult, (2 << crcLen));
    return 0;
}

int32_t Host_registerInterruptHandler(uint8_t deviceIndex,
                                      RL_P_EVENT_HANDLER pHandler,
                                      void* pValue)
{
	XScuGic_Connect(&Intc, XPAR_XGPIOPS_0_INTR,
					 (Xil_ExceptionHandler)XGpioPs_IntrHandler,
					 &Gpio);

	XGpioPs_SetIntrType(&Gpio, GPIO_BANK, 0x00, 0xFFFFFFFF, 0x00);

	XGpioPs_SetCallbackHandler(&Gpio,&Gpio,pHandler);

	XGpioPs_IntrEnable(&Gpio, GPIO_BANK, (1 << RESET_PIN_0));
	XGpioPs_IntrEnable(&Gpio, GPIO_BANK, (1 << RESET_PIN_1));

	XScuGic_Enable(&Intc, XPAR_XGPIOPS_0_INTR);

	Xil_ExceptionEnableMask(XIL_EXCEPTION_IRQ);
	printf("AWR2243 Host_registerInterruptHandler \n");
}

void Host_spiIRQMask(rlComIfHdl_t fd)
{
	Xil_ExceptionDisableMask(XIL_EXCEPTION_IRQ);
	printf("AWR2243 Host_spiIRQMask done!\n");
}

void Host_spiIRQUnMask(rlComIfHdl_t fd)
{
	Xil_ExceptionEnableMask(XIL_EXCEPTION_IRQ);
	printf("AWR2243 Host_spiIRQUnMask done!\n");
}

int32_t Host_deviceWaitIrqStatus(rlComIfHdl_t fd, rlUInt8_t highLow)
{
	printf("AWR2243 Host_deviceWaitIrqStatus done!\n");
    return 0;
}


rlInt32_t Host_debugPrint(const rlInt8_t* format, ...)
{
    va_list args;
    va_start(args, format);
    xil_printf("[AWR2243-] ");

    char buffer[256];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    xil_printf("%s", buffer);
    return 0;
}


/* ========== Mutex Stub ========== */
int32_t Host_osiLockObjCreate(void **mutex)
{
    *mutex = NULL;
    return 0;
}

int32_t Host_osiLockObjLock(void *mutex, uint32_t timeout)
{
    (void)mutex;
    (void)timeout;
    return 0;
}

int32_t Host_osiLockObjUnlock(void *mutex)
{
    (void)mutex;
    return 0;
}

int32_t Host_osiLockObjDelete(void *mutex)
{
    (void)mutex;
    return 0;
}

/* ========== Semaphore Stub ========== */
int32_t Host_osiSyncObjCreate(void **sem)
{
    *sem = NULL;
    return 0;
}

int32_t Host_osiSyncObjWait(void *sem, uint32_t timeout)
{
    (void)sem;
    (void)timeout;
    return 0;
}

int32_t Host_osiSyncObjSignal(void *sem)
{
    (void)sem;
    return 0;
}

int32_t Host_osiSyncObjDelete(void *sem)
{
    (void)sem;
    return 0;
}

/* ========== Queue Stub ========== */
int32_t Host_osiSpawn(void (*pEntry)(void *), void *pValue, uint32_t flags)
{
    (void)flags;
    if (pEntry != NULL) {
        pEntry(pValue);   // 裸机下直接调用
    }
    return 0;
}

