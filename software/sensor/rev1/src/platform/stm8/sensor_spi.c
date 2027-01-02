#include "platform/sensor.h"
#include "stm8l15x.h"

static const uint8_t *transmit_buffer;
static uint8_t *receive_buffer;
static uint32_t started;
static uint8_t transfer_length;
static uint8_t received;

void platform_spi_cancel(void)
{
    SPI_Cmd(SPI1, DISABLE);
    (void)SPI_ReceiveData(SPI1);
    (void)SPI1->SR;
    SPI_DeInit(SPI1);
    SPI_Init(SPI1, SPI_FirstBit_MSB, SPI_BaudRatePrescaler_16,
             SPI_Mode_Master, SPI_CPOL_Low, SPI_CPHA_1Edge,
             SPI_Direction_2Lines_FullDuplex, SPI_NSS_Soft, 0x07);
    transfer_length = 0;
    transmit_buffer = 0;
    receive_buffer = 0;
}

bool platform_spi_start(const uint8_t *transmit, uint8_t *receive,
                        uint8_t length, uint32_t now)
{
    uint8_t status = SPI1->SR;
    if (transfer_length != 0 || transmit == 0 || receive == 0 ||
        length == 0 || length > PLATFORM_SPI_CAPACITY ||
        (status & (SPI_SR_BSY | SPI_SR_RXNE | SPI_SR_OVR | SPI_SR_MODF | SPI_SR_CRCERR)) != 0 ||
        (status & SPI_SR_TXE) == 0) {
        return false;
    }
    transmit_buffer = transmit;
    receive_buffer = receive;
    transfer_length = length;
    received = 0;
    started = now;
    SPI_Cmd(SPI1, ENABLE);
    SPI_SendData(SPI1, transmit_buffer[0]);
    return true;
}

PlatformResult platform_spi_poll(uint32_t now)
{
    uint8_t status = SPI1->SR;
    uint32_t elapsed = (uint32_t)(now - started);
    if (transfer_length == 0) {
        return PLATFORM_ERROR;
    }
    if (elapsed > 10UL || (status & (SPI_SR_OVR | SPI_SR_MODF | SPI_SR_CRCERR)) != 0) {
        goto failed;
    }
    if (received < transfer_length && (status & SPI_SR_RXNE) != 0) {
        receive_buffer[received++] = SPI_ReceiveData(SPI1);
        if (received < transfer_length) {
            if (elapsed >= 10UL || (status & SPI_SR_TXE) == 0) {
                goto failed;
            }
            SPI_SendData(SPI1, transmit_buffer[received]);
        }
    }
    if (received == transfer_length && (status & (SPI_SR_BSY | SPI_SR_TXE)) == SPI_SR_TXE) {
        transfer_length = 0;
        transmit_buffer = 0;
        receive_buffer = 0;
        return PLATFORM_DONE;
    }
    if (elapsed >= 10UL) {
        goto failed;
    }
    return PLATFORM_PENDING;

failed:
    platform_spi_cancel();
    return PLATFORM_ERROR;
}