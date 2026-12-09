#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "sensor/sensorDistancia.h"
#include "tanque/tanque.h"
#include "mqtt/mqtt.h"
#include "wifi/wifi.h"
#include "delay/delay.h"

#define GPIO_TRIG 23
#define GPIO_ECHO 22

#define BROKER "mqtt://broker.emqx.io:1883"

#define TOPICO_COMANDOS "grupo_rm_comandos"
#define TOPICO_TANQUE "grupo_rm_tanque"

SensorDistancia* meuSensor;
Tanque* meuTanque;
MQTT* meuMqtt;

void minhaFuncao(const char* mensagem)
{
    char buffer[300];

    if (strcmp(mensagem, "leia distancia") == 0 ||
        strcmp(mensagem, "leia altura") == 0 ||
        strcmp(mensagem, "leia litros") == 0 ||
        strcmp(mensagem, "leia tudo") == 0) {

        float distancia = meuSensor->getDistFiltrada();

        if (distancia < 0) {
            printf("Erro na leitura do sensor!\n");
            meuMqtt->pub(TOPICO_TANQUE, "Erro na leitura do sensor!");
            return;
        }

        float altura = meuTanque->getAlturaColuna(distancia);
        float litros = meuTanque->getLitros(distancia);

        if (strcmp(mensagem, "leia distancia") == 0) {
            snprintf(buffer, sizeof(buffer),
                     "Distancia do sensor ate a agua: %.2f cm",
                     distancia);
        }

        else if (strcmp(mensagem, "leia altura") == 0) {
            snprintf(buffer, sizeof(buffer),
                     "Altura da coluna de agua: %.2f cm",
                     altura);
        }

        else if (strcmp(mensagem, "leia litros") == 0) {
            snprintf(buffer, sizeof(buffer),
                     "Volume de agua: %.2f litros (%.0f mL)",
                     litros, litros * 1000);
        }

        else if (strcmp(mensagem, "leia tudo") == 0) {
            snprintf(buffer, sizeof(buffer),
                     "===== MONITORAMENTO DO TANQUE =====\n"
                     "Distancia do sensor ate a agua: %.2f cm\n"
                     "Altura da coluna de agua: %.2f cm\n"
                     "Volume de agua: %.2f litros (%.0f mL)\n"
                     "===================================",
                     distancia, altura, litros, litros * 1000);
        }

        printf("%s\n", buffer);
        meuMqtt->pub(TOPICO_TANQUE, buffer);
    }

    else {
        printf("Comando desconhecido: %s\n", mensagem);
    }
}

extern "C" void app_main()
{
    printf("1 - Inicializando sensor\n");
    SensorDistancia sensor(GPIO_TRIG, GPIO_ECHO);
    meuSensor = &sensor;

    printf("\n2 - Criando WiFi\n");

    WIFI meuWifi("rafa", "12345678");

    printf("\n3 - Iniciando WiFi\n");

    meuWifi.iniciar();

    printf("\n4 - WiFi conectado!\n");

    printf("\n5 - Criando tanque\n");

    Tanque tanque(10.38f, 246.5f);
    meuTanque = &tanque;

    printf("\n6 - Inicializando MQTT\n");

    MQTT mqtt(BROKER);
    meuMqtt = &mqtt;

    mqtt.subHandler(minhaFuncao);
    mqtt.sub(TOPICO_COMANDOS);

    printf("\n7 - MQTT conectado!\n");

    while (1) {
        delay_ms(500);
    }
}