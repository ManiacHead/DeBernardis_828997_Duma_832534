/*
 * main.c
 *
 * UDP Server - Template for Computer Networks assignment
 *
 * This file contains the boilerplate code for a UDP server
 * portable across Windows, Linux, and macOS.
 *
 * Date Modified: 16 dic 2025
 */

#if defined WIN32
#include <winsock.h>
#else
#include <string.h>
#include <ctype.h>
#include <time.h>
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

int port;

const char* supported_cities[] = {
    "Bari","Roma","Milano","Napoli","Torino",
    "Palermo","Genova","Bologna","Firenze","Venezia"
};

int main(int argc, char *argv[]) {
	srand(time(NULL));
	if (argc == 3 && strcmp(argv[1], "-p") == 0){
		port = atoi(argv[2]);
	}
	else
	{
		port = SERVER_PORT;
	}
	//Implement server logic

#if defined WIN32
	// Initialize Winsock
	WSADATA wsa_data;
	int result = WSAStartup(MAKEWORD(2,2), &wsa_data);
	if (result != NO_ERROR) {
		printf("Error at WSAStartup()\n");
		return 0;
	}
#endif

	int my_socket;

	// Creazione Socket UDP
	int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (sock < 0) {
		printf("socket creation failed.\n");
		return -1;
	}

	//Configure server address
	struct sockaddr_in server_addr;
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = INADDR_ANY;
	server_addr.sin_port = htons(port);

	//Bind socket
	if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
		printf("bind() failed.\n");
		closesocket(sock);
		clearwinsock();
		return -1;
	}

	printf("Server UDP in ascolto sulla porta %d...\n", port);
	

	/* Loop principale server*/
	while (1) {
		struct sockaddr_in client_addr;
		socklen_t client_len = sizeof(client_addr);

		char recv_buffer[sizeof(char) + MAX_CITY_LEN];
		int n = recvfrom(sock, recv_buffer, sizeof(recv_buffer), 0,(struct sockaddr *)&client_addr, &client_len);
		if (n <= 0) {
			printf("Errore di ricezione dal client\n");
			continue;
		}

		/* Deserializzazione richiesta */
		weather_request_t request;
		int offset = 0;
		memcpy(&request.type, recv_buffer + offset, sizeof(char));
		offset += sizeof(char);
		memcpy(request.city, recv_buffer + offset, MAX_CITY_LEN);

		/* Logging richiesta */
		char host[NI_MAXHOST];
		char service[NI_MAXSERV];
		getnameinfo((struct sockaddr *)&client_addr, client_len, host, sizeof(host), service, sizeof(service), NI_NUMERICSERV);
		printf("Richiesta ricevuta da %s (ip %s): type='%c', city='%s'\n", host, inet_ntoa(client_addr.sin_addr), request.type, request.city);
		printf("Server terminated.\n");

		/* Preparazione risposta */
		weather_response_t response;
		memset(&response, 0, sizeof(response));
		if (request.type != 't' && request.type != 'h' && request.type != 'w' && request.type != 'p')
		{
			response.status = 2;
		}
		else if (!is_supported_city(request.city)) {
			response.status = 1;
		}
		else {
			response.status = 0;
			response.type = request.type;
			switch (request.type) {
			case 't': response.value = get_temperature(); break;
			case 'h': response.value = get_humidity();    break;
			case 'w': response.value = get_wind();        break;
			case 'p': response.value = get_pressure();    break;
			}
		}

		/* Serializzazione risposta */
		char send_buffer[sizeof(uint32_t) + sizeof(char) + sizeof(float)];
		offset = 0;

		uint32_t net_status = htonl(response.status);
		memcpy(send_buffer + offset, &net_status, sizeof(uint32_t));
		offset += sizeof(uint32_t);

		memcpy(send_buffer + offset, &response.type, sizeof(char));
		offset += sizeof(char);

		uint32_t temp;
		memcpy(&temp, &response.value, sizeof(float));
		temp = htonl(temp);
		memcpy(send_buffer + offset, &temp, sizeof(float));
		offset += sizeof(float);

		/* Invio risposta */
		sendto(sock, send_buffer, offset, 0,(struct sockaddr *)&client_addr, client_len);
	}


	closesocket(my_socket);
	clearwinsock();
	return 0;
} // main end

int is_supported_city(const char* city) {
    for (int i = 0; i < 10; i++) {
        const char* c = supported_cities[i];
        if (strlen(c) != strlen(city)) continue;
        int match = 1;
        for (size_t j = 0; j < strlen(c); j++) {
            if (tolower(c[j]) != tolower(city[j])) {
                match = 0;
                break;
            }
        }
        if (match) return 1;
    }
    return 0;
}

float get_temperature(void) {
    return -10.0f + (rand() / (float)RAND_MAX) * 50.0f;
}
float get_humidity(void) {
    return 20.0f + (rand() / (float)RAND_MAX) * 80.0f;
}
float get_wind(void) {
    return (rand() / (float)RAND_MAX) * 100.0f;
}
float get_pressure(void) {
    return 950.0f + (rand() / (float)RAND_MAX) * 100.0f;
}
