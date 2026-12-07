# Vale Sombrio

Vale Sombrio é um protótipo de exploração lateral desenvolvido em Unreal Engine 5. O projeto usa o nome interno VilaSombria e explora a travessia de uma vila sombria com cenários e personagens em pixel art. A versão atual inclui movimentação lateral, corrida, salto e agachamento.

## Tecnologia

- Unreal Engine 5.8, conforme a associação de `VilaSombria.uproject`.
- C++ para o módulo de jogo e Paper2D para sprites e flipbooks.
- Python e Editor Scripting Utilities para ferramentas de desenvolvimento no editor.

## Estrutura

| Caminho | Conteúdo |
| --- | --- |
| `VilaSombria.uproject` | Arquivo do projeto Unreal. |
| `Content/ValePixel/` | Mapas, sprites e demais assets do protótipo em pixel art. |
| `Content/ValeSombrio/` | Mapa 3D anterior e materiais. |
| `Config/` | Configurações do projeto, dos mapas padrão e dos controles. |
| `Source/VilaSombria/` | Código C++ de gameplay, personagem, controle e interface. |
| `Tools/` | Ferramentas de desenvolvimento e arquivos-fonte de arte. |

## Como abrir

1. Instale o Unreal Engine 5.8. No Windows, instale também a toolchain C++ do Visual Studio com MSVC e Windows SDK.
2. Abra `VilaSombria.uproject`. Se o editor solicitar a compilação do módulo, aceite.
3. Abra o nível padrão `Content/ValePixel/Maps/LV_VilaSombria_Renovada.umap` e pressione **Play** no editor.

Os binários e os pacotes do jogo são gerados localmente. As notas de desenvolvimento estão em [PROTAGONISTA_V5.md](PROTAGONISTA_V5.md) e [RELATORIO_CODEX.md](RELATORIO_CODEX.md).

## Status

O projeto está em fase de protótipo jogável. A versão em pixel art está em desenvolvimento e o mapa 3D anterior continua disponível no projeto.
