# Farol de Névoa

[English](README.md) · **Português (Brasil)**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![CI](https://github.com/clauberson/farol-de-nevoa/actions/workflows/ci.yml/badge.svg)](https://github.com/clauberson/farol-de-nevoa/actions/workflows/ci.yml)

**English overview:** A native Linux 3D platformer featuring six stages, fixed-step physics, controller support and procedural geometry and audio. The game runs without a commercial game engine.

Pingo, um robô de manutenção, atravessa um arquipélago de plataformas para reacender um farol. Aproxime-se dos relés de cada fase para energizar o portal. Passe pelo portal para liberar a fase seguinte. Cada fase tem um marco que se ativa ao passar sobre ele.

![Capturas do menu, das fases e da tela de conclusão do Farol de Névoa](docs/capturas.png)

| Fase | Mecânica principal |
| --- | --- |
| Jardim de Captação | Terraços desencontrados e caixa de manutenção. |
| Estaleiro Eólico | Balsa móvel e travessia sobre o vão. |
| Espinha do Farol | Terraços altos e jatos de vapor. |
| Cais das Marés | Plataformas que sobem e descem periodicamente. |
| Passarela de Rajadas | Rajadas horizontais periódicas e caixas como abrigo. |
| Telhas Frágeis | Telhas que tremem, quebram após 0,8 s e retornam gradualmente. |

## Executar no Linux

Execute o binário a partir do diretório deste projeto.

```sh
./farol
```

O binário entregue é ELF x86-64 e referencia glibc 2.34, libstdc++, GLFW 3, OpenGL e ALSA. Use uma sessão gráfica com um contexto OpenGL 2.1 compatível. Os efeitos sonoros usam o dispositivo ALSA padrão quando disponível. No menu, use Enter para iniciar a fase selecionada.

## Compilar

Requer compilador C++17, Make, pkg-config e os pacotes de desenvolvimento de GLFW, OpenGL e ALSA. No Ubuntu, os pacotes de biblioteca são `libglfw3-dev`, `libgl-dev` e `libasound2-dev`.

```sh
make
./farol
```

## Controles

| Teclado | Ação |
| --- | --- |
| WASD ou setas | Mover Pingo |
| Espaço (segurar) | Saltar; solte para encurtar o salto |
| R | Voltar ao último marco ou ao início da fase |
| Esc | Pausar, retomar ou sair do menu inicial |
| Backspace na pausa | Voltar ao menu |
| Setas no menu | Selecionar uma fase liberada |
| Enter | Confirmar, retomar ou avançar |

Controles reconhecidos pelo GLFW usam o analógico esquerdo ou direcional para mover, A para saltar ou confirmar, Start para pausar e Back/Select para voltar ao menu pela pausa. O HUD exibe a quantidade de relés configurada na fase, sem assumir um número fixo.

As fases liberadas e a conclusão da campanha ficam em `${XDG_STATE_HOME}/farol-de-nevoa`, com `~/.local/state/farol-de-nevoa` como padrão. O progresso agora é salvo no arquivo único `progresso`, permitindo adicionar fases sem criar novos marcadores. Uma nova sessão seleciona a última fase liberada.

O jogo ainda importa os marcadores da versão original. Nesse caso, o marcador de conclusão `farol-aceso` libera o Cais das Marés, a quarta fase. O jogo migra o salvamento ao concluir uma fase.

## Implementação e verificação

`src/game.cpp` contém os mapas, a física em passos de 120 Hz, a progressão e os marcos. `src/render.cpp` contém a câmera, os modelos geométricos e a interface. `src/main.cpp` implementa a janela, entrada, síntese dos efeitos sonoros e salvamento. A geometria, a arte e o áudio são gerados pelo próprio código do jogo.

A física inclui salto variável, limite de queda relativo à altura mínima de cada fase, sombra do robô sobre plataformas e blocos e sinalização visual antes dos jatos de vapor. As seis fases reutilizam o mesmo formato de dados de `Stage`, com listas de plataformas, relés, blocos e perigos configuráveis.

No Cais das Marés, as plataformas móveis carregam Pingo enquanto sobem e descem. Na Passarela de Rajadas, o vento empurra Pingo para os lados, e as caixas dão abrigo a favor do vento. Nas Telhas Frágeis, as plataformas frágeis quebram 0,8 s depois que Pingo pisa nelas e retornam após 2,5 s, se houver espaço. O marco fica em uma plataforma firme.

## Arquitetura / Architecture

| Componente | Responsabilidade |
| --- | --- |
| `src/game.cpp` | Regras das fases, física a 120 Hz, progressão e checkpoints |
| `src/render.cpp` | Renderização OpenGL, câmera, modelos e interface |
| `src/main.cpp` | Janela, entrada, áudio e persistência |

```mermaid
flowchart LR
    A[Input / GLFW] --> B[Game simulation]
    B --> C[OpenGL renderer]
    B --> D[Progress storage]
    B --> E[Audio effects]
```

## Colaboração / Contributing

Ao reportar um problema, informe distribuição Linux, versão do compilador, GPU/driver, fase e passos de reprodução. Para alterações, compile com `make` e verifique manualmente as fases e os controles afetados. Consulte o licenciamento do repositório antes de redistribuir o código.

## Licença

Código e documentação originais sob [MIT](LICENSE), observadas as exclusões e atribuições em [NOTICE](NOTICE).
