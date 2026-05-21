// SPI controller driver
#include <stddef.h>
#include <stdio.h>
#include "spi.h"
#include "gpio.h"
#include "systick.h"

// SPI bus for the Environmental Sensor
SPI_Bus_t EnvSPI = {
    SPI1,          // SPI controller 1
    {GPIOA, 5},   // SCLK pin
    {GPIOA, 6},   // MISO pin
    {GPIOA, 7},   // MOSI pin

	{GPIOD, 14}    // NSS/CSB pin
};

// Pointers to head and tail of the transfer queue
static SPI_Xfer_t *head = NULL;
static SPI_Xfer_t *tail = NULL;
static int n = -1;   // Number of bytes transferred, -1 when idle

// Enable SPI controller and configure associated GPIO pins
void SPI_Enable (SPI_Bus_t bus) {

    if (bus.iface->CR1 & SPI_CR1_SPE)
        return;   // Already enabled

    //
   // Check this

    // Enable clock to selected SPI controller
    // See MCU Reference Manual, ~Table 82~  (actually Sections 9.8.19–21)
    RCC->APB2ENR  |= (bus.iface == SPI1 ? RCC_APB2ENR_SPI1EN : 0);
    RCC->APB1ENR1 |= (bus.iface == SPI2 ? RCC_APB1ENR1_SPI2EN :
                      (bus.iface == SPI3 ? RCC_APB1ENR1_SPI3EN : 0));


    // Enable clocks to GPIO ports containing SPI pins
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;   // PA5, PA6, PA7
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIODEN;   // PD14 (NSS)

    // Select alternate function as SPI (AF5)
    GPIOA->MODER &= ~((3 << (5*2)) | (3 << (6*2)) | (3 << (7*2)));
    GPIOA->MODER |=  ((2 << (5*2)) | (2 << (6*2)) | (2 << (7*2)));

    GPIOA->AFR[0] &= ~((0xF << (5*4)) | (0xF << (6*4)) | (0xF << (7*4)));
    GPIOA->AFR[0] |=  ((5 << (5*4)) | (5 << (6*4)) | (5 << (7*4)));   // AF5

    // High-speed push-pull, no pull-up/down on SPI pins
    GPIOA->OSPEEDR |= ((3 << (5*2)) | (3 << (6*2)) | (3 << (7*2)));
    GPIOA->OTYPER  &= ~((1 << 5) | (1 << 6) | (1 << 7));
    GPIOA->PUPDR   &= ~((3 << (5*2)) | (3 << (6*2)) | (3 << (7*2)));

    // NSS: active low GP output, default inactive (HIGH)
    GPIOD->MODER &= ~(3 << (14*2));
    GPIOD->MODER |=  (1 << (14*2));        // Output mode
    GPIOD->PUPDR &= ~(3 << (14*2));
    GPIOD->OTYPER &= ~(1 << 14);
    GPIOD->ODR |= (1 << 14);

    //
    // Configure SPI peripheral
    //
    bus.iface->CR1 &= ~SPI_CR1_SPE;     // Disable SPI for config

    bus.iface->CR1 =
          SPI_CR1_MSTR            // Master mode
        | (5 << 3)                // Baud rate prescaler
        | SPI_CR1_SSM             // Software slave management
        | SPI_CR1_SSI;            // Internal NSS high

    bus.iface->CR2 =
          SPI_CR2_FRXTH           // RXNE event when FIFO >= 8 bits
        | ((8 - 1) << SPI_CR2_DS_Pos);   // 8-bit data size

    bus.iface->CR1 |= SPI_CR1_SPE;   // Enable SPI
}

// Add a transfer request to the queue
void SPI_Request (SPI_Xfer_t *p) {

    if (head == NULL)  // Empty queue
        head = p;
    else               // Non-empty queue
        tail->next = p;

    tail = p;
    p->next = NULL;
    p->busy = true;
}

// Polling implementation, called from main loop every tick
void ServiceSPIRequests (void) {

    if (head == NULL)
        return;   // Nothing to do

    SPI_Xfer_t *p = head;
    SPI_TypeDef *SPI = p->bus->iface;
    volatile uint8_t *DR = (volatile uint8_t *)&SPI->DR;   // Workaround

    //
    // Start of a new transfer
    //
    if (n == -1) {
        n = 0;
        GPIO_Output(p->bus->pinNSS, LOW);   // Assert chip select

        if (p->dir == RX)
            *DR = 0;   // Dummy write to clock in data
    }

    //
    // Transfer in progress
    //
    else if (n < p->size) {

        // Transmit mode
        if (p->dir == TX && (SPI->SR & SPI_SR_TXE)) {

            if (n > 0)
                *DR;    // Dummy read to clear RX

            *DR = p->data[n++];  // Write next byte
        }

        // Receive mode
        if (p->dir == RX && (SPI->SR & SPI_SR_RXNE)) {

            p->data[n++] = SPI->DR;   // Read incoming byte

            if (n < p->size)
                *DR = 0;              // Dummy write for next byte
        }
    }

    //
    // Transfer complete
    //
    else {

        head = p->next;
        p->next = NULL;
        p->busy = false;
        n = -1;

        // Drain RX buffer after TX
        if (p->dir == TX) {
            while (SPI->SR & SPI_SR_RXNE)
                *DR;
        }

        // Release chip select for last transfer
        if (p->last)
            GPIO_Output(p->bus->pinNSS, HIGH);
    }
}
