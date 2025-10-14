# Guia de Implementação TFLite Micro
Este projeto exemplifica o uso da Rede Neural Convolcional (CNN), treinada no [notebook de exemplo](../Guia_Embarca_NN.ipynb), e demonstra como embarcar o modelo em um microcontrolador **ESP32**, utilizando o ESP-IDF como framework de desenvolvimento.

#### Sumário
- [Estrutura do Projeto](#estrutura-do-projeto)
- [Funcionamento](#funcionamento)
- [Como Usar](#como-usar)
- [Detalhes Importantes do Código](#detalhes-importantes-do-código)


#### Estrutura do Projeto
**main.cpp**: Contém toda a lógica de inicialização e execução da inferência.         
**model.(cc/h)**: Define o modelo TFLite convertido para um array de bytes.          
**test_image.h**: Contém arrays com imagens de exemplo para teste.

```
Embarca_CNN/
├── CMakeLists.txt
├── dependencies.lock   
├── main/
│   ├── CMakeLists.txt
│   ├── idf_component.yml
│   ├── main.cpp
│   ├── model.cc
│   ├── model.h
│   └── test_image.h
├── managed_components/
└── README.md
```

O arquivo  [**idf_component.yml**](Embarca_CNN\main\idf_component.yml) é criado automaticamente ao rodar em um **terminal do ESP-IDF** o comando:

```
idf.py add-dependency "esp-tflite-micro"
```

posteriormente, o arquivo [**dependencies.lock**](Embarca_CNN\dependencies.lock) e o diretório [managed_components/](./Embarca_CNN/managed_components/) serão gerados durante o *build* do projeto.

#### Funcionamento
O fluxo de execução do programa, contido em ```app_main```, segue os seguintes passos:
> Como a função `app_main()` está definida dentro de um arquivo C++ (para utilizar a biblioteca TFLite Micro), é preciso declará-la como uma função C (`extern "C"`) para a rotina de inicialização da ESP-IDF funcionar.

##### 0. Inclusão das bibliotecas 
O código inicia incluindo as bibliotecas necessárias para o seu funcionamento, que podem ser divididas em três grupos principais:
 - Sistema e RTOS:           
 `esp_log` e `freertos`
 - Tensorflow Lite Micro:    
 `tensorflow/lite/micro...`
 - Arquivos do Projeto:      
 `model` e `test_image`

##### 1. Alocação de Memória (Tensor Arena):

É reservado um bloco de memória estática de **85 KB** (```tensor_arena```), tamanho superior ao estimado no [notebook de exemplo](../Guia_Embarca_NN.ipynb).

Este bloco serve como o espaço de trabalho para a rede neural, onde todos os tensores (entrada, intermediários e saída) serão armazenados durante a execução.


É também explicitado o alinhamento de memória para 16 bytes (```__attribute__((aligned(16)))```), otimizando ainda mais os processos do TensorFlow Lite no microcontrolador.

##### 2. Carregamento do Modelo:

A função ```app_main()``` inicia carregando o modelo, pegando os dados brutos e transformando num objeto estruturado para utilização com a biblioteca:
```const tflite::Model* model = tflite::GetModel(model_tflite);```

Ainda é feita uma verificação para garantir que a versão do modelo é compatível com a versão do interpretador TFLite (schema).

##### 3. Resolvedor de Operações (Op Resolver):

Conforme teste realizado no final do [notebook de exemplo](../Guia_Embarca_NN.ipynb), o modelo utiliza somente 5 operações (Conv2D, FullyConnected, ...).

Um ```MicroMutableOpResolver``` é instanciado (pelo nome ```micro_op_resolver```) para registrar apenas as operações que o modelo utiliza, economizando memória. Com o parâmetro ```<5>```, se aloca estaticamente espaço para 5 operações. 

Em seguida, cada uma das operações necessárias é registrada com o método ``` .Add...()```. 
> Usualmente o método para adicionar um operador é a junção de *Add* + *OperadorEmPascalCase*, sendo possível verificar no header do [codigo-fonte oficial](https://github.com/tensorflow/tflite-micro/blob/main/tensorflow/lite/micro/micro_mutable_op_resolver.h) a definição exata.

##### 4. Inicialização do Interpretador:

O ```MicroInterpreter``` é instanciado, unindo o **Modelo**, o **Resolvedor de Operações** e a **Tensor Arena**.

A função `AllocateTensors()` é chamada para que o interpretador organize e mapeie o espaço necessário para cada tensor dentro da Tensor Arena.

Ponteiros para os tensores de entrada (input) e saída (output) são obtidos para facilitar o acesso.

##### 5. Preparação da Entrada:

Uma imagem de teste (``test_image_x``) das disponíveis no arquivo ``test_image.h`` é copiada diretamente para a memória do tensor de entrada.

##### 6. Execução da Inferência:

A função ``interpreter.Invoke()`` é chamada para realizar a inferência da imagem alocada na entrada e gerando uma resposta no tensor de saída.

##### 7. Processamento da Saída:

O código entra em um loop para ler os 10 valores do tensor de saída, sendo cada valor um ``int8`` que representa o *score* bruto (logit quantizado) para um dígito de 0 a 9, sendo posteriormente impressos utilizando LOG informativo do ESP-IDF:

```
Output: --- Saída do Modelo ---
Output: Confiança dígito 0: 1
Output: Confiança dígito 1: 0
Output: Confiança dígito 2: 0
Output: Confiança dígito 3: -44
Output: Confiança dígito 4: 126
Output: Confiança dígito 5: -19
Output: Confiança dígito 6: 14
Output: Confiança dígito 7: 31
Output: Confiança dígito 8: 20
Output: Confiança dígito 9: 12
```
Valores próximos ao limite superior (127 para int8), representam um **Forte Favorecimento** ao dígito. Já os valores próximos ao limite inferior (-128), significam um **Forte Desfavorecimento** ao dígito.

Ao mesmo tempo, é salvo qual dígito apresentou o score mais alto para ser escolhido (operação de **argmax**), sendo no final impresso como o "**Dígito Previsto**".

```
Output:    DÍGITO PREVISTO: 4
```

#### Como Usar

##### Pré-requisitos
É necessário ter o **ESP-IDF** (Espressif IoT Development Framework) instalado e configurado, seja por instalação manual direto do [site da Espressif](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/index.html), ou pela extensão do VSCode.

##### Passos
**Copiar os Arquivos do Modelo:**
Copie os arquivos ``model.cc``,``model.h`` e ``test_image.h``, gerados pelo notebook Python, para a pasta **main/** deste projeto.

**Adicionar a Dependência do TFLite:**
No diretório raiz deste projeto, pelo **terminal do ESP-IDF** execute o comando abaixo para adicionar o componente do TensorFlow Lite Micro:

```
idf.py add-dependency "esp-tflite-micro"
```

**Definir Dispositivo Alvo**
Além de conectar o microcontrolador, é preciso informar o modelo do dispositivo. Pode ser feito pelo atalho da Extensão ou no terminal com:
```
idf.py set-target esp32 
```
> Ou outra versão de chip (esp32c2, esp32s3, esp32p4...) 

***Build, Flash and Monitor* :**
Primeiramente, é necessário compilar o projeto, pelo atalho da Extensão ou no terminal:
```
idf.py build 
```
Após, é necessário gravá-lo no microcontrolador e monitorar a saída. Para evitar falhas, é adicionada a flag `-p` ou `--port` para definir a porta utilizada:

```
idf.py flash -p COM0    <verificar qual conectada
```
```
idf.py monitor -p COM0 
```
> No Linux, utilizar ``/dev/ttyUSB'X'`` no lugar de`` COM'X'``

Na Extensão existem atalhos para cada passo ou os três juntos, e também é possível definir qual a porta utilizada.
Pelo terminal também é possível realizar multiplas ações com:
```
idf.py build flash monitor 
```

**Encerrar**
Após a execução, é posível fechar o monitoramento pelo terminal utilizando o comando `CTRL [ `.

#### Detalhes Importantes do Código
Pontos-chave para customizar ou entender melhor ao utilizar diferentes modelos:

**Seleção da Imagem de Teste**

```cpp
memcpy(input->data.uint8, test_image_4, input->bytes);
```
A imagem a ser classificada é definida nesta linha. Para testar outros dígitos, simplesmente troque ``test_image_4`` por outra imagem disponível em **test_image.h** ou até mesmo adicione uma própria (gerador de array disponível no final do  [notebook de exemplo](../Guia_Embarca_NN.ipynb)).

**Tensor Arena**
```cpp
constexpr int kTensorArenaSize = 85 * 1024;
```
O tamanho de 85 KB é específico para este modelo. Se a arquitetura da rede neural for alterada, este valor pode precisar ser mudado (por tentativa e erro ou usando ferramentas de análise de memória).

**Resolvedor de Operações**

```cpp
tflite::MicroMutableOpResolver<5> micro_op_resolver;
micro_op_resolver.AddConv2D();
//...
```

A lista de operações e a quantidade (`< >`) deve corresponder exatamente às camadas usadas no modelo original. Adicionar ou remover camadas no modelo Keras exigirá a atualização da lista.

**Saída do Modelo**
```cpp
int8_t output_value = output->data.int8[i];
```
O código está configurado para ler os scores brutos (logits quantizados) do modelo. Ele não calcula probabilidades (via Softmax), mas encontra o dígito previsto da forma mais eficiente possível, comparando diretamente estes scores.
