# Guia TFLite para Micro

Este repositório contém um projeto completo que demonstra o fluxo de trabalho de Machine Learning Embarcado, desde o treinamento de uma Rede Neural Convolcional (CNN) em Python até sua implementação em um microcontrolador ESP32.

O projeto está dividido em duas partes principais: um **guia de alto nível** em um notebook Jupyter e um **projeto embarcado de baixo nível** para o ESP-IDF.

### Como o Projeto Está Organizado

* **`Guia_Embarca_NN.ipynb`**
    * Um notebook Jupyter que serve como um guia passo a passo para a **parte de alto nível** do projeto. Ele cobre:
        * Criação e treinamento do modelo com Keras/TensorFlow.
        * Conversão do modelo para o formato TensorFlow Lite (`.tflite`).
        * Geração dos arquivos C++ (`model.h`, `model.cc`) para o projeto embarcado.

* **`Embarca_CNN/`**
    * Contém o **projeto embarcado para ESP-IDF**. É aqui que o modelo treinado é efetivamente executado no microcontrolador ESP32.
    * Possui seu próprio `README.md` com detalhes sobre a implementação em C++ e como compilar/gravar o firmware.

* **`Dados/`**
    * Pasta para armazenar os datasets utilizados durante o treinamento, como o `mnist.npz`.

* **`Modelos/`**
    * Pasta para armazenar os modelos gerados pelo notebook, como `model.keras` e `model.tflite`.

### Fluxo de Trabalho Recomendado

1.  **Comece pelo notebook `Guia_Embarca_NN.ipynb`**. Execute-o do início ao fim para entender o processo de treinamento e gerar os arquivos do modelo (`model.h`, `model.cc`).

2.  **Mova os arquivos gerados** para dentro da pasta `Embarca_CNN/main/` conforme as orientações.

3.  **Abra a pasta `Embarca_CNN/`** e siga as instruções do `README.md` contido nela para compilar e rodar o projeto.

### Pré-requisitos

* Ambiente Python com as bibliotecas listadas no notebook (TensorFlow, Keras, etc.).
* ESP-IDF (Espressif IoT Development Framework) configurado para o projeto embarcado.
* Microcontrolador compatível: ESP32, ESP32-S3, -S2, -C3
    > Tamanho Firmware: Flash ~279 KB, SRAM ~112 KB