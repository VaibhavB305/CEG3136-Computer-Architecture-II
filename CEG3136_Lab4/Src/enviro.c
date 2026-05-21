// Environmental monitor app
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "enviro.h"
#include "spi.h"
#include "display.h"
#include "touchpad.h"
#include "systick.h"

static enum { WAIT_INIT, GET_PARAMS, WAIT_PARAMS,
              TRIGGER_MEAS, WAIT_STATUS, MEAS_READY } state;

#define READ 0x80

// --------------------------------------------------------
// SPI Transfers
// --------------------------------------------------------

// Environmental sensor write
typedef struct {
    uint8_t ctrl; // Write command (RW=0) and 7-bit address
    uint8_t data; // Write data byte
} EnvWrite_t;

////////////////////////////////
// Initialization

// Select Page 1 (addr 0x00..0x7F)
static const EnvWrite_t txPage1 = {0x73, 0x10};
static SPI_Xfer_t Page1 = {&EnvSPI, TX, (void *)&txPage1, 2, 1};

// Select Page 0 (addr 0x80..0xFF)
static const EnvWrite_t txPage0 = {0x73, 0x00};
static SPI_Xfer_t Page0 = {&EnvSPI, TX, (void *)&txPage0, 2, 1};

// Reset sensor (datasheet 5.3.1.5, Table 20)
static const EnvWrite_t txResetSensor = {0x60, 0xB6}; // Page 1
static SPI_Xfer_t ResetSensor = {&EnvSPI, TX, (void *)&txResetSensor, 2, 1};

// Read ID (datasheet 5.3.1.6, Table 20)
static uint8_t rxId[1];
static const EnvWrite_t txIdAddr = {0x50 | READ}; // Page 1                      ////////////// check

static SPI_Xfer_t ReadId1 = {&EnvSPI, TX, (void *)&txIdAddr, 1, 0};
static SPI_Xfer_t ReadId2 = {&EnvSPI, RX, (void *)&rxId[0], 1, 1};

// Configure oversampling (datasheet 3.2.1, Table 20)
static const EnvWrite_t txOvsp[2] = { {0x72, 0x01}, {0x74, 0x54} }; // Page 1           ////////// check
static SPI_Xfer_t SetOvsp = {&EnvSPI, TX, (void *)&txOvsp[0], 4, 1};
static SPI_Xfer_t SetOvsp = { &EnvSPI, TX, (void *)&txOvsp[0], 4, 1 };





////////////////////////////////
// Get Calibration Parameters (temperature)
static uint16_t par_t[3];

static const EnvWrite_t txParTAddr1 = {0xE9 | READ}; // Page 0       ////////// check
static SPI_Xfer_t ParT1 = {&EnvSPI, TX, (void *)&txParTAddr1, 1, 0};
static SPI_Xfer_t ParT2 = {&EnvSPI, RX, (void *)&par_t[0], 2, 1};

static const EnvWrite_t txParTAddr2 = {0x8A | READ}; // Page 0           ///////////// check
static SPI_Xfer_t ParT3 = {&EnvSPI, TX, (void *)&txParTAddr2, 1, 0};
static SPI_Xfer_t ParT4 = {&EnvSPI, RX, (void *)&par_t[1], 3, 1};

////////////////////////////////
// Get Calibration Parameters (humidity)
static uint16_t par_h[8];
static uint8_t rx_buffer_hum[9];

static const EnvWrite_t txParHAddr = {0xE1 | READ}; // Page 0      //////// check
static SPI_Xfer_t ParH1 = {&EnvSPI, TX, (void *)&txParHAddr, 1, 0};
static SPI_Xfer_t ParH2 = {&EnvSPI, RX, (void *)&rx_buffer_hum[0], 9, 1};

void ProcessHumidityParameters(void) {
    // Refer to datasheet Table 13
    par_h[0] = (rx_buffer_hum[2] << 4) | (rx_buffer_hum[1] & 0x0F);
    par_h[1] = (rx_buffer_hum[0] << 4) | ((rx_buffer_hum[1] & 0xF0) >> 4);

    for (uint8_t i = 0; i < 5; i++) {
        par_h[2 + i] = rx_buffer_hum[3 + i];
    }
}

////////////////////////////////
// Measurement

// Trigger measurement (datasheet 3.2.1, step 8)
static const EnvWrite_t txTrigMeasAddr = {0x74, 0x41};                                  //////////// check
static SPI_Xfer_t TrigMeas = {&EnvSPI, TX, (void *)&txTrigMeasAddr, 2, 1};

// Check Status (datasheet 5.3.5.1)
static uint8_t status;
static const EnvWrite_t txStatusAddr = {0x1D | READ}; // Page 1             //////////// check
static SPI_Xfer_t Status1 = {&EnvSPI, TX, (void *)&txStatusAddr, 1, 0};
static SPI_Xfer_t Status2 = {&EnvSPI, RX, (void *)&status, 1, 1};

// Read Humidity (datasheet 5.3.4.3)
static uint8_t humidityData[2];
static const EnvWrite_t txHumAddr = {0x26 | READ};            //////////// check could be 0x25
static SPI_Xfer_t Hum1 = {&EnvSPI, TX, (void *)&txHumAddr, 1, 0};
static SPI_Xfer_t Hum2 = {&EnvSPI, RX, (void *)&humidityData, 2, 1};

// Read Temperature (datasheet 5.3.4.2)
static uint8_t tempData[3];
static const EnvWrite_t txTempAddr = {0x22 | READ};                       //////////// check
static SPI_Xfer_t Temp1 = {&EnvSPI, TX, (void *)&txTempAddr, 1, 0};
static SPI_Xfer_t Temp2 = {&EnvSPI, RX, (void *)&tempData, 3, 1};

// --------------------------------------------------------
// Calculations and display
// --------------------------------------------------------

static double CalcTemperature() {
    uint32_t temp_adc;
    double var1, var2, t_fine, temp_comp;



    temp_adc = 0x22;

    /// new code
	var1 = ((((double)temp_adc / 16384.0) - ((double)par_t1 / 1024.0)) * (double)par_t2;

	var2 = ((((double)temp_adc / 131072.0) - ((double)par_t1 / 8192.0)) *
	        (((double)temp_adc / 131072.0) - ((double)par_t1 / 8192.0)) *
	        ((double)par_t3 * 16.0));

	t_fine = var1 + var2;
	temp_comp = t_fine / 5120.0;

    return temp_comp;
}

static double CalcHumidity(double temp_comp) {
    uint16_t hum_adc;
    double var1, var2, var3, var4, hum_comp;

    hum_adc = ...;
    ...

    return hum_comp;
}

static void ProcessEnvData(void) {
    double temperature;
    double humidity;

    temperature = CalcTemperature();
    humidity = CalcHumidity(temperature);

    // Display to screen
    ...
}

// --------------------------------------------------------
// Initialization procedure
// --------------------------------------------------------

void Init_Enviro(void) {
#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
    // Enable Floating Point Unit (FPU)
    SCB->CPACR |= (0b11 << 20) | (0b11 << 22);
#endif

    SPI_Enable(EnvSPI);

    // Initialize sensor
    SPI_Request(&Page0);
    SPI_Request(&ResetSensor);
    SPI_Request(&ReadId1);
    SPI_Request(&ReadId2);
    SPI_Request(&SetOvsp);

    state = WAIT_INIT;
}

// --------------------------------------------------------
// Task state machine
// --------------------------------------------------------

void Task_Enviro(void) {
    switch (state) {

    case WAIT_INIT:
        if (!SetOvsp.busy) {
            printf("Read ID: %x\n", rxId[0]);
            if (rxId[0] != 0x61) {
                printf("ERROR: Read ID incorrect!\n");
            }
            state = GET_PARAMS;
        }
        break;

    case GET_PARAMS:
        SPI_Request(...);
        ...
        state = WAIT_PARAMS;
        break;

    case WAIT_PARAMS:
        if (!ParH2.busy) {
            ProcessHumidityParameters();
            state = TRIGGER_MEAS;
        }
        break;

    case TRIGGER_MEAS:
        SPI_Request(&Page1);
        SPI_Request(&TrigMeas);
        SPI_Request(&Status1);
        SPI_Request(&Status2);
        state = WAIT_STATUS;
        break;

    case WAIT_STATUS:
        if (!Status2.busy) {
            if (status & 0x80) {
                SPI_Request(...);
                ...
                state = MEAS_READY;
            } else {
                SPI_Request(...);
                ...
            }
        }
        break;

    case MEAS_READY:
        if (!Temp2.busy) {
            ProcessEnvData();
            state = TRIGGER_MEAS;
        }
        break;
    }
}
