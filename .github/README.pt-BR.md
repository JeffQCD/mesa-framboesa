# Mesa Framboesa

*[English](README.md)*

Um driver Vulkan para o **Raspberry Pi 4**: o do próprio [Mesa](https://www.mesa3d.org/) (V3DV), com correções e
otimizações para a GPU dele, a VideoCore VI (V3D 4.2). Acompanha o Mesa original, e nenhuma mudança detecta ou
favorece um programa específico.

> [!IMPORTANT]
> Em desenvolvimento, sobre uma versão de desenvolvimento do Mesa (27.0-devel). Ainda não há pacote para baixar: é
> preciso compilar. Ele fica em uma pasta própria e nunca substitui o driver do sistema.

## O que muda

Trinta e nove patches sobre o Mesa original [`c2d46a57663`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/c2d46a57663).

**Mais rápido**

| Patch | O que faz |
|---|---|
| [Early-Z com `discard`](https://github.com/JeffQCD/mesa-framboesa/commit/65fc969cfd8) | A GPU pula o que está escondido atrás de outra coisa, mesmo em objetos com textura recortada (folhas, grades, cabelo) |
| [Early-Z com estêncil](https://github.com/JeffQCD/mesa-framboesa/commit/7e1e1445c05) | O mesmo para objetos desenhados com o teste de estêncil, uma máscara usada em sombras, água e outros efeitos |
| [Dynamic rendering](https://github.com/JeffQCD/mesa-framboesa/commit/7cb5eb594cf) | Em programas que usam esse recurso do Vulkan, a GPU não recarrega mais a imagem antiga à toa em resoluções como 1080p |
| [Profundidade sem uso](https://github.com/JeffQCD/mesa-framboesa/commit/cff541a82f7) | Muitos programas deixam ligado o buffer de profundidade (o que está na frente do quê) mesmo ao desenhar o que não precisa dele. A GPU não o lê mais da memória nem o grava de volta à toa |
| [Shaders pesados](https://github.com/JeffQCD/mesa-framboesa/commit/b578d2fe459) | Shaders são os programas que calculam cada ponto da imagem. Alguns, como borrões com muitas amostras, não cabiam na memória interna da GPU e rodavam pela metade da capacidade. Mais deles agora rodam com ela toda |
| [Leitura de buffers](https://github.com/JeffQCD/mesa-framboesa/commit/3412a8fb38c) | Alguns programas conferem, antes de cada leitura, se ela está dentro dos próprios dados. Essa conferência custava mais que a leitura. Agora a GPU faz as duas de uma vez, o que acelera shaders que leem muitos dados de vértice assim |
| [Menos trabalho da CPU por desenho](https://github.com/JeffQCD/mesa-framboesa/commit/f6571dc9cba) | Para cada objeto desenhado, o driver lista a memória que a GPU vai usar. Antes ele percorria todas as vagas possíveis, quase sempre vazias. Agora percorre só as usadas, o que deixa mais tempo de CPU para o programa |
| [Reuso da memória de descritores](https://github.com/JeffQCD/mesa-framboesa/commit/5f0551d696f) | Os programas listam as texturas e os buffers de cada objeto em blocos de memória que eles reaproveitam. O driver limpava o bloco inteiro toda vez; agora limpa só a parte usada |
| [Limite da cor](https://github.com/JeffQCD/mesa-framboesa/commit/00f5f066fe8) | Muitos shaders terminam garantindo que a cor está dentro da faixa válida. Nos formatos de imagem mais comuns a GPU já faz isso sozinha, e agora esse passo a mais é retirado |
| [Teste de opções](https://github.com/JeffQCD/mesa-framboesa/commit/071f9653192) | Um mesmo shader costuma servir para muitos tipos de material e confere, em cada ponto, quais opções estão ligadas. Cada conferência gastava dois passos da GPU. Agora gasta um |
| [Cor que ninguém vê](https://github.com/JeffQCD/mesa-framboesa/commit/c3e86855a8d) | Para marcar sombras ou descobrir o que está na frente, programas costumam desenhar objetos com a cor desligada. A GPU ainda calculava a cor de cada ponto e depois a jogava fora. Agora ela pula esse trabalho |
| [Proteção de memória](https://github.com/JeffQCD/mesa-framboesa/commit/666076ffe55) | Programas podem pedir que o driver impeça leituras fora dos próprios dados. A GPU fazia essa conferência de novo em cada ponto da imagem. Quando o lugar lido é sempre o mesmo, a CPU agora confere uma vez por desenho, o que encurta bastante os shaders desses programas |

**Corrigido**

| Patch | O que dava errado |
|---|---|
| [Áreas parciais de desenho](https://github.com/JeffQCD/mesa-framboesa/commit/e59f40401a2) | Limpar uma parte da tela podia apagar o que estava ao lado |
| [Saída direta para a tela](https://github.com/JeffQCD/mesa-framboesa/commit/72d98e4b5ab) | Programas que desenham direto na tela, sem área de trabalho, podiam ter os buffers de 1080p recusados. Surgiu em versões recentes do Mesa |
| [Leitura da imagem da tela](https://github.com/JeffQCD/mesa-framboesa/commit/23a66a5a929) | Alguns programas que desenham direto na tela, sem área de trabalho, nem abriam: o driver dizia que os shaders podiam ler a imagem exibida e depois se recusava a criá-la |
| [Tempo dos quadros na tela](https://github.com/JeffQCD/mesa-framboesa/commit/9cf03a3c35a) | Programas que desenham direto na tela e perguntam quando cada quadro foi mesmo exibido fechavam sozinhos: o driver não informava ao resto do Mesa como ler o relógio da GPU |
| [Recorte em profundidade](https://github.com/JeffQCD/mesa-framboesa/commit/aaeada8b4a0) | Buracos no que é desenhado exatamente no plano mais distante, como o céu de um jogo |
| [Recorte em profundidade, faixa invertida](https://github.com/JeffQCD/mesa-framboesa/commit/781a178e02a) | Os mesmos buracos em programas que guardam a profundidade ao contrário, com o mais próximo no valor mais alto |
| [Faixas estreitas de profundidade](https://github.com/JeffQCD/mesa-framboesa/commit/37ce35838bc) | Programas podem reservar uma fatia bem fina da profundidade para alguns objetos. Se a fatia ficava em uma das pontas, os objetos podiam sumir |
| [Cor de fundo](https://github.com/JeffQCD/mesa-framboesa/commit/bbdd4bca129) | Programas podem preencher a tela com uma cor fora da faixa válida. Em alguns formatos de imagem a GPU a guardava assim, e o que era misturado por cima saía com a cor errada |
| [Constante de mistura](https://github.com/JeffQCD/mesa-framboesa/commit/5b6b512b674) | Programas podem misturar o que desenham usando uma cor fixa, escolhida por eles. Se ela estava fora da faixa válida, alguns formatos de imagem saíam com a cor errada |
| [Bordas suaves em recortes](https://github.com/JeffQCD/mesa-framboesa/commit/0538a9028fe) | Programas podem usar a transparência de folhas e grades para suavizar as bordas (`alphaToCoverage`). Em formatos de imagem com 16 bits por canal, ou junto com operações de bits na cor, os objetos desenhados assim podiam sair errados ou sumir por completo |
| [Operações de bits com bordas suavizadas](https://github.com/JeffQCD/mesa-framboesa/commit/474ba264a86) | Programas podem desenhar em várias imagens ao mesmo tempo e inverter ou combinar os bits das cores. Com a suavização de bordas (MSAA) ligada, isso estragava as outras imagens do mesmo desenho, em alguns formatos |
| [Operações de bits em mais formatos](https://github.com/JeffQCD/mesa-framboesa/commit/3c8e40eeaa1) | Inverter ou combinar os bits das cores dava a cor errada em imagens com 16 bits por canal ou com números negativos |
| [Operações de bits, fechamento](https://github.com/JeffQCD/mesa-framboesa/commit/fe8f4253786) | As mesmas operações podiam fechar o programa quando ele escrevia só alguns dos canais de cor |
| [Operações de bits com 4 bits por canal](https://github.com/JeffQCD/mesa-framboesa/commit/528c3e87bf6) | As mesmas operações misturavam os canais de cor em dois formatos compactos de imagem, por exemplo o vermelho com o verde |
| [Operações de bits com 10 bits por canal](https://github.com/JeffQCD/mesa-framboesa/commit/8f50d394825) | As mesmas operações davam cores um pouco erradas em um dos dois formatos com 10 bits por canal |
| [Dados de vértice sem uso](https://github.com/JeffQCD/mesa-framboesa/commit/d1c1169acd4) | Quando o programa mandava, em cada vértice, dados que o desenho não usava, partes dos modelos 3D podiam sumir e, em alguns casos, a GPU travava |
| [Recorte no geometry shader](https://github.com/JeffQCD/mesa-framboesa/commit/9d3d06fa55c) | Em programas que cortam objetos por um plano (`gl_ClipDistance`) no geometry shader, uma etapa que cria ou muda formas na GPU, o corte era ignorado |
| [Imagens lineares, conteúdo](https://github.com/JeffQCD/mesa-framboesa/commit/05930204d71) | O programa podia ver uma versão antiga de uma imagem que tinha acabado de mudar (imagens no formato linear) |
| [Imagens lineares, planos](https://github.com/JeffQCD/mesa-framboesa/commit/3b3ce6fd0b8) | Alguns formatos de vídeo podiam fechar o programa (imagens no formato linear com vários planos) |
| [Imagens lineares, memória](https://github.com/JeffQCD/mesa-framboesa/commit/12d19313d37) | Ficar sem memória na hora errada fechava o programa |
| [Relatório de memória](https://github.com/JeffQCD/mesa-framboesa/commit/dd2f1f29761) | Ferramentas que acompanham o uso de memória recebiam relatórios que não batiam (`VK_EXT_device_memory_report`) |

**O que esperar:** depende de como cada programa desenha.

- Mais chance de ganhar: jogos 3D e emuladores que usam Vulkan, principalmente os que têm muitos objetos escondidos atrás
  de outros, ou os que usam dynamic rendering (um jeito mais novo de o programa dizer à GPU onde desenhar).
- Pouca ou nenhuma mudança: programas limitados pelo processador, e não pela GPU, e os que já contornam esses problemas
  por conta própria.

Nos nossos testes, alguns jogos 3D ficaram claramente mais rápidos e outros ficaram iguais.

O driver continua anunciando Vulkan **1.3**. Esta GPU não atende a tudo do 1.4; o que couber entra como extensão. Já acrescentadas: [`VK_KHR_push_descriptor`](https://github.com/JeffQCD/mesa-framboesa/commit/7e281c9b189), para programas que a pedem, [`VK_EXT_device_fault`](https://github.com/JeffQCD/mesa-framboesa/commit/95f3f0d1810), com a qual um programa pergunta se foi ele que travou a GPU, e [`VK_KHR_dynamic_rendering_local_read`](https://github.com/JeffQCD/mesa-framboesa/commit/e2f34b5e685), com a qual ele lê de volta o que acabou de desenhar direto da memória interna da GPU, sem passar pela RAM.

**OpenGL não é o objetivo aqui.** Para ele, continue com o driver do sistema.

## Compilar

No Raspberry Pi OS de 64 bits, baseado no Debian 13:

```bash
sudo apt install git meson ninja-build g++ pkg-config glslang-tools bison flex \
  python3-mako python3-yaml python3-packaging libdrm-dev libudev-dev libexpat1-dev zlib1g-dev libzstd-dev \
  libdisplay-info-dev libwayland-dev libwayland-bin libwayland-egl-backend-dev wayland-protocols \
  libx11-xcb-dev libxcb-dri3-dev libxcb-present-dev libxcb-randr0-dev libxcb-shm0-dev libxcb-sync-dev \
  libxcb-xfixes0-dev libxcb-keysyms1-dev libxshmfence-dev libxrandr-dev
git clone --depth 1 -b framboesa/27.0 https://github.com/JeffQCD/mesa-framboesa
cd mesa-framboesa
meson setup build --buildtype=release --prefix="$HOME/framboesa" --libdir=lib \
  -Dvulkan-drivers=broadcom -Dgallium-drivers= -Dplatforms=x11,wayland \
  -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Degl=disabled -Dglx=disabled -Dgbm=disabled \
  -Dllvm=disabled -Dvideo-codecs=
ninja -C build -j3
meson install -C build
```

O último passo não usa `sudo`: tudo vai para `~/framboesa`. O Pi esquenta ao compilar; use dissipador ou ventoinha.

Estas opções foram testadas compilando em um PC e rodando no Pi. Compilar no próprio Pi ainda não foi testado.

## Usar

Só o programa aberto deste jeito usa o driver:

```bash
VK_DRIVER_FILES=$(echo ~/framboesa/share/vulkan/icd.d/broadcom_icd.*.json) ./programa
```

Para conferir, o `vulkaninfo --summary` (pacote `vulkan-tools`) aberto do mesmo jeito deve mostrar `Mesa 27.0.0-devel`. Sem a variável, volta
o driver do sistema. Para desinstalar, apague `~/framboesa`.

## Como é testado

- Contra o Mesa sem modificações da mesma base, compilado com as mesmas opções.
- Com os testes de conformidade da Khronos (Vulkan CTS), um em cada dez: 36.989 certos, nenhuma falha. Isto não é uma
  certificação oficial.
- Em um único Raspberry Pi 4.

Se a imagem sair errada ou um programa fechar, teste também com o driver do sistema. Se só este falhar, abra uma
[issue](https://github.com/JeffQCD/mesa-framboesa/issues) com o programa, a cena e a saída do `dmesg`.

## Branches

- `framboesa/27.0`: a atual. O Mesa original com os patches em cima, um commit para cada.
- `framboesa/26.3`: Mesa 26.3.3 sem modificações, guardado como reserva.

## Créditos e licença

O Mesa é obra de seus muitos colaboradores, e o driver V3DV, da Igalia e da Raspberry Pi. O código mantém as licenças
originais, em sua maior parte MIT; veja as [licenças do Mesa](../docs/license.rst) e o [README original](../README.rst).

Os patches foram escritos com ferramentas de IA, o que cada commit declara.

Projeto independente, sem vínculo com o Mesa, a Raspberry Pi, a Broadcom ou a Khronos. Não relate ao Mesa os problemas
desta versão.
