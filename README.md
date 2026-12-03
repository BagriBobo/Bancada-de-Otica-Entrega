# Bancada de Ótica

Jogo educacional 2D de óptica geométrica para o ensino médio, desenvolvido por Gabriel Barroso no Projeto Integrador II de Ciência da Computação. A campanha usa espelhos e lentes para ensinar como a luz reflete, se concentra e se espalha.

[Instalador para Windows 10/11 x64](entrega/BancadaDeOtica-Setup-x64.exe) · [Apresentação](documentacao/08-Apresentacao-Bancada-de-Otica.pptx) · [Créditos e licenças](CREDITOS.md)

## Como jogar

Arraste uma peça do inventário até um encaixe ou selecione a peça e clique no encaixe. Use **Q/E** para girá-la em passos de 22,5°. O feixe tracejado mostra a previsão enquanto você monta. Clique em **Testar experimento** para confirmar. **G** alterna as guias, **M** silencia o áudio, **F9** alterna o laboratório livre e **Esc** fecha o jogo.

| Fase | Objetivo |
| --- | --- |
| 1. Reflexão | Use um espelho para desviar o raio até o sensor e acender a lâmpada. |
| 2. Reflexões sucessivas | Use dois espelhos para contornar o obstáculo e chegar ao sensor. |
| 3. Concentração | Use uma lente convergente para que o pavio receba pelo menos 95% da potência emitida e acenda a vela. |
| 4. Distribuição | Use uma lente divergente para que cada um dos três sensores receba pelo menos 10% da potência emitida. |

## Como o jogo funciona

**Montagem e teste.** [phase.c](phase.c) guarda os layouts das quatro fases, controla os encaixes e calcula a previsão sempre que a montagem muda. Ao confirmar, a fase usa os valores previstos como resultado do experimento, trava a montagem e mostra o feixe contínuo. A fase é vencida quando todos os sensores atingem seus limites de potência.

**Motor óptico.** [optics.c](optics.c) encontra a interseção mais próxima de cada raio e registra o caminho em segmentos. Bordas, obstáculos e sensores encerram o trajeto. Espelhos planos redirecionam o raio pela fórmula `D − 2(D · N)N`, em que `D` é a direção incidente e `N` é a normal unitária do espelho. Lentes finas mudam a direção conforme a distância do ponto de impacto ao eixo óptico e a distância focal. O foco positivo reúne raios paralelos próximos ao eixo e o negativo os espalha. O motor limita cada trajeto a 8 reflexões e 12 interações com espelhos ou lentes.

**Potência luminosa.** As duas primeiras fases usam um raio e as duas últimas usam 15 raios paralelos. A potência total é dividida igualmente entre os raios. Cada sensor soma a potência dos raios que terminam nele e compara o total com seu limite. O painel mostra a potência e a quantidade de raios recebidos.

**Campanha e recorde.** [game.c](game.c) começa cada fase com três tentativas. Um teste malsucedido gasta uma tentativa e a terceira falha encerra a campanha. O acerto rende 100 pontos mais 25 por tentativa restante, até 700 pontos na campanha. [record.c](record.c) grava o melhor placar em segundo plano em `%LOCALAPPDATA%\BancadaDeOtica\recorde.txt`.

**Laboratório livre.** [debug_lab.c](debug_lab.c) usa o mesmo motor óptico com uma bancada editável. Você pode mover o emissor, adicionar espelhos, lentes, obstáculos e sensores, além de ajustar a potência emitida, os limites dos sensores e a curvatura das lentes. A leitura é atualizada durante a manipulação. Pressione **F9** novamente para voltar à tela anterior.

## Arquitetura

As setas mostram quem encaminha eventos, aplica regras ou consulta os resultados para desenhar as telas.

```mermaid
flowchart TD
    A["main.c · fila de eventos do Allegro"]
    A --> I["input.c · comandos da campanha"]
    A --> L["debug_lab.c · laboratório livre"]
    A --> V["view.c · telas e recursos visuais"]
    A --> S["audio.c · trilha e efeitos"]
    A --> R["record.c · recorde"]
    I --> G["game.c · regras e progressão"]
    I --> P["phase.c · montagem e sensores"]
    G --> P
    P --> O["optics.c · traçado e potência"]
    L --> O
    V --> G
    V --> P
    V --> L
```

## Mapa dos arquivos

### Código

| Arquivo | Conteúdo |
| --- | --- |
| [main.c](main.c) | Inicializa o Allegro, carrega imagens e fontes, cria a janela e processa eventos, animação e troca de modo. |
| [input.c](input.c) / [input.h](input.h) | Converte eventos em ações, arraste e rotação. O cabeçalho declara o resultado do evento e os sinais usados pelo áudio. |
| [game.c](game.c) / [game.h](game.h) | Controla telas, tentativas, pontuação e progressão. O cabeçalho define o estado da campanha. |
| [phase.c](phase.c) / [phase.h](phase.h) | Implementa layouts, peças, encaixes e resultados do teste. O cabeçalho define as estruturas de fase, peças e alvos. |
| [optics.c](optics.c) / [optics.h](optics.h) | Calcula interseções, reflexão, lentes finas e potência recebida. O cabeçalho define a geometria, os raios, a cena e o resultado do traçado. |
| [debug_lab.c](debug_lab.c) / [debug_lab.h](debug_lab.h) | Processa a edição e desenha a bancada livre. O cabeçalho define os componentes e o estado do laboratório. |
| [view.c](view.c) / [view.h](view.h) | Desenha telas, bancada, painel, cientista e guias. O cabeçalho declara componentes visuais e transformações entre janela, interface lógica de 1280 × 720 e bancada. |
| [audio.c](audio.c) / [audio.h](audio.h) | Reproduz a trilha em loop e os efeitos de encaixe e sensor. O cabeçalho expõe as operações e o estado de áudio. |
| [record.c](record.c) / [record.h](record.h) | Lê o recorde e salva por meio de uma fila de gravação. O cabeçalho declara as funções de leitura e persistência. |

### Build, recursos e entrega

| Arquivos | Conteúdo |
| --- | --- |
| [BancadaDeOtica.sln](BancadaDeOtica.sln), [BancadaDeOtica.vcxproj](BancadaDeOtica.vcxproj), [packages.config](packages.config) | Solução do Visual Studio, configurações C11 de Debug/Release x64 e dependência NuGet Allegro 5.2.11.3, respectivamente. O projeto copia os recursos após compilar. |
| `assets/bancada-arte.png`, `assets/cientista.png` | Folhas de sprites da bancada e das animações do cientista, respectivamente. |
| `assets/audio/quiet-library.ogg`, `encaixe.wav`, `sensor.wav` | Trilha de fundo e efeitos de encaixe e ativação do sensor, respectivamente. |
| `assets/fonts/Inter.ttf`, `Rajdhani-SemiBold.ttf`, `Inter-OFL.txt`, `Rajdhani-OFL.txt` | Fontes do corpo e dos títulos da interface e suas respectivas licenças. |
| `tests/optics_tests.c`, `game_tests.c`, `input_tests.c`, `lab_tests.c` | Suítes de óptica, campanha e recorde, entrada e renderização, e laboratório livre, respectivamente. |
| `tests/run-tests.cmd`, `capture-widescreen.c`, `capture-widescreen.cmd` | Executor de testes, gerador de capturas das telas e script que compila e executa o gerador, respectivamente. |
| `tests/measure-memory.py`, `measure-fixed-window.py` | Utilitários de janela e memória no Windows e roteiro que automatiza cenários em janelas de tamanho fixo, respectivamente. |
| `instalador/gerar.ps1`, `instalar.ps1`, `remover.ps1`, `instalar.cmd`, `remover.cmd` | Geração do pacote, instalação, remoção e dois atalhos de linha de comando que chamam os scripts correspondentes. |
| `instalador/Instalacao.txt`, `LICENCAS-TERCEIROS.txt` | Instruções de instalação e avisos legais que acompanham o pacote. |
| [BancadaDeOtica-Setup-x64.exe](entrega/BancadaDeOtica-Setup-x64.exe), [SHA256SUMS.txt](entrega/SHA256SUMS.txt) | Instalador final e checksum SHA-256. |
| [fase-3.png](docs/fase-3.png) | Captura da fase da lente convergente. |
| `README.md`, [CREDITOS.md](CREDITOS.md), `.gitattributes`, `.gitignore` | Guia do projeto, créditos, atributos do Git e regras de exclusão, respectivamente. |

<details>
<summary>Documentos da disciplina</summary>

| Arquivo em <code>documentacao/</code> | Conteúdo |
| --- | --- |
| [01-One-Sheet-Paper.docx](documentacao/01-One-Sheet-Paper.docx) | Proposta, público-alvo e mecânica central. |
| [02-Projeto-de-Software.docx](documentacao/02-Projeto-de-Software.docx) | Requisitos e projeto técnico. |
| [03-Cronograma-e-Kanban.docx](documentacao/03-Cronograma-e-Kanban.docx) | Planejamento das tarefas e entregas. |
| [04-Prova-de-Conceito.docx](documentacao/04-Prova-de-Conceito.docx) | Registro do protótipo de reflexão. |
| [05-MVP-Tecnico.docx](documentacao/05-MVP-Tecnico.docx) | Registro da campanha inicial de duas fases. |
| [06-Evidencias-da-Entrega-Final.docx](documentacao/06-Evidencias-da-Entrega-Final.docx) | Evidências de funcionamento e validação da v1.1.0. |
| [07-Matriz-de-Rastreabilidade.docx](documentacao/07-Matriz-de-Rastreabilidade.docx) | Relação entre requisitos, implementação e evidências. |
| [08-Apresentacao-Bancada-de-Otica.pptx](documentacao/08-Apresentacao-Bancada-de-Otica.pptx) | Slides de apresentação e demonstração. |

</details>

## Compilar e testar

Abra [BancadaDeOtica.sln](BancadaDeOtica.sln) no Visual Studio 2026 com as ferramentas de desenvolvimento em C++, restaure os pacotes NuGet e compile em **Release x64**. O executável e os recursos ficam em `bin\x64\Release\`.

Para rodar as quatro suítes com e sem otimização, abra o **x64 Native Tools Command Prompt** do Visual Studio na raiz do repositório e execute `tests\run-tests.cmd`.
