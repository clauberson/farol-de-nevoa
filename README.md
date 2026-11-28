# Farol de Névoa

Pingo, um robô de manutenção, atravessa um arquipélago de plataformas para reacender um farol. Aproxime-se dos três relés de cada fase para energizar o portal. Passe pelo portal para liberar a fase seguinte. Cada fase tem um marco que se ativa ao passar sobre ele.

![Capturas do menu, das três fases e da tela de conclusão do Farol de Névoa](docs/capturas.png)

| Fase | Percurso |
| --- | --- |
| Jardim de Captação | Atravesse terraços desencontrados e contorne a caixa de manutenção. |
| Estaleiro Eólico | Embarque na balsa móvel, atravesse o vão e leve energia ao guindaste. |
| Espinha do Farol | Suba os terraços do farol e contorne ou salte os jatos de vapor. |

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

Em outra distribuição ou arquitetura Linux com as mesmas bibliotecas, compile localmente com esses comandos. Para forçar uma reconstrução, execute `make clean` seguido de `make`.

## Controles

| Teclado | Ação |
| --- | --- |
| WASD ou setas | Mover Pingo |
| Espaço | Saltar |
| R | Voltar ao último marco ou ao início da fase |
| Esc | Pausar, retomar ou sair do menu inicial |
| Backspace na pausa | Voltar ao menu |
| Setas no menu | Selecionar uma fase liberada |
| Enter | Confirmar, retomar ou avançar |

Controles reconhecidos pelo GLFW usam o analógico esquerdo ou direcional para mover, A para saltar ou confirmar, Start para pausar e Back/Select para voltar ao menu pela pausa.

Os relés ativados persistem após uma queda ou retorno manual dentro da fase. As fases liberadas e a conclusão da campanha ficam em `${XDG_STATE_HOME}/farol-de-nevoa`, com `~/.local/state/farol-de-nevoa` como padrão. Uma nova sessão seleciona a última fase liberada.

## Implementação e verificação

`src/game.cpp` contém mapas, física em passos de 120 Hz, progressão e marcos. `src/render.cpp` contém a câmera, os modelos geométricos e a interface. `src/main.cpp` implementa a janela, entrada, síntese dos efeitos sonoros e salvamento. A geometria, a arte e o áudio são gerados pelo próprio código do jogo.

A campanha foi percorrida da tela inicial até **Farol aceso** com eventos de teclado enviados à janela X11 do executável. A verificação incluiu pausa, salto entre plataformas, retorno ao marco com os relés preservados, transporte na balsa, liberação das duas fases e gravação da conclusão em um diretório temporário. O teste de áudio registrou a saída PCM da aplicação.

A [análise da imagem de PlayStation](ANALISE.md) descreve as evidências estáticas e o que elas dizem sobre as responsabilidades de plataforma.
