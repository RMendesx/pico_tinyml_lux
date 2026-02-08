#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

#include "bh1750.h"
#include "model.h"

// =====================
// TinyML includes
// =====================
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/version.h"

// =====================
// I2C config
// =====================
#define I2C_PORT i2c0
#define I2C_SDA  4
#define I2C_SCL  5

// =====================
// Normalização (copiado do Colab)
// =====================
float scaler_min[3] = {2.0f, 1.0f, 3.0f};
float scaler_max[3] = {3500.0f, 3000.0f, 4000.0f};

// =====================
// Tensor arena
// =====================
constexpr int kTensorArenaSize = 8 * 1024;
uint8_t tensor_arena[kTensorArenaSize];

int main() {
    stdio_init_all();
    sleep_ms(2000);

    printf("Inicializando TinyML Lux Classifier\n");

    // =====================
    // I2C init
    // =====================
    i2c_init(I2C_PORT, 100 * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    bh1750_init(I2C_PORT);

    // =====================
    // TensorFlow Lite Micro
    // =====================
    const tflite::Model* model = tflite::GetModel(lux_model);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        printf("Erro de versão do modelo\n");
        return 1;
    }

    static tflite::AllOpsResolver resolver;

    static tflite::MicroInterpreter interpreter(
        model, resolver, tensor_arena, kTensorArenaSize
    );

    if (interpreter.AllocateTensors() != kTfLiteOk) {
        printf("Erro ao alocar tensores\n");
        return 1;
    }

    TfLiteTensor* input = interpreter.input(0);
    TfLiteTensor* output = interpreter.output(0);

    // =====================
    // Loop principal
    // =====================
    while (true) {

        float lux_samples[10];
        float sum = 0;
        float min = 99999;
        float max = 0;

        for (int i = 0; i < 10; i++) {
            float lux = bh1750_read_lux(I2C_PORT);
            lux_samples[i] = lux;

            sum += lux;
            if (lux < min) min = lux;
            if (lux > max) max = lux;

            sleep_ms(100);
        }

        float lux_avg = sum / 10.0f;

        // =====================
        // Normalização
        // =====================
        input->data.f[0] = (lux_avg - scaler_min[0]) / (scaler_max[0] - scaler_min[0]);
        input->data.f[1] = (min      - scaler_min[1]) / (scaler_max[1] - scaler_min[1]);
        input->data.f[2] = (max      - scaler_min[2]) / (scaler_max[2] - scaler_min[2]);

        interpreter.Invoke();

        float escuro   = output->data.f[0];
        float interno  = output->data.f[1];
        float externo  = output->data.f[2];

        printf("\nLux médio: %.2f\n", lux_avg);
        printf("Probabilidades -> Escuro: %.2f | Interno: %.2f | Externo: %.2f\n",
               escuro, interno, externo);

        if (escuro > interno && escuro > externo)
            printf("Classificacao: ESCURO\n");
        else if (interno > externo)
            printf("Classificacao: INTERNO\n");
        else
            printf("Classificacao: EXTERNO\n");

        sleep_ms(2000);
    }
}
