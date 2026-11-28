# Análise estática da imagem de PlayStation

## Disco e inicialização

- **Observado.** O CUE aponta para o BIN com uma trilha `01 MODE2/2352` e `INDEX 01 00:00:00`. O BIN contém 268.743 setores de 2.352 bytes. Os setores usados para acessar o diretório ISO 9660, a configuração e o executável têm o cabeçalho Mode 2 Form 1 e 2.048 bytes de dados por setor. O descritor primário em LBA 16 identifica o volume `SCUS-94900`.
- **Observado.** `SYSTEM.CNF;1`, em LBA 23, declara `BOOT = cdrom:\SCUS_949.00;1`, `TCB = 4`, `EVENT = 16` e `STACK = 801FFFF0`. O executável em LBA 112018 tem 290.816 bytes e assinatura `PS-X EXE`.
- **Observado no cabeçalho.** PC inicial **`0x8003E018`**. A carga começa em `0x80010000` e tem `0x46800` bytes, com GP inicial zero, SP base `0x801FFFF0` e deslocamento de pilha zero. O PC corresponde ao deslocamento `0x2E818` no PS-X EXE. [Formato PS-X EXE e SYSTEM.CNF](https://psx-spx.consoledev.net/cdromfileformats/#cdrom-file-playstation-exe-and-systemcnf)
- **Observado nas instruções.** O ponto de entrada zera palavras no intervalo `[0x80056598, 0x80061A78)`, calcula a pilha, carrega `gp = 0x800563FC` e chama `0x80011A18` e `0x80011D88`. O padrão indica inicialização do ambiente de execução, incluindo a área de dados zerada. A função exata dos dois destinos ficou em aberto.

A leitura abriu o BIN e o CUE em modo somente leitura. Os hashes SHA-256 conferiram antes e depois. O REA identificou a imagem de setores brutos como formato sem suporte. Para o Ghidra 12.2, gerei em diretório temporário um ELF32 MIPS little-endian de análise, com um único segmento formado pelos bytes intactos a partir de `0x800` do PS-X EXE e os endereços de carga e entrada do cabeçalho. O REA importou esse segmento com a linguagem `MIPS:LE:32:default` e confirmou o intervalo `[0x80010000, 0x80056800)`. A convenção de chamada adotada pelo importador é uma hipótese. O jogo analisado permaneceu sem execução. [Importação no Ghidra](https://github.com/NationalSecurityAgency/ghidra/blob/master/Ghidra/RuntimeScripts/support/analyzeHeadlessREADME.md)

## Interfaces da plataforma

| Área | Observado nos bytes e no Ghidra | Inferência e limites |
| --- | --- | --- |
| Vídeo | A tabela em `0x80054B3C` contém `0x1F801810` e `0x1F801814`. A rotina em `0x800419E4` escreve palavras no primeiro endereço, inclusive no laço que termina em `0x80041BB8`, e referencia o segundo. Há mensagens de `VSync`, `DrawSync` e timeout da GPU. | GP0 recebe palavras de comando ou dados e GP1 é a interface de controle/status. A composição de quadros e a frequência efetiva de atualização ficaram em aberto. |
| Áudio | A rotina em `0x8004970C` escreve grupos de oito valores de 16 bits através de 24 iterações a partir de `0x1F801C00`. Também escreve a partir de `0x1F801D80`. Há uma mensagem de timeout da SPU. | A sequência é compatível com configuração das 24 vozes e dos controles globais de áudio. A origem das amostras, a mixagem e o uso efetivo de XA ficaram em aberto. |
| Controles | A chamada em `0x8003E440` chega à rotina que salta para `0xB0` com seletor `0x15`. A chamada em `0x8003E468` chega ao seletor `0x16` da mesma tabela do BIOS. | Os seletores correspondem à inicialização e leitura de controles `PAD_init2` e `PAD_dr`. O mapeamento de botões e a frequência das leituras ficaram em aberto. |
| CD | A tabela em `0x80055864` aponta para `0x1F801800–0x1F801803`. Em `0x80043BA8`, o código seleciona o banco de registradores em `0x80043BC0` e lê bytes enquanto verifica o estado do controlador. A rotina em `0x8004519C` referencia a mensagem de nova tentativa de leitura e o endereço `0x1F801802`, e passa o comando `0x06` à rotina `0x80044640`. A raiz do disco contém `ZBSPTREE.WAD;1`. | Os acessos correspondem à comunicação com a unidade e a sinais e respostas do controlador. O comando `0x06` indica leitura de setores com nova tentativa. O formato do WAD, seus consumidores e a sequência de leitura durante o jogo ficaram em aberto. |

Os nomes dos registradores e dos serviços vêm do mapa de hardware e da tabela de chamadas do BIOS. A investigação foi estática e nas rotinas selecionadas. [Mapa de E/S](https://psx-spx.consoledev.net/iomap/) · [Comandos da unidade de CD](https://psx-spx.consoledev.net/cdromdrive/#cdrom-read-commands) · [Serviços de controle do BIOS](https://psx-spx.consoledev.net/kernelbios/#bios-joypad-functions)

## Funções de plataforma em um jogo Linux

| Responsabilidade | Implementação no Farol de Névoa |
| --- | --- |
| Inicialização e ciclo de vida | O Linux carrega o ELF. O jogo abre uma janela e um contexto com GLFW, reage à solicitação de fechar e libera os recursos ao sair. |
| Vídeo e sincronização | OpenGL desenha a cena 3D e a interface, com teste de profundidade e troca de buffers. O relógio do GLFW alimenta a simulação em passos fixos de 120 Hz. |
| Áudio | O jogo sintetiza, mistura e envia PCM ao dispositivo padrão via ALSA. |
| Entrada | GLFW traduz teclado e controles compatíveis em comandos de movimento, salto e navegação. |
| Dados e progresso | Um jogo com recursos externos carrega arquivos do sistema, com leitura assíncrona quando necessário. Neste projeto, a geometria e os sons são gerados em código e o progresso é gravado no diretório de estado do usuário. |

## Rastreabilidade

| Evidência | SHA-256 ou identificador REA |
| --- | --- |
| BIN | `35d4b837108adc4c5313a45c0f203aa76bc0911873204e908512187379eb98ec` |
| CUE | `25b0c6fa83c3ad867684f551e769ce721fd81c23649b3fd389ad3f1a2ececbdb` |
| PS-X EXE extraído | `aabf1464f90b2e0b81e712b77aebbdb88f303b16ce830535e2b0cd886ee280f2` |
| Segmento de código e dados | `61195b527f5e4319cc2614c95f5ada62fd5bb17a2c86947f54a16dff46ade70a` |
| ELF de análise | `42ea4a94096fd9fc3bfb7c2f7bb17790d62baf61ac78de39750d663e01b45742` |
| REA · Ponto de entrada | `ev_e2b200f55b89f3f8e5dbaa033be5216bea57287919da04a65095fcc1612c9226` |
| REA · GPU | `ev_f9ee7b925ac8022384746dc1f0a7450fa2ca06aa5ae6fb0dfce51d519476744a`, `ev_533b7b822a7254851d0beacad806db30ce08c7564b9d8205e32c760e7ac179d8` |
| REA · SPU | `ev_fcde45c76c701d505a6c231d4a15ec28b9b456adb33041322b0e45872324b4ca` |
| REA · Controles | `ev_34fcd1f9063aa6696bcf316593321bd578899afa9212c0f7b7d46634ee6fdf67`, `ev_c7126fc0170f6d449eb8cf7fdf7b3ddd3acebec69c8bec9d0fbb52fda2a0f228` |
| REA · CD | `ev_514756965adca61799160b1d32eba6297e907b279b1a0075b2ca5594a83c80ae`, `ev_1270bb427037632b7e6be04ed3996e89dac7ad4bfb42af9a5cf2caa884af8229`, `ev_dfc51fa95ae828092e294c5178d2b4e119d0bfb03b5113a524743f908f4698d7` |
