/*
 * main.c
 *
 * UDP Client - Converted for Computer Networks assignment
 *
 * Questo file contiene il codice per il client UDP
 * portabile su Windows, Linux e macOS.
 */

#if defined WIN32
#include <winsock.h>
#else
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#define closesocket close
#endif

#include <stdio.h>
#include <stdlib.h>
#include "protocol.h"

#define NO_ERROR 0

void clearwinsock() {
#if defined WIN32
	WSACleanup();
#endif
}

// Strutture globali (come richiesto, usiamo quelle di protocol.h per logica, ma non per invio diretto)
weather_response_t response;
weather_request_t request;

int port;
char *server_addr_string = "localhost"; // Default server [cite: 139]
char type = 0;
char city[MAX_CITY_LEN];

// Funzione helper per stampare l'output formattato [cite: 88-92]
void StampaInterfaccia(char* server_name, char* server_ip)
{
    // Formato richiesto: "Ricevuto risultato dal server <nomeserver> (ip <IP>)."
    printf("Ricevuto risultato dal server %s (ip %s). ", server_name, server_ip);

    if (response.status == 0) {
        // Output specifico per tipo [cite: 89-92]
        switch (response.type)
        {
        case 't':
            printf("%s: Temperatura = %.1f°C\n", request.city, response.value);
            break;
        case 'h':
            printf("%s: Umidità = %.1f%%\n", request.city, response.value);
            break;
        case 'w':
            printf("%s: Vento = %.1f km/h\n", request.city, response.value);
            break;
        case 'p':
            printf("%s: Pressione = %.1f hPa\n", request.city, response.value);
            break;
        }
    }
    else if (response.status == 1)
    {
        printf("Città non disponibile\n"); // [cite: 97]
    }
    else if (response.status == 2)
    {
        printf("Richiesta non valida\n"); // [cite: 98]
    }
}

int main(int argc, char *argv[]) {

    int server_port = SERVER_PORT; // Default 56700 [cite: 140]

    // 1. Parsing argomenti
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-s") == 0 && i + 1 < argc)
        {
            server_addr_string = argv[++i];
        }
        else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc)
        {
            server_port = atoi(argv[++i]);
        }
        else if(strcmp(argv[i], "-r") == 0 && i + 1 < argc)
        {
            // Validazione formato richiesta "-r type city" [cite: 144, 145]
            char *input_req = argv[i + 1];
            char *first_space = strchr(input_req, ' ');

            if (first_space == NULL) {
                printf("Errore input: formato richiesta non valido (manca lo spazio tra tipo e città).\n");
                return -1;
            }

            // Verifica che il primo token sia lungo esattamente 1 carattere
            if ((first_space - input_req) != 1) {
                printf("Richiesta non valida\n"); // Primo token > 1 char [cite: 145]
                return -1;
            }

            type = input_req[0];

            // Copia città (tutto ciò che c'è dopo il primo spazio)
            // Lo spazio è a first_space, quindi la città inizia a first_space + 1
            char *city_start = first_space + 1;

            // Validazione lunghezza città LATO CLIENT [cite: 220, 226]
            if (strlen(city_start) >= MAX_CITY_LEN) {
                 printf("Errore: Il nome della città supera i 63 caratteri.\n");
                 return -1;
            }

            strncpy(city, city_start, MAX_CITY_LEN - 1);
            city[MAX_CITY_LEN - 1] = '\0';
        }
    }

    // Verifica che sia stata passata una richiesta
    if (type == 0) {
        printf("Errore: Argomento -r mancante.\n");
        return -1;
    }

    #if defined WIN32
    // Initialize Winsock
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2,2), &wsa_data);
    if (result != NO_ERROR) {
        printf("Error at WSAStartup()\n");
        return 0;
    }
    #endif

    // 2. Creazione Socket UDP [cite: 5, 11]
    int my_socket;
    my_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (my_socket == -1)
    {
        printf("Creazione della Socket fallita.\n");
        clearwinsock();
        return -1;
    }

    // 3. Risoluzione DNS Server (Supporto Hostname e IP) [cite: 101, 215]
    struct hostent *he;
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);

    // Risoluzione nome logico o indirizzo IP
    if ((he = gethostbyname(server_addr_string)) == NULL) {
        printf("Errore: Impossibile risolvere l'host %s.\n", server_addr_string);
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }
    // Copia l'indirizzo risolto nella struttura
    memcpy(&server_addr.sin_addr, he->h_addr_list[0], he->h_length);

    // Popoliamo la struct request per uso interno (ma non la invieremo direttamente)
    request.type = type;
    strncpy(request.city, city, MAX_CITY_LEN - 1);
    request.city[MAX_CITY_LEN - 1] = '\0';

    // 4. Serializzazione Manuale della Richiesta [cite: 57, 61]
    // Buffer per invio: 1 byte (type) + N bytes (city) + 1 byte (terminatore)
    char send_buffer[BUFFER_SIZE];
    int offset = 0;

    // Serializza Type
    memcpy(send_buffer + offset, &request.type, sizeof(char));
    offset += sizeof(char);

    // Serializza City
    int city_len = strlen(request.city) + 1; // +1 per \0
    memcpy(send_buffer + offset, request.city, city_len);
    offset += city_len;

    // 5. Invio dati (sendto) [cite: 12, 76]
    // Non usiamo connect, specifichiamo destinatario qui
    int bytes_sent = sendto(my_socket, send_buffer, offset, 0,
                            (struct sockaddr*)&server_addr, sizeof(server_addr));

    if (bytes_sent != offset)
    {
        printf("Errore: messaggio non recapitato correttamente.\n");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    // 6. Ricezione dati (recvfrom) [cite: 12, 77]
    char recv_buffer[BUFFER_SIZE];
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);

    int n = recvfrom(my_socket, recv_buffer, BUFFER_SIZE, 0,
                     (struct sockaddr*)&from_addr, &from_len);

    if (n <= 0) {
        printf("Errore di ricezione dal server\n");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    // 7. Deserializzazione Manuale della Risposta [cite: 48, 52]
    // Formato atteso: status (4 bytes) | type (1 byte) | value (4 bytes float)
    offset = 0;

    // Deserializza Status (Network to Host Order)
    uint32_t net_status;
    memcpy(&net_status, recv_buffer + offset, sizeof(uint32_t));
    response.status = ntohl(net_status); // [cite: 50]
    offset += sizeof(uint32_t);

    // Deserializza Type
    memcpy(&response.type, recv_buffer + offset, sizeof(char));
    offset += sizeof(char);

    // Deserializza Value (Float) [cite: 52, 53]
    // Copia i byte in un intero temporaneo, converti endianness, copia in float
    uint32_t net_value_int;
    uint32_t host_value_int;
    memcpy(&net_value_int, recv_buffer + offset, sizeof(uint32_t));
    host_value_int = ntohl(net_value_int);
    memcpy(&response.value, &host_value_int, sizeof(float));

    // 8. Risoluzione DNS Inversa per Output [cite: 100, 104]
    // Dobbiamo stampare <nomeserver> e <IP> basandoci su chi ha risposto
    char host_buffer[NI_MAXHOST];
    char ip_buffer[INET_ADDRSTRLEN];

    // Ottieni IP stringa
    inet_ntop(AF_INET, &(from_addr.sin_addr), ip_buffer, INET_ADDRSTRLEN);

    // Ottieni Hostname (Reverse Lookup)
    if (getnameinfo((struct sockaddr*)&from_addr, sizeof(from_addr),
                    host_buffer, sizeof(host_buffer),
                    NULL, 0, 0) != 0) {
        // Fallback se il DNS fallisce: usa l'IP come nome
        strcpy(host_buffer, ip_buffer);
    }

    // Su alcune configurazioni localhost risolve in ipv6 o altro, forziamo coerenza col testo se necessario
    // Ma getnameinfo è lo standard corretto.

    StampaInterfaccia(host_buffer, ip_buffer);

    closesocket(my_socket);
    clearwinsock();
    return 0;
}
