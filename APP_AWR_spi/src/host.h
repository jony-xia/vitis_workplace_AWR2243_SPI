#ifndef HOST_H
#define HOST_H

#include <stdint.h>
#include "ti/control/mmwavelink/include/rl_messages.h"
#include "./ti/control/mmwavelink/mmwavelink.h"

int32_t Init_GPIO(void);
int32_t Init_INTR(void);

rlComIfHdl_t Host_spiOpen(rlUInt8_t deviceIndex, rlUInt32_t flags);
rlInt32_t Host_spiClose(rlComIfHdl_t fd);
rlInt32_t Host_spiRead(rlComIfHdl_t fd, rlUInt8_t *pBuff, rlUInt16_t len);
rlInt32_t Host_spiWrite(rlComIfHdl_t fd, rlUInt8_t *pBuff, rlUInt16_t len);
int32_t Host_enableDevice(uint8_t deviceIndex);
int32_t Host_disableDevice(uint8_t deviceIndex);
void Host_asyncEventHandler(uint16_t msgId, uint16_t sbId,uint16_t sbLen, uint16_t* payload);int32_t Host_osiSleep(uint32_t delayInMs);
int Host_computeCRC(unsigned char* data, unsigned int dataLen, unsigned char crcLen,unsigned char* outCrc);
int32_t Host_registerInterruptHandler(uint8_t deviceIndex,RL_P_EVENT_HANDLER pHandler,void* pValue);
void Host_spiIRQMask(rlComIfHdl_t fd);
void Host_spiIRQUnMask(rlComIfHdl_t fd);
int32_t Host_deviceWaitIrqStatus(rlComIfHdl_t fd, rlUInt8_t highLow);
rlInt32_t Host_debugPrint(const rlInt8_t* format, ...);

/* Mutex stub */
int32_t Host_osiLockObjCreate(void **mutex);
int32_t Host_osiLockObjLock(void *mutex, uint32_t timeout);
int32_t Host_osiLockObjUnlock(void *mutex);
int32_t Host_osiLockObjDelete(void *mutex);

/* Semaphore stub */
int32_t Host_osiSyncObjCreate(void **sem);
int32_t Host_osiSyncObjWait(void *sem, uint32_t timeout);
int32_t Host_osiSyncObjSignal(void *sem);
int32_t Host_osiSyncObjDelete(void *sem);

/* Queue stub */
int32_t Host_osiSpawn(void (*pEntry)(void *), void *pValue, uint32_t flags);

#endif // HOST_H
