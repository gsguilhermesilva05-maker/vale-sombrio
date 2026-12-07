# LV_ValeSombrio

Mapa persistente do primeiro protótipo de Vila Sombria.

## Conteúdo persistido

O arquivo `LV_ValeSombrio.umap` foi criado e salvo pelo Unreal Editor 5.8.4. A inspeção automatizada carregou o nível e encontrou 243 atores: 223 meshes estáticas, 1 PlayerStart, 1 volume de checkpoint, 1 volume de saída e 14 luzes pontuais.

## Regiões

- **A — Floresta inicial:** PlayerStart, árvores, placa e primeira lanterna.
- **B — Primeiras casas:** construções medievais, barris, caixas e obstáculos baixos.
- **C — Centro da vila:** rua modular de pedras, casas iluminadas, carroça e poças.
- **D — Passagem antiga:** arco de pedra, plataformas de salto e checkpoint.
- **E — Saída:** floresta mais densa, marco/portal e gatilho de conclusão.

## Edição e geração

Os objetos do cenário são atores e meshes persistentes, não geometria temporária do `BeginPlay`. O arquivo `Tools/generate_village_level.py` cria o mapa inicial e interrompe se o `.umap` já existir, preservando alterações manuais. Depois da criação, edite o nível diretamente no Unreal Editor.

O cenário usa meshes básicas da Engine com materiais provisórios próprios, sem dependências pagas ou assets externos. A configuração de iluminação utiliza luz fria, lanternas quentes e neblina; a atmosfera final e o desempenho visual ainda precisam de avaliação em Play.
