# Bancada de Ótica

Jogo educacional 2D de óptica geométrica para o ensino médio. Desenvolvido por Gabriel Barroso no Projeto Integrador II de Ciência da Computação, em C11 com Allegro 5.

[Instalador para Windows 10/11 x64](entrega/BancadaDeOtica-Setup-x64.exe) · [Apresentação](documentacao/08-Apresentacao-Bancada-de-Otica.pptx) · [Créditos e licenças](CREDITOS.md)

## Instalar e jogar

Execute o EXE e abra **Bancada de Otica** pelo atalho com o cientista na área de trabalho. O EXE inclui o jogo, as DLLs, o runtime VC++ e os recursos. A instalação fica em `%LOCALAPPDATA%\Programs\BancadaDeOtica`. Para atualizar, feche o jogo e rode o novo EXE. Para desinstalar, feche o jogo e procure **Bancada de Ótica** em **Configurações > Aplicativos** ou execute `remover.cmd` na pasta instalada. O recorde permanece em `%LOCALAPPDATA%\BancadaDeOtica\recorde.txt`.

Arraste uma peça para um encaixe ou selecione-a e clique no encaixe. Use **Q/E** para girar em passos de 22,5°. Observe a previsão tracejada e clique em **Testar experimento** para medir o resultado. **G** alterna as guias ópticas, **M** alterna o áudio, **F9** abre ou fecha o laboratório livre e **Esc** sai do jogo.

| Fase | Objetivo |
| --- | --- |
| 1. Reflexão | Desvie a luz com um espelho e acenda a lâmpada. Compare os ângulos em relação à normal. |
| 2. Reflexões sucessivas | Use dois espelhos para contornar o obstáculo e atingir o sensor. |
| 3. Concentração | Use uma lente convergente para que o pavio receba pelo menos 95% da potência emitida e acenda a vela. |
| 4. Distribuição | Use uma lente divergente para que cada um dos três sensores receba pelo menos 10% da potência emitida. |

## Como funciona

- **Montagem e teste.** Alterar as peças recalcula a previsão. Durante o teste, a montagem fica travada e os sensores exibem o resultado. A fase é concluída quando todos atingem seus limiares.
- **Traçado óptico.** Cada raio segue até a interseção mais próxima. Espelhos refletem em torno da normal e lentes finas usam a aproximação paraxial, com abertura finita. Bordas, obstáculos e sensores terminam a trajetória. Cada raio tem limite de oito reflexões e doze interações ópticas.
- **Potência.** As fases 1 e 2 emitem um raio. As fases 3 e 4 dividem a potência por igual entre 15 raios paralelos. Cada sensor soma a potência dos raios que chegam até ele.
- **Campanha.** Cada fase começa com três tentativas. A terceira falha encerra a partida. Um acerto rende 100 pontos mais 25 por tentativa restante, até 700 pontos na campanha. O maior placar é salvo em segundo plano.
- **Laboratório livre.** Usa o mesmo motor em uma bancada independente, com emissor móvel, espelhos, lentes, sensores e obstáculos. Permite ajustar potência, limiar e curvatura e consultar as leituras durante a edição.

## Integração e arquivos

As setas indicam chamadas entre módulos. A campanha e o laboratório compartilham o motor óptico e as funções de desenho.

```mermaid
flowchart TD
    Main["main.c · eventos e modos"]
    Main --> Input["input.c · comandos da campanha"]
    Main --> Lab["debug_lab.c · laboratório livre"]
    Main --> View["view.c · telas e transformações"]
    Main --> Audio["audio.c · trilha e efeitos"]
    Main --> Record["record.c · persistência"]
    Input --> Game["game.c · tentativas e progressão"]
    Input --> Phase["phase.c · peças e sensores"]
    Game --> Phase
    Phase --> Optics["optics.c · traçado e potência"]
    Lab --> Optics
    View --> Lab
```

| Arquivos | Responsabilidade |
| --- | --- |
| `main.c` | Inicializa o Allegro e os recursos, cria a janela e coordena eventos, desenho e troca de modo. |
| `input.c/.h`, `game.c/.h` | Traduzem eventos em ações. A campanha controla telas, tentativas e pontuação. |
| `phase.c/.h`, `optics.c/.h` | Definem as quatro bancadas, encaixes e metas. O motor resolve interseções, reflexão, lentes e potência por sensor. |
| `debug_lab.c/.h`, `view.c/.h` | Editam e desenham o laboratório. A interface desenha a campanha, o cientista e as guias e usa coordenadas lógicas de 1280 × 720. |
| `audio.c/.h`, `record.c/.h` | Reproduzem trilha e efeitos e persistem o recorde com gravação atômica em segundo plano. |
| `BancadaDeOtica.sln`, `BancadaDeOtica.vcxproj`, `packages.config` | Solução do Visual Studio, configuração de compilação e dependências NuGet. |
| `assets/`, `instalador/`, `entrega/` | Imagens, sons e fontes. Scripts de geração, instalação e remoção. EXE final. |
| `tests/` | Suítes de óptica, campanha, entrada e laboratório, além de capturas e medições no Windows. |
| `documentacao/`, `docs/` | Materiais da disciplina e captura da fase da lente convergente. |

## Compilar e testar

Abra [BancadaDeOtica.sln](BancadaDeOtica.sln) no Visual Studio 2026 com desenvolvimento para desktop em C++. Restaure o NuGet (Allegro 5.2.11.3) e compile em **Release x64**. A saída fica em `bin\x64\Release`.

No **x64 Native Tools Command Prompt**, execute `tests\run-tests.cmd` para rodar as quatro suítes com e sem otimização. Para testar a campanha e o recorde com o executável instalado, use `python tests/measure-fixed-window.py <caminho-do-exe> --config default-work --runs 1` em uma sessão interativa do Windows.

Para gerar o instalador, execute `instalador\gerar.ps1` com a pasta Release, o `vcruntime140.dll` redistribuível x64, uma pasta de saída nova, a versão e o hash completo do commit de origem do jogo. O script confere o ZIP incorporado ao EXE antes da entrega.
