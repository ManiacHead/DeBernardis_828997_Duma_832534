/*
 * protocol.h
 *
 * Shared header file for UDP client and server
 * Contains protocol definitions, data structures, constants and function prototypes
 */

#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#include <stdint.h>

/*
 * ============================================================================
 * PROTOCOL CONSTANTS
 * ============================================================================
 */

#define SERVER_PORT 27015  // Server port (change if needed)
#define BUFFER_SIZE 512    // Buffer size for messages
#define QUEUE_SIZE 5       // Size of pending connections queue


#define QLEN 6
#define NO_ERROR 0

#define MAX_CITY_LEN 64

/*
 * ============================================================================
 * PROTOCOL DATA STRUCTURES
 * ============================================================================
 */

typedef struct {
    char type;              // 't', 'h', 'w', 'p'
    char city[MAX_CITY_LEN]; // Nome città
} weather_request_t;

typedef struct {
    unsigned int status;  // Codice di stato
    char type;            // Echo del tipo richiesto
    float value;          // Valore del dato meteo
} weather_response_t;


/*
 * ============================================================================
 * FUNCTION PROTOTYPES
 * ============================================================================
 */

int is_supported_city(const char* city);
float get_temperature(void);    // -10.0 / 40.0 °C
float get_humidity(void);       // 20.0 / 100.0 %
float get_wind(void);           // 0.0 / 100.0 km/h
float get_pressure(void);       // 950.0 / 1050.0 hPa


#endif /* PROTOCOL_H_ */
