#include <stdbool.h>
#include <stddef.h>
typedef int esp_err_t;
#define ESP_OK 0
typedef struct { bool format_if_mount_failed; int max_files; size_t allocation_unit_size; } esp_vfs_fat_mount_config_t;
typedef esp_vfs_fat_mount_config_t esp_vfs_fat_sdmmc_mount_config_t;
typedef struct sdmmc_card sdmmc_card_t;
typedef struct { int slot; } sdmmc_host_t;
esp_err_t esp_vfs_fat_sdmmc_mount(const char *base_path, const sdmmc_host_t *host_config, const void *slot_config, const esp_vfs_fat_mount_config_t *mount_config, sdmmc_card_t **out_card);
