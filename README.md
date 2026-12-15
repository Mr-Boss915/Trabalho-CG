## Compilar (Linux/CMake)
```bash
cmake -S . -B build
cmake --build build -j
cd "Tarefas CG" && ../build/viewer [cena.txt] [largura]
```
Usa o SDL3 do sistema ou baixa e compila junto se nao houver. Rodar de dentro de `Tarefas CG` (texturas e `.obj` sao lidos de la). No Windows continua valendo o projeto do Visual Studio.

Em Linux com Wayland + driver NVIDIA, o SDL3 compilado so com X11 pode dar segfault ao abrir a janela. Contorno (renderizacao por software, que e o que o projeto usa):
```bash
SDL_FRAMEBUFFER_ACCELERATION=0 SDL_RENDER_DRIVER=software ../build/viewer
```

## Formato da cena
O txt com o conteudo da cena se encontra em arquives/scenes e para alterar o arquivo que o main pega e em viewer.cpp

Tokens separados por espaço ou quebra de linha; linhas que começam com `#` são comentários.
Favor usar quebra de linha para objetos e espaco para transformacoes
```
camera   eye(3) lookAt(3) up(3) fov
janela   largura altura z          # distância do olho à janela = abs(eye.z - z)
window   d xmin xmax ymin ymax     # alternativa a janela: distância focal e limites em coordenadas de câmera

projection perspective | ortho | oblique [angulo k]   # padrão: perspective; cabinet = 45 0.5, cavaleira = 45 1
ambient  r g b
background r g b

light    posição(3) intensidade(3)
directional    direcao(intensidade) intensidade(3)
light    posição(3) direcao(3) intensidade(3) raiomax/min(2)

sphere   centro(3) R   ka(3) kd(3) ks(3) n
plane    Q(3) u(3) v(3) ka(3) kd(3) ks(3) n  [bounded] [texture arquivo escala]
cylinder base(3) eixo(3) H R ka(3) kd(3) ks(3) n  [open] 
cone     base(3) eixo(3) H R ka(3) kd(3) ks(3) n
mesh     tetra | arquivo.obj  ka(3) kd(3) ks(3) n
```
Exemplo

```
camera
0.25 0.25 0.5
0.25 0.14 0.22
0 1 0
38
 
janela
0.6 0.6 0.2
 
ambient
0.3 0.3 0.3
 
background
0.3 0.3 0.3
 
light
0.15 0.39 0.48
0.6 0.6 0.6
 
directional
-1 -1 -0.6
0.35 0.35 0.45
 
spot
0 2.6 0.8
0 -1 -0.15
1 0.9 0.6
20 12

plane
0.05 0.4 0.1
0 0 0.5
0.4 0 0
0.686 0.933 0.933
0.686 0.933 0.933
0.686 0.933 0.933
30
bounded

mesh
cubo_q.obj
0.1 0.8 0.1
0.1 0.8 0.1
0.3 0.3 0.3
30
pivot
0.25 0.12 0.3
rotatey
45
translate
-0.04 0 0

Cone e cilindro podem incluir ou nao suas tampas com a adicao do termo open na criacao segue exemplo

cylinder
0.25 0.1 0.17
0 1 0
0.08
0.03
1 1 0.1
1 1 0.1
0.3 0.3 0.3
30
open
pivot
0.25 0.1 0.17
shear
0.8 0 0 0 0 0


planos podem ou nao ser infitos
com o uso do termo bounded apos seus parametros


plane
0.05 0.1 0.1
0 0.3 0
0.4 0 0
0.686 0.933 0.933
0.686 0.933 0.933
0.686 0.933 0.933
30
bounded

```
### Transformacoes
```
translate tx ty tz
scale sx sy sz
rotatex g | rotatey g | rotatez g
rotate ax ay az g          rotateq ax ay az g     # eixo arbitrário: mudança de base / quatérnio
shear xy xz yx yz zx zy
mirror px py pz nx ny nz
pivot cx cy cz
matrix m00 m01 ... m33   # 16 valores, linha a linha

```
```Inserir apos os objetos```

### Terminal
 
`list`, `select N`, `pick X Y`, `info`, `pivot X Y Z`, `translate`, `scale`, `rotatex|y|z`,
`rotate`, `rotateq`, `shear`, `mirror`, `reset`, `export`, `cam` (`cam d D`, `cam window x0 x1 y0 y1`), `zoom F`, `proj persp|ortho|oblique`, `recarregar`, `ajuda`, `sair`.
 
`export` imprime uma linha `matrix` com a matriz acumulada do objeto; cole-a no `.txt` depois
do objeto para guardar a transformação.


### Controles
 
| Entrada | Ação |
| --- | --- |
| Clique esquerdo | Seleciona o objeto (picking); o ponto clicado vira o pivot |
| Arrastar esquerdo | Aplica a transformação do modo atual |
| Arrastar direito | Orbita a câmera |
| Arrastar do meio | Pan |
| Roda | Zoom (muda a janela) |
| Shift + roda | Aproximar (dolly) |
| `+` / `-` | Zoom in / zoom out |
| `1` `2` `3` | Projeção: perspectiva, ortográfica, oblíqua |
| `T` `R` `V` `C` `H` `M` | Modo: translação, rotação, rotação em torno do olhar, escala, cisalhamento, espelho |
| `X` `Y` `Z` / Espaço | Eixo da transformação / todos |
| `W A S D Q E` | Move a câmera |
| `Backspace` | Desfaz as transformações do objeto selecionado ||
| `Esc` | Sai |

### Requisitos

| Item | Requisito | Peso | Situação | Comentario |
| --- | --- | --- | --- | --- |
| 1.1 | Coerência temática | Obrig. | Atendido | Farol: ilha com farol, casa, pinheiros e cais (`Farol.txt`) |
| 1.2 | Todos os objetos no primeiro octante | Obrig. | Atendido | cena em metros, x, y, z > 0 |
| 1.3.1 | Esfera, cilindro, cone e malha | Obrig. | Atendido | - |
| 1.3.2 | Pelo menos quatro materiais distintos | Obrig. | Atendido | mar, grama, pedra, madeira, folhagem, metal... |
| 1.3.3 | Pelo menos uma textura | Obrig. | Atendido | `madeira.jpg` no cais (textura so em plano) |
| 1.4.1 | Translação | Obrig. | Atendido | - |
| 1.4.2 | Rotação em torno de x, y ou z | Obrig. | Atendido | - |
| 1.4.2 | Rotação em eixo arbitrário  | Obrig. | Atendido | - |
| 1.4.3 | Escala | Obrig. | Atendido | - |
| 1.4.4 | Cisalhamento | +0,5 | Atendido | - |
| 1.4.5 | Espelho em relação a plano arbitrário | +0,5 | Atendido | - |
| 1.5.1 | Luz pontual | Obrig. | Atendido | - |
| 1.5.2 | Luz spot | +1,0 | Atendido | - |
| 1.5.3 | Luz direcional | +0,5 | Implementada, fora da cena | suportada (token `directional`), mas o Farol nao usa |
| 1.5.4 | Luz ambiente | Obrig. | Atendido | - |
| 2.1 | Eye, At point e Up | Obrig. | Atendido | - |
| 2.2 | Distância focal e janela (xmin, xmax, ymin, ymax) | Obrig. | Atendido | token `window` |
| 3.1 | Projeção em perspectiva | Obrig. | Atendido | - |
| 3.1.1.1 | Zoom out | Obrig. | Atendido | roda / tecla `-` / `zoom` |
| 3.1.1.2 | Zoom in | Obrig. | Atendido | roda / tecla `+` / `zoom` |
| 3.1.2 | Perspectiva com um, dois e três pontos de fuga | +0,5 cada | Atendido | `Farol_1pf.txt`, `Farol_2pf.txt`, `Farol_3pf.txt` |
| 3.2 | Projeção ortográfica | +0,5 | Atendido | tecla `2` |
| 3.3 | Projeção oblíqua | +0,5 | Atendido | tecla `3` |
| 5.1 | Função de pick | Obrig. | Atendido | - |
| 5.2 | Interface gráfica | +0,5 a 1,0 | Atendido | painel lateral no viewer (abas Objeto, Camera, Luzes) |


| Biblioteca | Uso |
| --- | --- |
| SDL3 | Janela interativa do visualizador |




### Cena final (Farol)
`Farol.txt` usa: esfera (ilha), cilindro (farol, chaminé, troncos), cone (topo, copas), malha (casa = cubo escalado), plano com textura (cais),
luz pontual (sol), direcional (céu), spot (facho do farol apontado para o cais) e ambiente.
Transformações: translação, escala, rotação em eixo arbitrário (`rotateq` na casa), cisalhamento (chaminé) e espelho (pinheiro refletido no plano z = 0,5).
Pontos de fuga (mesma cena, só muda `camera`/`window`): 1 ponto = visada paralela a z; 2 pontos = visada horizontal girada 45° em y; 3 pontos = visada inclinada para baixo.

### Interface gráfica (painel lateral)
O viewer abre com um painel à direita da imagem; tudo que ele faz também existe como tecla ou comando de terminal.
Segurar `-`/`+` repete a ação.
- **Objeto:** seleciona (clique na imagem, próximo, desselecionar), modo (translação, rotação, rotação em torno do olhar/quatérnio, escala, cisalhamento), espelho, eixo, passo, aplicar `- / +`, resetar, pivot (x, y, z) e a matriz acumulada.
- **Camera:** projeção (perspectiva, ortográfica, oblíqua com ângulo e k), zoom in/out, Eye (x, y, z), At (x, y, z), distância focal `d`, limites da janela `xmin/xmax/ymin/ymax` e reset.
- **Luzes:** hora do dia (6h a 18h), ambiente (r, g, b) e cada fonte (posição, direção, cor e, na spot, abertura externa/interna).
- **Geral:** salvar imagem (`captura.ppm`).

### Hora do dia (luz pontual como sol)
Na aba Luzes, `hora` move a primeira luz pontual da cena num arco no plano x-y. A posição escrita no `.txt` é o **meio-dia** (ponto mais alto); às 6h e às 18h ela fica na altura do alvo da câmera, a ±R em x, com R = altura do sol acima do alvo. Sol baixo fica mais fraco e alaranjado.
Botões: `-`/`+` (15 min), 6h, 9h, Meio-dia, 15h, 18h. Editar a posição da luz à mão redefine o meio-dia.
