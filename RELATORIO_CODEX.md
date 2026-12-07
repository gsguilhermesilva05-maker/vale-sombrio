# Entrega e auditoria — Vila Sombria

## Demonstração Paper2D pixel art — 13/11/2026

- Novo mapa experimental salvo e editável: `/Game/ValePixel/Maps/LV_ValeSombrio_Pixel`, com 33 atores. O nível 3D original foi preservado byte a byte: SHA256 `82A7B7C0D4B27180F2229CD92FC42B1D52DA19614B9028EE96B371A82581A4EB`, igual ao backup desta etapa. Os 243 atores originais não foram recriados nem removidos.
- Backup anterior às mudanças: `.backup/antes-pixel-20261113/`, incluindo Content, Source, Config, descritor e relatório.
- Paper2D disponível na engine e habilitado no projeto. Cenário formado por sprites reais com transparência, sem filtro pixelado sobre o mapa 3D. São 37 PNGs originais, 37 sprites e sete flipbooks: idle, caminhada, corrida, salto, queda, ataque e inimigo. Arte rasterizada em grade por `Tools/pixel_art.py`, com paleta azul/cinza/laranja. **São placeholders estilizados e originais, não arte detalhada equivalente à referência**, e não usam assets extraídos de outros jogos.
- Vila com casas, árvores, lanternas, ruína e plataformas; dois planos de fundo com deslocamentos parallax diferentes. Colisão usa volumes invisíveis separados da arte. Plataforma mais alta ajustada para 96 cm, abaixo da altura máxima do salto existente.
- `ValePixelCharacter` deriva de `ValeCharacter`: reutiliza movimento, corrida, salto, agachamento, interação, checkpoint, respawn e pausa. `ValePixelGameMode` é override exclusivo do novo mapa. O mapa inicial padrão 3D não foi trocado.
- Câmera ortográfica sem lag, alinhada à grade de quatro unidades por pixel; escala inteira adaptada à viewport com base mínima de 384 pixels na largura. Texturas nearest-neighbor, sem mipmaps ou compressão com perdas; AA desativado somente enquanto o personagem pixel está ativo e restaurado no EndPlay. Não foi criado render target de resolução interna fixa: a área virtual varia para manter escala inteira em viewports de tamanhos diferentes.
- Espada no botão esquerdo do mouse, animação e intervalo entre golpes; inimigo patrulha e morre após três golpes. Contato causa dano, com invulnerabilidade temporária; cinco pontos de vida aparecem no HUD. Morte restaura vida e retorna ao checkpoint.
- **Compilação real aprovada:** `Saved/Logs/CodexPixelBuild.log`. **16 verificações dirigidas em PIE renderizado aprovadas**, registradas em `CodexPixelPIE.json`: classe, câmera, seis flipbooks, movimento, suporte do chão/plano Y, inimigo, dano de contato, derrota por espada, checkpoint, morte/respawn com vida e conclusão. Ações de combate foram chamadas por API no teste; não se afirma validação física do clique do mouse ou de todas as teclas no novo mapa.
- A inspeção visual encontrou e corrigiu a atribuição de sprites em componentes estáticos, a geometria dos assets, os planos de corte, o lado de observação/enquadramento da câmera e o espelhamento da espada. Compilações adicionais ocorreram para corrigir erros reais e essas falhas visuais; as 14 verificações antigas e a suíte inteira não foram repetidas. Captura real em `Saved/Screenshots/WindowsEditor/Vale_Pixel.png`; dados de sprites em `CodexPixelSprites.json` e enquadramento em `CodexPixelVisual.json`.
- Pendências: travessia manual completa, conferência física dos controles, acabamento artístico, efeitos/sons de combate e avaliação de desempenho da nova demo. A lanterna preserva a interação e a mensagem, mas sua textura unlit não escurece junto com o componente de luz. Não foi produzido Shipping nem instalada dependência externa.
- Para jogar: abrir `VilaSombria.uproject`, carregar `Content/ValePixel/Maps/LV_ValeSombrio_Pixel` e pressionar Play. A/D mover, Shift correr, Espaço pular, Ctrl agachar, E interagir, Esc pausar e clique esquerdo atacar. O mapa 3D permanece em `Content/ValeSombrio/Maps/LV_ValeSombrio` para comparação.

## Finalização otimizada — 13/11/2026

- **12 verificações novas aprovadas em PIE renderizado:** A/D, Shift e sua liberação, Espaço, Ctrl e sua liberação, E apagando e reacendendo a luz, Esc pausando e retomando, e mensagem exata de conclusão ao entrar na saída. Foram enviados eventos simulados de teclas ao PlayerController, passando pelos mappings reais; não são teclas físicas do Windows. Evidência: `Saved/Logs/CodexControles.txt`. A conclusão foi testada por reposicionamento no gatilho, sem percorrer toda a fase.
- Teste direcionado em `Source/VilaSombria/Private/ValeControlsTest.cpp`, condicionado a WITH_DEV_AUTOMATION_TESTS. Uma compilação incremental efetiva compilou o arquivo e gerou a DLL com sucesso (`CodexBuildControles.log`); a chamada inicial não detectou o novo fonte no cache e não compilou ações. As 14 verificações anteriores não foram repetidas.
- A primeira execução do roteiro falhou porque o framework encerrou o PIE ao iniciar a automação. Corrigida a ordem de inicialização. O capturador também recebeu proteção contra callbacks reentrantes. Os controles passaram após corrigir o roteiro; não foi necessário alterar seu código funcional.
- **Correções visuais confirmadas por capturas:** cores RGB das luzes corrigidas (o gerador usava argumentos posicionais de Color), luzes pontuais com unidades explícitas em lúmens, estrada alargada para remover lacunas com aparência de faixas, terreno ampliado em profundidade para apoiar as árvores e exposição automática desativada para estabilizar o brilho. Preservados materiais existentes; suas cores de base foram inspecionadas e estavam corretas. Gerador e reparador alinhados aos ajustes para não revertê-los.
- **Mapa salvo e recarregado, com 243 atores preservados**, sem recriar o cenário. Backup do mapa, configuração e gerador em `.backup/finalizacao-otimizada/`. Ajustes idempotentes em `Tools/fix_visual_level.py`.
- Inspecionadas imagens reais da floresta, centro e ponte em `Saved/Screenshots/WindowsEditor/Vale_*.png`, capturadas em 1920×1080. O personagem e a arquitetura continuam geométricos e provisórios; esta entrega não inclui acabamento artístico ou animações.
- Amostra final: **aproximadamente 112 FPS indicativos do editor**, 563 deltas de quadro em cerca de cinco segundos após aquecimento. Não é medição isolada da GPU nem benchmark de gameplay em 1080p; a resolução das capturas não garante a resolução da viewport medida. Nenhum gargalo foi comprovado, portanto não foram feitas otimizações especulativas. Evidência: `Saved/Logs/CodexVisual.json`.
- **Status:** módulo compilado, protótipo inicia e os controles/mecânicas pendentes passaram em testes direcionados. Ainda falta uma travessia manual completa para avaliar todos os obstáculos e o desempenho durante o percurso. Abrir `VilaSombria.uproject`, carregar `LV_ValeSombrio` e pressionar Play. Sem Shipping ou novas dependências.

As pendências de controles/lanterna/conclusão listadas no histórico abaixo foram resolvidas pelos testes acima; a travessia completa e o acabamento artístico continuam pendentes.

## Atualização mais recente — ambiente C++ em 13/11/2026

**Compilação resolvida:** VilaSombriaEditor Win64 Development compilou com `Result: Succeeded`, gerando `Binaries/Win64/UnrealEditor-VilaSombria.dll`. Evidência: `Saved/Logs/CodexBuildAmbiente.log`. As seções posteriores descrevem o histórico anterior e não substituem este resultado.

### Ambiente identificado e corrigido

- Visual Studio **Professional 2026 Insiders**, versão **18.13.12409.143**, em `C:\Program Files\Microsoft Visual Studio\18\Insiders`. A instalação encontrada é Professional, e não Community. A detecção por vswhere exige `-prerelease` para incluir esse canal.
- Antes da intervenção, não havia `VC/Tools/MSVC`, e o componente C++ x64/x86 estava ausente do estado da instalação. Somente o compilador legado do ScopeCppSDK existia, insuficiente para Unreal.
- Após autorização explícita do usuário, o Installer adicionou **Ferramentas de Build do MSVC v14.50 para x64/x86**, ID `Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64`, com suas dependências oficiais. Também foi instalada a toolchain 14.52 como dependência do catálogo; o Unreal selecionou a 14.50 preferida automaticamente.
- MSVC selecionado: diretório **14.50.35717**, binários **14.50.35740**, compilador `cl.exe` **19.50.35740 x64** e linker **14.50.35740**. O Developer Command Prompt encontra ambos ao receber `-arch=x64 -host_arch=x64 -vcvars_ver=14.50`. A seleção explícita só afeta o processo do diagnóstico; nenhuma variável global foi fixada.
- Windows SDK existente: **10.0.28000.0**, com headers, bibliotecas x64 e `rc.exe` verificados. O UBT o reconheceu e compilou com ele. Não foi necessário trocar pelo 10.0.26100.
- Configurações XML do UBT no projeto e em AppData estavam vazias, sem versões antigas fixadas. Não foi necessário editar a engine ou modificar configurações globais de compilação.
- O Installer inicialmente retornou 5007 por falta de elevação. A execução elevada concluiu com **3010**, sinalizando reinicialização pendente. Não reiniciei o computador. A compilação funcionou mesmo assim.

### Erros reais corrigidos após detectar o compilador

1. Targets com `BuildSettingsVersion.V5` causavam divergência de configurações no ambiente compartilhado do Editor. Atualizados para **V7**, com ordem de includes **Unreal5_8**, nos dois arquivos Target.cs.
2. Include inexistente `Engine/PlayerStart.h` corrigido para `GameFramework/PlayerStart.h` em ValeWorldBuilder.cpp.
3. Variável local `Character` em ValePlayerController ocultava o membro de AController; renomeada para `ValePawn`.

Os arquivos anteriores foram preservados em `.backup/diagnostico-cpp-20261113`. Nenhuma região, construção, árvore ou material foi recriado.

### Mapa e configuração

O Unreal abriu novamente o nível existente e confirmou **243 atores, 223 meshes, 1 PlayerStart, 1 checkpoint, 1 saída e 14 luzes pontuais**. A comparação numérica de asset, posição, rotação e escala não encontrou meshes estáticas coincidentes. Isso não pretende detectar toda possível sobreposição intencional ou objetos apenas semelhantes.

O PlayerStart está em **(-2600, 0, 95)**. Não há override de GameMode no World Settings; portanto vale a configuração `/Script/VilaSombria.ValeGameMode`, cujo construtor seleciona ValeCharacter, ValePlayerController e ValeHUD. Os mapas padrão continuam apontando para LV_ValeSombrio. O personagem nativo mantém sua câmera lateral e a silhueta provisória sem animações esqueléticas.

Inspeção do mapa somente de leitura: hash SHA256 do `.umap` permaneceu `2D53EEC94911882AEB3962D348C7F29C3A813821C8CB7E492CBA739CF360CD3D`. O descritor foi restaurado com hash idêntico ao original após a inspeção de conteúdo. Evidências: `Saved/Logs/CodexInspecaoMapa.log` e `.json`.

### Validação em Play

**Play In Editor executado de verdade, com o módulo nativo carregado.** O teste está em `Tools/validate_pie.py`; resultados em `Saved/Logs/CodexPIE.json` e `.log`. A execução final encerrou com código 0, `error: null` e **14 verificações aprovadas**. Usou NullRHI e APIs de gameplay, sem simular teclas físicas.

| Verificação em PIE | Resultado final |
|---|---|
| Classe do personagem e possessão | ValeCharacter criado e possuído pelo Controller |
| Spawn e suporte do chão | Aprovado |
| Movimento lateral e plano Y | Aprovado; deslocamento superior a 100 cm e Y restrito |
| Câmera ao inverter a direção | Yaw permaneceu em 90 graus |
| Salto e aterrissagem | Aprovados; altura máxima do centro da cápsula aproximadamente 206 cm |
| Agachar e levantar | Aprovados; altura da cápsula diminuiu e retornou |
| Checkpoint e respawn | Volume acionado em X=1210; queda forçada retornou corretamente ao checkpoint |
| Pausar, estado pausado e retomar por API | Aprovados |

As tentativas iniciais do roteiro pararam por duas questões do próprio teste: exigência de retornar à mesma altura em um piso com pedras e base em alturas distintas, e nome Python incorreto `uncrouch` em vez de `un_crouch`. O roteiro foi corrigido para verificar aterrissagem com suporte no chão e a chamada Python correta; não foi necessário alterar gameplay por esses resultados.

**Ainda precisam de teste manual:** mappings físicos A/D, Shift, Espaço, Ctrl, E e Esc; corrida acionada pelo binding; alternância da lanterna; mensagem final no gatilho de saída; enquadramento visual, iluminação, sombras e FPS em 1080p. A pausa foi testada pela API da engine, portanto isso não comprova o binding Esc nem a aparência do HUD. As colisões foram exercitadas no suporte do terreno, salto e aterrissagem; não foi percorrido o trajeto inteiro nem validado cada obstáculo. O protótipo iniciou e suas mecânicas centrais passaram em PIE, mas a validação completa de jogabilidade ainda depende dessa conferência manual.

O log da engine também contém mensagens de `LogAutomationTest: Condition failed` durante a inicialização, antes do roteiro Python, já presentes em execuções anteriores. Elas não são resultados deste teste. O resultado delimitado acima vem do JSON do roteiro; não se afirma que todo o log do editor esteja livre de mensagens de erro. A inicialização também informa SDKs ausentes para plataformas que não são Win64; o build e a validação desta entrega são somente Win64.

### Como abrir

Abrir `C:\jogo 2d vinga\VilaSombria\VilaSombria.uproject` na Unreal 5.8.4, abrir `Content/ValeSombrio/Maps/LV_ValeSombrio` e pressionar Play. Não foi gerado Shipping. Controles preservados: A/D, Shift, Espaço, Ctrl, E e Esc.

---

## Histórico da entrega anterior

Data local: 13/11/2026. Projeto preservado, sem migração de engine.

## Estado real

- **Compilado: não.** A execução real final do Unreal Build Tool falhou na detecção da toolchain MSVC x64. Nenhuma DLL do jogo foi produzida.
- **Jogável: ainda não validado e bloqueado pelo módulo não compilado.** Não houve Play In Editor nem teste de controles.
- **Mapa salvo: sim.** LV_ValeSombrio.umap foi carregado, corrigido, salvo e recarregado pelo Unreal Engine 5.8.4 nesta execução.

## Auditoria inicial

Foram lidos o descritor, todos os arquivos C++ e regras de build, configurações, scripts Python, README, documento do mapa e logs relevantes. O inventário de Content contém um mapa e 15 materiais; não foram encontrados Blueprints, meshes importadas, esqueleto ou animações. As meshes utilizadas pelo cenário são primitivas da engine. Não foi encontrada imagem de referência entre os arquivos do projeto.

O projeto já possuía cenário persistente, cinco regiões, luzes, neblina, objetos medievais, PlayerStart e volumes etiquetados. Os logs anteriores registravam 243 atores. Os sistemas C++ de personagem, câmera, HUD, interação, pausa, checkpoint e conclusão existiam, mas não estavam compilados nem testados. ValeWorldBuilder atualmente verifica pontos do mapa no BeginPlay; não gera o cenário. Essa separação foi preservada. Os plugins declarados são PythonScriptPlugin e EditorScriptingUtilities.

Problemas identificados: callback dinâmico sem UFUNCTION; câmera herdando a rotação do personagem; pausa sem binding ativo durante pausa; retorno anterior ao primeiro checkpoint usando a posição da queda; altura de checkpoint fixa; materiais dinâmicos criados no construtor; dependência de classes EnhancedInput apesar do uso de mappings legados; base do terreno cobrindo apenas 3000 cm para percurso de aproximadamente 5600 cm.

## Alterações entregues

- Callback de gatilho registrado como UFUNCTION e includes explícitos dos componentes usados.
- Câmera com rotação absoluta e sem retração por colisões com o cenário. Limites horizontais do personagem existentes preservados; enquadramento nas extremidades ainda exige avaliação visual.
- Material M_Cloth local aplicado ao personagem, sem criar materiais dinâmicos no construtor.
- Altura e velocidade de agachamento explícitas.
- Respawn retorna à posição inicial ou checkpoint, zera velocidade, interrompe corrida/salto e entra em queda para aterrissar.
- Interação usa distância 3D de até 320 cm.
- Esc pode retomar a partida pausada; HUD desenha sobreposição de pausa.
- Classes de input alinhadas aos bindings legados existentes.
- Base persistente ampliada para 5800 cm, sem recriar ou duplicar atores. Gerador inicial atualizado; script de reparo pontual também é idempotente.
- Conexão de rede do Android File Server desativada nas configurações do projeto.
- Script de compilação local fornecido em Tools/compilar.ps1.

## Validação executada

| Verificação | Resultado |
|---|---|
| Backup antes das alterações | Source, Config, Tools, Content, README e descritor em .backup/codex-20261113 |
| Build inicial real | Falhou: Windows SDK não encontrado, mínimo informado 10.0.19041.0 |
| Detecção oficial vswhere | Retornou lista vazia; um cl.exe de ScopeCppSDK não equivale à toolchain MSVC x64 necessária |
| Build final real após correções | Falhou: MSVC x64 ausente/inválido; mínimo 14.38.33130, preferido 14.50.35717 |
| Reparo do mapa pelo Unreal | Sucesso; base ampliada e pacote salvo |
| Recarga do mapa salvo | Sucesso: 243 atores, 223 meshes, 1 PlayerStart, 1 checkpoint, 1 saída e 14 luzes pontuais |
| Restauração do .uproject | Hash SHA256 igual ao backup |
| Spawn, possessão, movimento, corrida, salto e agachamento | Não executados; dependem do módulo compilado |
| Interação, checkpoint, respawn, conclusão e pausa em execução | Não executados; correções apenas inspecionadas no código |
| Aparência, câmera, colisões e FPS em 1080p | Não avaliados em Play; execução do mapa usou NullRHI |

Para editar somente o conteúdo, o campo Modules do mesmo projeto foi temporariamente removido durante o commandlet e restaurado em finally. Nenhum projeto alternativo foi criado. Isso permite verificar assets, mas não comprova gameplay. A primeira tentativa de reparo falhou por escapes no caminho Python; a segunda, com barras normais, concluiu com zero erros e zero avisos no resumo do commandlet.

Evidências: Saved/Logs/CodexBuild.log, CodexBuildFinal.log, CodexMapValidation.log e CodexMapRepair.log. O primeiro build iniciou o serviço padrão UBA e o editor iniciou serviços locais padrão de cache/trace da engine; nenhum servidor de gameplay ou configuração de firewall foi criado. A chamada final de build usou -NoUBA -NoXGE.

## Pendências e como jogar

É necessário disponibilizar a toolchain C++ x64/x86 compatível e o Windows SDK ao Unreal. A instalação de componentes não foi feita, pois a missão exige autorização para instalar programas ou alterar configurações globais. O build final solicita MSVC Build Tools v14.50; o log inicial também apontou ausência do SDK. Após regularizar o ambiente, compilar novamente e corrigir eventuais erros que só então possam ser diagnosticados pelo compilador.

O script PowerShell fornecido foi bloqueado pela política de execução atual, que não foi alterada. O Build.bat foi chamado diretamente para obter o diagnóstico final. É possível compilar pelo editor/Visual Studio após configurar a toolchain.

Abrir C:\jogo 2d vinga\VilaSombria\VilaSombria.uproject. Depois de compilar o módulo, abrir /Game/ValeSombrio/Maps/LV_ValeSombrio e pressionar Play. Game Default Map e Editor Startup Map já apontam para esse nível; GameMode usa ValeCharacter, ValePlayerController e ValeHUD nativos. BP_ValeCharacter não foi criado porque o módulo nativo ainda não pode ser carregado.

Controles: A/D mover, Shift correr, Espaço pular, Ctrl agachar, E alternar lanterna próxima, Esc pausar/retomar. Há duas luzes etiquetadas para interação, checkpoint na passagem antiga e gatilho de conclusão na saída. Essas mecânicas ainda precisam de teste real. O personagem mantém silhueta provisória sem animações esqueléticas; a pausa é uma interface simples, sem menu de botões. Não há medição de desempenho nem garantia de percurso completo até a validação de gameplay.
