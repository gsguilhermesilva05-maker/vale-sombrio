# Atualização do protagonista V5

O backup integral de código, configuração, conteúdo e ferramentas está em `.backup/ProtagonistaV5_20261128_124335`.

Escopo de alteração registrado após a inspeção inicial

- `ValePixel.h` e `ValePixel.cpp` para o protagonista em C++, animação e retirada da ofensiva. O Ceifador e os demais inimigos compartilham esses arquivos.
- `ValeHUD.cpp` e `ValePauseMenu.cpp` para retirar os comandos desativados da interface.
- `ValeControlsTest.cpp` para atualizar os testes afetados.
- `DefaultGame.ini` para incluir os Flipbooks em Shipping.
- `Tools/ProtagonistV5.cs`, `Tools/ProtagonistV5Frames`, `Tools/import_protagonist_v5.py` e `Content/ValeSombrio/Characters/ProtagonistV5` para os novos recursos.
- Os candidatos à limpeza de conteúdo são os Flipbooks, sprites, texturas e efeitos exclusivos de espada e soco nas pastas `ValePixel` e `ValePixel/Hunter`. A remoção depende da verificação de referências do Unreal.

O Despertar Abissal fica temporariamente inativo. A carga por orbes, a barra e os dados de configuração permanecem disponíveis. Os botões do mouse continuam disponíveis no menu de pausa.

## Recursos e limpeza

- 91 quadros transparentes de 256 × 224, 91 sprites e 12 Flipbooks. A subida do agachamento reutiliza os quadros da descida em ordem inversa.
- Os sprites usam pivô em (128, 208) e escala de 1 pixel por unidade Unreal. A cápsula mantém as alturas anteriores de pé e agachado.
- O desenho foi reconstruído com formas articuladas e renderizado com System.Drawing. As poses, os contornos e as sombras são aproximações da arte conceitual.
- 90 pacotes ofensivos de Hunter e ValePixel foram movidos para `OfensivaArquivada` após consulta ao Asset Registry. As ferramentas dependentes do combate removido estão em `FerramentasLegadas`, no mesmo backup.
- O SHA-256 dos outros 353 arquivos de conteúdo originais coincide com o backup. O resultado da auditoria está em `Saved/Logs/V5Preservacao.json`.
- A compilação Development Editor passou no Unreal 5.8.4. O importador criou os Flipbooks e as referências para seus quadros. O Paper2D emitiu avisos sobre materiais opcionais do importador ao criar os sprites. A captura em PIE confirmou a renderização com o material configurado pelo projeto.

## Validação

- `V5PIE.json` registra a classe e o Flipbook em uso, o componente visual sem colisão, o HUD, a câmera, o spawn do Ceifador, o agachamento e o menu Esc. A automação de agachamento cobre Ctrl, retorno em pé, corrida, salto e cliques esquerdo e direito durante a transição de postura.
- A mesma sessão confirmou o checkpoint, o dano recebido, Hurt, Death e o reaparecimento com vida restaurada.
- `V5Regressao.json` registra o golpe real do Ceifador, a preservação da recompensa de XP por dano injetado pelo teste, a geração e coleta do orbe, a barra Abissal e o Despertar inativo. Também verificou caminhada para a esquerda, queda e aterrissagem.
- `V5PIE_Idle.png` mostra o protagonista, o cenário e o HUD renderizados em PIE. Ao virar para a esquerda, o jogo espelha o sprite, incluindo o G da manga.
- O comando E e seu código de interação foram preservados. A interação por E, cada passagem do mapa e o desempenho em longas sessões ficaram fora da validação dirigida.

## Shipping Win64

- Saída em `Builds/V5/Windows/VilaSombria.exe`. O AutomationTool encerrou com código 0 depois de compilar, cozinhar, empacotar e arquivar.
- O atalho `Vila Sombria.lnk` na Área de Trabalho aponta para o executável V5. A cópia do atalho anterior está em `Builds/V5/AtalhoAnterior_134337.lnk`.
- A execução Shipping abriu o Vale Sombrio. A inspeção de `Saved/Logs/ShippingSmoke.png` confirmou o protagonista V5, o HUD e o Ceifador renderizados. Os controles foram testados em PIE.
