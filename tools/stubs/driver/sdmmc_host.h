#include <stdint.h>
typedef int gpio_num_t;
typedef struct { gpio_num_t clk, cmd, d0, d1, d2, d3, d4, d5, d6, d7; uint8_t width; } sdmmc_slot_config_t;
#define SDMMC_HOST_DEFAULT() { .slot = 1 }
#define SDMMC_SLOT_CONFIG_DEFAULT() { .width = 0 }
