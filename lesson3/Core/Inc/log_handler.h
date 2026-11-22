#ifndef INC_LOG_HANDLER_H_
#define INC_LOG_HANDLER_H_

#include "main.h"
#include <stdint.h>

/*
 * Параметры Flash микроконтроллера STM32L476RG.
 *
 * У STM32L476RG Flash разделена на два банка.
 * Банк 1 занимает адреса 0x08000000–0x0807FFFF.
 * Размер страницы — 2 Кбайт (0x800 байт).
 */

#define FLASH_BASE_ADDRESS 0x08000000
#define FLASH_BANK1_END_ADDRESS 0x08080000
#define FLASH_TEMPERATURE_PAGE_SIZE 0x800

// Записываем на 255 странуцу, адресс начала страницы 0x807F800
#define TEMPERATURE_FLASH_ADDRESS FLASH_BASE_ADDRESS + 255 * FLASH_PAGE_SIZE

// Размер одной операции записи DOUBLEWORD
#define FLASH_WORD_SIZE 8

// Количество слов, необходимых для для записи структуры
#define DATA_WORD_COUNT                                                        \
  ((sizeof(temperature_data) + FLASH_WORD_SIZE - 1) / FLASH_WORD_SIZE)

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