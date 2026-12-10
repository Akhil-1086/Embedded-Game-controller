#include "display.h"
#include "hardware_config.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "hardware/dma.h"
#include "hardware/structs/spi.h"
#include "pico/stdlib.h"
#include "performance.h"
#include <string.h>

#define CMD_SWRESET 0x01
#define CMD_SLPOUT  0x11
#define CMD_PIXFMT  0x3A
#define CMD_MADCTL  0x36
#define CMD_DISPON  0x29
#define CMD_CASET   0x2A
#define CMD_PASET   0x2B
#define CMD_RAMWR   0x2C
#define CMD_FRMCTR1 0xB1
#define CMD_DFUNCTR 0xB6
#define CMD_PWCTR1  0xC0
#define CMD_PWCTR2  0xC1
#define CMD_VMCTR1  0xC5
#define CMD_VMCTR2  0xC7
#define CMD_GMCTRP1 0xE0
#define CMD_GMCTRN1 0xE1
#define CMD_GMCTSEL 0x26
#define CMD_GAMMA3  0xF2

static void select_display(bool selected) { gpio_put(PIN_DISPLAY_CS, !selected); }
static int display_dma_channel = -1;
static void write_command(uint8_t command) {
    gpio_put(PIN_DISPLAY_DC, 0); select_display(true);
    spi_write_blocking(DISPLAY_SPI_INSTANCE, &command, 1);
    select_display(false);
}
static void write_data(const uint8_t *data, size_t length) {
    gpio_put(PIN_DISPLAY_DC, 1); select_display(true);
    spi_write_blocking(DISPLAY_SPI_INSTANCE, data, length);
    select_display(false);
}
static void command_data(uint8_t command, const uint8_t *data, size_t length) {
    write_command(command);
    if (length) write_data(data, length);
}

void display_init(void) {
    spi_init(DISPLAY_SPI_INSTANCE, DISPLAY_SPI_BAUD_HZ);
    gpio_set_function(PIN_DISPLAY_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_DISPLAY_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(PIN_DISPLAY_MISO, GPIO_FUNC_SPI);
    spi_set_format(DISPLAY_SPI_INSTANCE, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_init(PIN_DISPLAY_CS); gpio_set_dir(PIN_DISPLAY_CS, GPIO_OUT); gpio_put(PIN_DISPLAY_CS, 1);
    gpio_init(PIN_DISPLAY_DC); gpio_set_dir(PIN_DISPLAY_DC, GPIO_OUT); gpio_put(PIN_DISPLAY_DC, 1);
    gpio_init(PIN_DISPLAY_RESET); gpio_set_dir(PIN_DISPLAY_RESET, GPIO_OUT);
    gpio_init(PIN_DISPLAY_BACKLIGHT); gpio_set_dir(PIN_DISPLAY_BACKLIGHT, GPIO_OUT); gpio_put(PIN_DISPLAY_BACKLIGHT, 0);

    gpio_put(PIN_DISPLAY_RESET, 1); sleep_ms(5);
    gpio_put(PIN_DISPLAY_RESET, 0); sleep_ms(20);
    gpio_put(PIN_DISPLAY_RESET, 1); sleep_ms(120);
    write_command(CMD_SWRESET); sleep_ms(120);

    /* ILI9341 power-on sequence used by established ILI9341 drivers. */
    const uint8_t pwrseq1[] = {0x03,0x80,0x02};
    const uint8_t pwrseq2[] = {0x00,0xC1,0x30};
    const uint8_t pwrseq3[] = {0x64,0x03,0x12,0x81};
    const uint8_t pwrseq4[] = {0x85,0x00,0x78};
    const uint8_t pwrseq5[] = {0x39,0x2C,0x00,0x34,0x02};
    const uint8_t pwrseq6 = 0x20;
    const uint8_t pwrseq7[] = {0x00,0x00};
    command_data(0xEF,pwrseq1,sizeof(pwrseq1));
    command_data(0xCF,pwrseq2,sizeof(pwrseq2));
    command_data(0xED,pwrseq3,sizeof(pwrseq3));
    command_data(0xE8,pwrseq4,sizeof(pwrseq4));
    command_data(0xCB,pwrseq5,sizeof(pwrseq5));
    command_data(0xF7,&pwrseq6,1);
    command_data(0xEA,pwrseq7,sizeof(pwrseq7));

    const uint8_t pwctr1 = 0x23, pwctr2 = 0x10;
    const uint8_t vmctr1[] = {0x3e,0x28}, vmctr2 = 0x86;
    const uint8_t frmctr1[] = {0x00,0x18};
    const uint8_t dfunctr[] = {0x08,0x82,0x27};
    const uint8_t gamma3 = 0x00, gamma_select = 0x01;
    const uint8_t gamma_pos[] = {0x0f,0x31,0x2b,0x0c,0x0e,0x08,0x4e,0xf1,0x37,0x07,0x10,0x03,0x0e,0x09,0x00};
    const uint8_t gamma_neg[] = {0x00,0x0e,0x14,0x03,0x11,0x07,0x31,0xc1,0x48,0x08,0x0f,0x0c,0x31,0x36,0x0f};
    command_data(CMD_PWCTR1,&pwctr1,1);
    command_data(CMD_PWCTR2,&pwctr2,1);
    command_data(CMD_VMCTR1,vmctr1,sizeof(vmctr1));
    command_data(CMD_VMCTR2,&vmctr2,1);
    command_data(CMD_FRMCTR1,frmctr1,sizeof(frmctr1));
    command_data(CMD_DFUNCTR,dfunctr,sizeof(dfunctr));
    command_data(CMD_GAMMA3,&gamma3,1);
    command_data(CMD_GMCTSEL,&gamma_select,1);
    command_data(CMD_GMCTRP1,gamma_pos,sizeof(gamma_pos));
    command_data(CMD_GMCTRN1,gamma_neg,sizeof(gamma_neg));

    write_command(CMD_SLPOUT); sleep_ms(120);
    const uint8_t pixel_format = 0x55; /* RGB565 */
    command_data(CMD_PIXFMT, &pixel_format, 1);
    const uint8_t madctl = DISPLAY_ROTATION == 1 ? 0x28 : 0x48;
    command_data(CMD_MADCTL, &madctl, 1);
    write_command(CMD_DISPON); sleep_ms(20);
    gpio_put(PIN_DISPLAY_BACKLIGHT, 1);
}

void display_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint8_t data[4];
    data[0] = x0 >> 8; data[1] = x0 & 0xff; data[2] = x1 >> 8; data[3] = x1 & 0xff;
    command_data(CMD_CASET, data, 4);
    data[0] = y0 >> 8; data[1] = y0 & 0xff; data[2] = y1 >> 8; data[3] = y1 & 0xff;
    command_data(CMD_PASET, data, 4);
    write_command(CMD_RAMWR);
}

void display_write_pixels(const uint16_t *pixels, uint32_t count) {
    /* SPI transmits high byte first; convert into a bounded line buffer. */
    uint8_t line[DISPLAY_WIDTH * 2];
    while (count) {
        uint32_t n = count > DISPLAY_WIDTH ? DISPLAY_WIDTH : count;
        for (uint32_t i = 0; i < n; ++i) {
            line[i * 2] = (uint8_t)(pixels[i] >> 8);
            line[i * 2 + 1] = (uint8_t)pixels[i];
        }
        write_data(line, n * 2);
        pixels += n; count -= n;
    }
}

void display_set_backlight(bool enabled) { gpio_put(PIN_DISPLAY_BACKLIGHT, enabled ? 1 : 0); }
void display_wake(void) { display_init(); }

static void dma_send_pixels(const uint16_t *pixels, uint32_t count) {
    if (!count) return;
    while (spi_is_busy(DISPLAY_SPI_INSTANCE)) tight_loop_contents();
    gpio_put(PIN_DISPLAY_DC, 1);
    select_display(true);
    spi_set_format(DISPLAY_SPI_INSTANCE, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    if (display_dma_channel < 0) display_dma_channel = dma_claim_unused_channel(true);
    dma_channel_config config = dma_channel_get_default_config((uint)display_dma_channel);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_16);
    channel_config_set_read_increment(&config, true);
    channel_config_set_write_increment(&config, false);
    channel_config_set_dreq(&config, spi_get_dreq(DISPLAY_SPI_INSTANCE, true));
    dma_channel_configure((uint)display_dma_channel, &config,
                          &spi_get_hw(DISPLAY_SPI_INSTANCE)->dr,
                          pixels, count, true);
    dma_channel_wait_for_finish_blocking((uint)display_dma_channel);
    while (spi_is_busy(DISPLAY_SPI_INSTANCE)) tight_loop_contents();
    select_display(false);
    spi_set_format(DISPLAY_SPI_INSTANCE, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
}

void display_dma_send_frame(const uint16_t *pixels) {
    performance_dma_begin();
    display_set_window(0, 0, DISPLAY_WIDTH - 1, DISPLAY_HEIGHT - 1);
    dma_send_pixels(pixels, DISPLAY_WIDTH * DISPLAY_HEIGHT);
    performance_dma_end();
    performance_set_display_pixels(DISPLAY_WIDTH * DISPLAY_HEIGHT);
}

void display_dma_send_diff(const uint16_t *pixels, uint16_t *previous_pixels, bool force_full) {
    static uint16_t row_start[DISPLAY_HEIGHT];
    static uint16_t row_end[DISPLAY_HEIGHT];
    uint32_t transfer_pixels=0;

    if(force_full) {
        for(uint16_t y=0;y<DISPLAY_HEIGHT;++y) {
            row_start[y]=0;
            row_end[y]=DISPLAY_WIDTH-1;
        }
        transfer_pixels=DISPLAY_WIDTH*DISPLAY_HEIGHT;
    } else {
        for(uint16_t y=0;y<DISPLAY_HEIGHT;++y) {
            uint16_t first=DISPLAY_WIDTH, last=0;
            const uint16_t *current=&pixels[(uint32_t)y*DISPLAY_WIDTH];
            const uint16_t *previous=&previous_pixels[(uint32_t)y*DISPLAY_WIDTH];
            for(uint16_t x=0;x<DISPLAY_WIDTH;++x) {
                if(current[x]!=previous[x]) { if(first==DISPLAY_WIDTH)first=x; last=x; }
            }
            row_start[y]=first;
            row_end[y]=last;
            if(first!=DISPLAY_WIDTH) {
                transfer_pixels+=(uint32_t)last-first+1u;
            }
        }
        if(transfer_pixels>=(DISPLAY_WIDTH*DISPLAY_HEIGHT)/2u) {
            for(uint16_t y=0;y<DISPLAY_HEIGHT;++y) {
                row_start[y]=0;
                row_end[y]=DISPLAY_WIDTH-1;
            }
            transfer_pixels=DISPLAY_WIDTH*DISPLAY_HEIGHT;
        }
    }

    if(!transfer_pixels) {
        performance_set_display_pixels(0);
        performance_dma_begin();
        performance_dma_end();
        return;
    }

    performance_dma_begin();
    for(uint16_t y=0;y<DISPLAY_HEIGHT;) {
        if(row_start[y]==DISPLAY_WIDTH) { ++y; continue; }
        uint16_t first=row_start[y], last=row_end[y], end_y=y;
        if(first==0 && last==DISPLAY_WIDTH-1) {
            while(end_y+1<DISPLAY_HEIGHT && row_start[end_y+1]==0 && row_end[end_y+1]==DISPLAY_WIDTH-1) ++end_y;
            display_set_window(0,y,DISPLAY_WIDTH-1,end_y);
            dma_send_pixels(&pixels[(uint32_t)y*DISPLAY_WIDTH],(uint32_t)(end_y-y+1u)*DISPLAY_WIDTH);
            memcpy(&previous_pixels[(uint32_t)y*DISPLAY_WIDTH],&pixels[(uint32_t)y*DISPLAY_WIDTH],(size_t)(end_y-y+1u)*DISPLAY_WIDTH*sizeof(uint16_t));
            y=end_y+1;
        } else {
            display_set_window(first,y,last,y);
            dma_send_pixels(&pixels[(uint32_t)y*DISPLAY_WIDTH+first],(uint32_t)last-first+1u);
            memcpy(&previous_pixels[(uint32_t)y*DISPLAY_WIDTH],&pixels[(uint32_t)y*DISPLAY_WIDTH],DISPLAY_WIDTH*sizeof(uint16_t));
            ++y;
        }
    }
    performance_set_display_pixels(transfer_pixels);
    performance_dma_end();
}
