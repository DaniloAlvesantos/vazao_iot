# Documentação do Código: Medidor de Vazão com ESP32

Este documento detalha a arquitetura e o funcionamento do código desenvolvido para a leitura e calibração do sensor de fluxo de água (ex: YF-S401) utilizando um microcontrolador ESP32. 

O sistema foi otimizado para evitar ruídos elétricos, gotejamentos fantasmas e travamentos de memória.

## 1. Configurações e Variáveis Iniciais
Esta seção atua como o banco de memória do sistema, armazenando os parâmetros de calibração e as variáveis de controle.

* **`const float` (Fatores de Calibração):** Define os valores obtidos nos testes práticos (ex: `6740` pulsos/litro e fator de vazão de `112.33`). O modificador `const` garante que esses valores são imutáveis durante a execução do programa.
* **`volatile unsigned long`:** O modificador `volatile` é estritamente necessário para variáveis que são alteradas dentro de funções de interrupção (ISRs). Ele instrui o processador do ESP32 a sempre ler o valor atualizado diretamente da memória física, prevenindo que o otimizador do compilador corrompa a leitura.
* **`unsigned long`:** Variável de 32 bits usada para armazenar números inteiros muito grandes (até 4 bilhões). É aplicada ao tempo (`millis`) e à contagem total de pulsos, garantindo que o sistema possa operar por meses de forma contínua sem que a variável "estoure" (overflow).

## 2. Interrupção e Filtro Anti-Ruído (Debounce)
O núcleo do sistema responsável por registrar a passagem de água sem perder dados e sem sobrecarregar o microcontrolador.

* **`IRAM_ATTR`:** Diretiva específica para a arquitetura do ESP32. Ela força o microcontrolador a alocar a função de interrupção na memória RAM interna (ultrarrápida) ao invés da memória Flash. Isso previne reinicializações indesejadas (*crashes*) durante picos de leitura rápida do sensor.
* **Filtro Anti-Ruído via Software:** Utiliza a função `micros()` para criar uma janela de bloqueio lógico. Se o intervalo entre dois pulsos elétricos consecutivos for menor que 2000 microssegundos (2 ms), o sinal é descartado. Isso blinda o código contra interferências eletromagnéticas e estática, pois a turbina do sensor não gira em velocidades tão extremas fisicamente.

## 3. Inicialização e Configuração (`setup`)
Configurações executadas uma única vez ao ligar a placa, definindo o comportamento do hardware.

* **`INPUT_PULLUP`:** Configura o pino de leitura ativando o resistor interno de *pull-up* do ESP32. Isso ancora a tensão do pino em nível ALTO (3.3V) por padrão, evitando leituras "flutuantes" geradas pelo ambiente quando o sensor está inativo.
* **`attachInterrupt(..., RISING)`:** Vincula uma interrupção de hardware ao pino do sensor. Essa instrução paralisa momentaneamente o programa principal para executar a função `icr_sensor` sempre que o sinal do pino transitar de BAIXO (0V) para ALTO (3.3V) - estado conhecido como borda de subida (*RISING*).

## 4. Loop Principal e Lógica Matemática (`loop`)
A rotina cíclica que processa os dados brutos, aplica a matemática e exibe os resultados ao usuário.

* **Cronômetro Não-Bloqueante (`millis`):** Emprega a condicional `(millis() - tempoAnterior >= 1000)` para atualizar os resultados exatamente a cada 1 segundo. Ao contrário da função bloqueante `delay()`, este método permite que o ESP32 continue detectando pulsos em segundo plano de forma ininterrupta.
* **Leitura Segura (`noInterrupts()` e `interrupts()`):** Para evitar a corrupção de dados ao tentar ler e gravar a contagem no exato milissegundo em que um pulso ocorre, o código desliga as interrupções por uma fração de segundo, realiza a cópia e o zeramento da variável de forma atômica e religa as interrupções imediatamente.
* **Zona Morta / Deadband (`pulsosNoSegundo < 3`):** Filtro lógico que ignora leituras muito baixas (ex: 1 ou 2 pulsos por segundo). Isso previne que gotas d'água residuais no cano ou micro-ruídos causem contagens falsas, garantindo que o sistema crave em `0.00 L/min` com a bomba desligada.
* **Processamento Matemático:** A etapa final divide a quantidade de pulsos válidos registrados pelos fatores de calibração, convertendo os sinais elétricos brutos em medições físicas compreensíveis (Vazão em L/min e Volume Total em Litros).
