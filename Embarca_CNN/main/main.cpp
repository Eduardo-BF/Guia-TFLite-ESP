#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// TensorFlow Lite Micro
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"

#include "model.h" // modelo
#include "test_image.h" // exemplo teste

// --- Alocação Tensor Arena ---
constexpr int kTensorArenaSize = 85 * 1024;     // 85 kb
uint8_t tensor_arena[kTensorArenaSize] __attribute__((aligned(16))); // Alinha a memória para 16 bytes

extern "C" void app_main(void)
{   
    //--- Carrega Modelo ---
    const tflite::Model* model = tflite::GetModel(model_tflite);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        ESP_LOGE("TFLite-Micro", "A versão do modelo (%d) é incompatível com versão do schema(%d)!", model->version(), TFLITE_SCHEMA_VERSION);
        return;
    }

    // --- Resolvedor de Operações ---
    tflite::MicroMutableOpResolver<5> micro_op_resolver; // Indicar quantidade de ops utilizados
    micro_op_resolver.AddConv2D();          // 1. CONV_2D
    micro_op_resolver.AddFullyConnected();  // 2. FULLY_CONNECTED
    micro_op_resolver.AddMaxPool2D();       // 3. MAX_POOL_2D
    micro_op_resolver.AddReshape();         // 4. RESHAPE
    micro_op_resolver.AddQuantize();        // 5. QUANTIZE

    // --- Interpretador ---
    tflite::MicroInterpreter interpreter(model, micro_op_resolver, tensor_arena, kTensorArenaSize);
    if (interpreter.AllocateTensors() != kTfLiteOk) {
        ESP_LOGE("TFLite-Micro", "Falha ao alocar tensores!");
        return;
    }
    ESP_LOGI("TFLite-Micro", "Tensores alocados com sucesso.");
    TfLiteTensor* input = interpreter.input(0);
    TfLiteTensor* output = interpreter.output(0);

    //             escolha de exemplo ---V 
    memcpy(input->data.uint8, test_image_4, input->bytes);
    ESP_LOGI("TFLite-Micro", "Imagem de teste copiada para o tensor de entrada.");

    // --- EXECUTA A INFERÊNCIA ---
    ESP_LOGI("TFLite-Micro", "Executando a inferência...");
    if (interpreter.Invoke() != kTfLiteOk) {
        ESP_LOGE("TFLite-Micro", "Falha ao executar a inferência (Invoke)!");
        return;
    }
    ESP_LOGI("TFLite-Micro", "Inferência concluída.");

    // --- PROCESSA SAÍDA ---
    ESP_LOGI("Output", "--- Saída do Modelo ---");

    int8_t max_score = -128;    // inicia com menor valor possível
    int predicted_digit = -1;   // valor fora do range

    for (int i = 0; i < 10; ++i) {
        int8_t output_value = output->data.int8[i];
        ESP_LOGI("Output", "Confiança dígito %d: %d", i, output_value);

        if (output_value > max_score) { // Encontra o dígito com a maior pontuação
            max_score = output_value;
            predicted_digit = i;
        }
    }
    ESP_LOGI("Output", "-----------------------");
    ESP_LOGI("Output", "   DÍGITO PREVISTO: %d", predicted_digit);
    ESP_LOGI("Output", "-----------------------");
}