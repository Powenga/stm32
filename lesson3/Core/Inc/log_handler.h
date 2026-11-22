#ifndef INC_LOG_HANDLER_H_
#define INC_LOG_HANDLER_H_

#include "main.h"
#include <stdint.h>

typedef struct {
  uint32_t device_uid;  // условный идентификатор устройства.
  int16_t temperature;  // температура, °C
  uint16_t humidity;    // влажность, %
  uint64_t mesure_time; // Unix timestamp, UTC
} temperature_data;     // 2 по 64 бита (8 байт)

typedef enum {
  LOG_OK = 0,
  LOG_ERROR_NULL_POINTER,
  LOG_ERROR_ADDRESS,
  LOG_ERROR_FLASH_UNLOCK,
  LOG_ERROR_FLASH_ERASE,
  LOG_ERROR_FLASH_WRITE
} log_status;

log_status log_temperature(uint32_t address, const temperature_data *data_p);

log_status read_temperature(uint32_t address, temperature_data *data_p);

#endif /* INC_LOG_HANDLER_H_ */