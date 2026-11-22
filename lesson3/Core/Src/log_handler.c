#include "log_handler.h"
#include "stm32l4xx_hal.h"
#include <string.h>

/*
 * Параметры Flash микроконтроллера STM32L476RG.
 *
 * У STM32L476RG Flash разделена на два банка.
 * Банк 1 занимает адреса 0x08000000–0x0807FFFF.
 * Размер страницы — 2 Кбайт (0x800 байт).
 */

#define FLASH_BASE_ADDRESS 0x08000000
#define FLASH_BANK1_END_ADDRESS 0x08080000
#define FLASH_PAGE_SIZE 0x800

// Размер одной операции записи DOUBLEWORD
#define FLASH_WORD_SIZE 8

// Количество слов, необходимых для для записи структуры
#define DATA_WORD_COUNT                                                        \
  ((sizeof(temperature_data) + FLASH_WORD_SIZE - 1) / FLASH_WORD_SIZE)

/*
 * Проверяет, что структура целиком помещается в банк 1,
 * адрес выровнен на 8 байт и структура не пересекает границу страницы.
 *
 * Страница, содержащая address, будет стёрта целиком.
 */
static uint8_t is_valid_flash_address(uint32_t address) {
  /* Адрес должен находиться внутри банка 1. */
  if (address < FLASH_BASE_ADDRESS ||
      address > FLASH_BANK1_END_ADDRESS - sizeof(temperature_data)) {
    return 0;
  }

  /* Для записи DOUBLEWORD адрес должен быть кратен 8. */
  if ((address % FLASH_WORD_SIZE) != 0U) {
    return 0;
  }

  /* Структура не должна пересекать границу страницы. */
  /* Вычисляем смещение адреса внутри страницы. */
  uint32_t page_offset = (address - FLASH_BASE_ADDRESS) % FLASH_PAGE_SIZE;

  /* Вычисляем количество свободных байт до конца страницы. */
  uint32_t remaining_bytes = FLASH_PAGE_SIZE - page_offset;

  /* Проверяем, помещается ли структура в оставшееся пространство. */
  if (sizeof(temperature_data) > remaining_bytes) {
    return 0;
  }

  return 1;
}

typedef union {
  temperature_data data;
  uint64_t words[DATA_WORD_COUNT];
} temperature_storage;

log_status log_temperature(uint32_t address, const temperature_data *data_p) {
  // Проверяем указатель на исходную структуру
  if (data_p == NULL) {
    return LOG_ERROR_NULL_POINTER;
  }

  // Проверка адреса
  if (is_valid_flash_address(adress) == 0) {
    return LOG_ERROR_ADDRESS;
  }

  // Подготавливаем объединение
  temperature_storage storage = {0};

  // Копируем структуру в объединение
  storage.data = *data_p;

  // Разблокируем Flash для записи и стирания
  if (HAL_FLASH_Unlock() != HAL_OK) {
    return LOG_ERROR_FLASH_UNLOCK;
  }

  // Настраиваем стирание страницы
  FLASH_EraseInitTypeDef erase = {0};

  erase.TypeErase = FLASH_TYPEERASE_PAGES;
  erase.Banks = FLASH_BANK_1;
  erase.Page = (address - FLASH_BASE_ADDRESS) / FLASH_PAGE_SIZE;
  erase.NbPages = 1;

  // Переменная для получения номера страницы с ошибкой
  uint32_t page_error = 0;

  // Стираем страницу
  HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&erase, &page_error);

  if (status != HAL_OK) {
    HAL_FLASH_Lock();
    return LOG_ERROR_FLASH_ERASE;
  }

  // Записываем структуру во Flash по 8 байт
  for (size_t i = 0; i < DATA_WORD_COUNT; i++) {

    status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD,
                               address + i * FLASH_WORD_SIZE, storage.words[i]);

    if (status != HAL_OK) {
      HAL_FLASH_Lock();
      return LOG_ERROR_FLASH_WRITE;
    }
  }

  // Блокируем Flash после записи
  HAL_FLASH_Lock();

  return LOG_OK;
}

log_status read_temperature(uint32_t address, temperature_data *data_p) {
  /* Проверяем указатель, в который будем копировать результат. */
  if (data_p == NULL) {
    return LOG_ERROR_NULL_POINTER;
  }

  /* Проверяем адрес и выравнивание */
  if (is_valid_flash_address(address) == 0U) {
    return LOG_ERROR_ADDRESS;
  }

  memcpy(data_p, (const void *)address, sizeof(temperature_data));

  return LOG_OK;
}