# Mesa Framboesa

*[English](README.md)*

Um driver Vulkan para o **Raspberry Pi 4**: o do próprio [Mesa](https://www.mesa3d.org/) (V3DV), com correções e
otimizações para a GPU dele, a VideoCore VI (V3D 4.2). Acompanha o Mesa original, e nenhuma mudança detecta ou
favorece um programa específico.

> [!IMPORTANT]
> Em desenvolvimento, sobre uma versão de desenvolvimento do Mesa (27.0-devel). A versão 0.2
> ainda é parcial. Ela fica em uma pasta própria e nunca substitui o driver do sistema.

## O que muda

Quarenta e nove patches sobre o Mesa original [`156afc3340c`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/156afc3340c).

**Mais rápido**

| Nº | Patch | O que faz |
|--:|---|---|
| 2 | [Early-Z com `discard`](patches/faster/0002-keep-the-early-z-test-for-shaders-that-may-kill-fragments.patch) | A GPU pula o que está escondido atrás de outra coisa, mesmo em objetos com textura recortada (folhas, grades, cabelo) |
| 4 | [Dynamic rendering](patches/faster/0004-detect-edge-padding-with-dynamic-rendering.patch) | Em programas que usam esse recurso do Vulkan, a GPU não recarrega mais a imagem antiga à toa em resoluções como 1080p |
| 9 | [Early-Z com estêncil](patches/faster/0009-keep-the-early-z-test-when-the-stencil-test-can-fail.patch) | A GPU também pula objetos escondidos desenhados com o teste de estêncil, uma máscara usada em sombras, água e outros efeitos |
| 11 | [Profundidade sem uso](patches/faster/0011-skip-loads-and-stores-of-unused-depth-stencil.patch) | Muitos programas deixam ligado o buffer de profundidade (o que está na frente do quê) mesmo ao desenhar o que não precisa dele. A GPU não o lê mais da memória nem o grava de volta à toa |
| 14 | [Shaders pesados](patches/faster/0014-limit-the-nir-scheduler-before-losing-threads.patch) | Shaders são os programas que calculam cada ponto da imagem. Alguns, como borrões com muitas amostras, não cabiam na memória interna da GPU e rodavam pela metade da capacidade. Mais deles agora rodam com ela toda |
| 15 | [Leitura de buffers](patches/faster/0015-flatten-divergent-ifs-around-a-buffer-load.patch) | Alguns programas conferem, antes de cada leitura, se ela está dentro dos próprios dados. Essa conferência custava mais que a leitura. Agora a GPU faz as duas de uma vez, o que acelera shaders que leem muitos dados de vértice assim |
| 16 | [Menos trabalho da CPU por desenho](patches/faster/0016-track-the-bos-used-by-the-uniforms-in-a-single-list.patch) | Para cada objeto desenhado, o driver lista a memória que a GPU vai usar. Antes ele percorria todas as vagas possíveis, quase sempre vazias. Agora percorre só as usadas, o que deixa mais tempo de CPU para o programa |
| 19 | [Limite da cor](patches/faster/0019-don-t-clamp-colors-that-the-tlb-clamps.patch) | Muitos shaders terminam garantindo que a cor está dentro da faixa válida. Nos formatos de imagem mais comuns a GPU já faz isso sozinha, e agora esse passo a mais é retirado |
| 22 | [Teste de opções](patches/faster/0022-set-the-flags-with-the-and-when-testing-bits.patch) | Um mesmo shader costuma servir para muitos tipos de material e confere, em cada ponto, quais opções estão ligadas. Cada conferência gastava dois passos da GPU. Agora gasta um |
| 23 | [Cor que ninguém vê](patches/faster/0023-don-t-compute-colors-that-are-masked-out.patch) | Para marcar sombras ou descobrir o que está na frente, programas costumam desenhar objetos com a cor desligada. A GPU ainda calculava a cor de cada ponto e depois a jogava fora. Agora ela pula esse trabalho |
| 26 | [Proteção de memória](patches/faster/0026-check-the-bounds-of-constant-ubo-loads-on-the-cpu.patch) | Programas podem pedir que o driver impeça leituras fora dos próprios dados. A GPU fazia essa conferência de novo em cada ponto da imagem. Quando o lugar lido é sempre o mesmo, a CPU agora confere uma vez por desenho, o que encurta bastante os shaders desses programas |
| 34 | [Reuso da memória de descritores](patches/faster/0034-only-clear-the-used-memory-when-resetting-a-descriptor-pool.patch) | Os programas listam as texturas e os buffers de cada objeto em blocos de memória que eles reaproveitam. O driver limpava o bloco inteiro toda vez; agora limpa só a parte usada |
| 38 | [Leitura da imagem por canal](patches/faster/0038-only-read-the-tlb-components-that-are-used.patch) | Um shader que lê o que já está desenhado recebia sempre os quatro canais de cor. Agora recebe só os que usa |
| 40 | [Comandos para a GPU](patches/faster/0040-write-merged-packets-as-words.patch) | A CPU gravava parte dos comandos de cada desenho um byte por vez, em uma memória que é lenta para isso. Agora grava quatro de uma vez, o que deixa mais tempo de CPU para o programa |
| 41 | [Lista de memória de cada desenho](patches/faster/0041-remember-the-bos-added-recently-to-a-job.patch) | O driver procurava a mesma memória na lista várias vezes a cada desenho. Agora ele lembra as usadas há pouco |
| 47 | [Vagas de textura vazias](patches/faster/0047-don-t-check-for-null-textures-in-the-shader.patch) | Programas podem pedir para deixar vagas de textura vazias e ler zero nelas (`nullDescriptor`). A GPU então conferia se a vaga estava vazia em cada leitura de textura, em todos os shaders. Uma vaga vazia já devolve zero sozinha, e essa conferência saiu |
| 48 | [Vagas de buffer vazias, posição fixa](patches/faster/0048-check-for-null-ubos-with-a-constant-offset-on-the-cpu.patch) | O mesmo para os blocos de ajustes que o programa entrega aos shaders. Quando o lugar lido é sempre o mesmo, a CPU agora confere uma vez por desenho |
| 49 | [Vagas de buffer vazias, outras leituras](patches/faster/0049-load-from-null-buffers-without-a-branch.patch) | O mesmo para leituras cuja posição muda de ponto para ponto. Se a vaga está vazia, elas agora leem de um bloco de zeros, em vez de obrigar a GPU a fazer um desvio. O patch 15 passa a valer também nesses programas |

**Corrigido**

| Nº | Patch | O que dava errado |
|--:|---|---|
| 1 | [Relatório de memória](patches/fixes/0001-report-the-same-object-when-allocating-and-freeing-shader-bo.patch) | Ferramentas que acompanham o uso de memória recebiam relatórios que não batiam (`VK_EXT_device_memory_report`) |
| 3 | [Áreas parciais de desenho](patches/fixes/0003-require-supertile-alignment-to-skip-tile-loads.patch) | Limpar uma parte da tela podia apagar o que estava ao lado |
| 5 | [Imagens lineares, memória](patches/fixes/0005-fix-failure-to-allocate-the-shadow-of-a-linear-image.patch) | Ficar sem memória na hora errada fechava o programa |
| 6 | [Imagens lineares, planos](patches/fixes/0006-only-copy-the-planes-in-the-view-to-the-shadow-of-a-linear-i.patch) | Alguns formatos de vídeo podiam fechar o programa (imagens no formato linear com vários planos) |
| 7 | [Recorte em profundidade](patches/fixes/0007-avoid-clipping-primitives-that-are-on-the-z-clip-planes.patch) | Buracos no que é desenhado exatamente no plano mais distante, como o céu de um jogo |
| 8 | [Imagens lineares, conteúdo](patches/fixes/0008-keep-the-shadow-of-linear-images-up-to-date.patch) | O programa podia ver uma versão antiga de uma imagem que tinha acabado de mudar (imagens no formato linear) |
| 10 | [Saída direta para a tela](patches/fixes/0010-import-images-that-lack-the-tfu-readahead-padding.patch) | Programas que desenham direto na tela, sem área de trabalho, podiam ter os buffers de 1080p recusados. Surgiu em versões recentes do Mesa |
| 12 | [Recorte no geometry shader](patches/fixes/0012-honor-gl-clipdistance-writes-from-geometry-shaders.patch) | Em programas que cortam objetos por um plano (`gl_ClipDistance`) no geometry shader, uma etapa que cria ou muda formas na GPU, o corte era ignorado |
| 13 | [Dados de vértice sem uso](patches/fixes/0013-renumber-vertex-attributes-after-dropping-unused-inputs.patch) | Quando o programa mandava, em cada vértice, dados que o desenho não usava, partes dos modelos 3D podiam sumir e, em alguns casos, a GPU travava |
| 17 | [Recorte em profundidade, faixa invertida](patches/fixes/0017-use-a-margin-for-the-z-clip-planes-that-covers-inverted-rang.patch) | Os mesmos buracos em programas que guardam a profundidade ao contrário, com o mais próximo no valor mais alto |
| 18 | [Faixas estreitas de profundidade](patches/fixes/0018-make-the-smallest-viewport-z-scale-relative-to-the-depth.patch) | Programas podem reservar uma fatia bem fina da profundidade para alguns objetos. Se a fatia ficava em uma das pontas, os objetos podiam sumir |
| 20 | [Cor de fundo](patches/fixes/0020-clamp-the-clear-color-of-unorm-formats.patch) | Programas podem preencher a tela com uma cor fora da faixa válida. Em alguns formatos de imagem a GPU a guardava assim, e o que era misturado por cima saía com a cor errada |
| 21 | [Constante de mistura](patches/fixes/0021-clamp-the-blend-constants-of-unorm-formats.patch) | Programas podem misturar o que desenham usando uma cor fixa, escolhida por eles. Se ela estava fora da faixa válida, alguns formatos de imagem saíam com a cor errada |
| 24 | [Leitura da imagem da tela](patches/fixes/0024-accept-sampled-swapchain-images-for-displays.patch) | Alguns programas que desenham direto na tela, sem área de trabalho, nem abriam: o driver dizia que os shaders podiam ler a imagem exibida e depois se recusava a criá-la |
| 25 | [Tempo dos quadros na tela](patches/fixes/0025-implement-the-device-timestamp-hook.patch) | Programas que desenham direto na tela e perguntam quando cada quadro foi mesmo exibido fechavam sozinhos: o driver não informava ao resto do Mesa como ler o relógio da GPU |
| 27 | [Bordas suaves em recortes](patches/fixes/0027-lower-alpha-to-coverage-before-changing-the-color.patch) | Programas podem usar a transparência de folhas e grades para suavizar as bordas (`alphaToCoverage`). Em formatos de imagem com 16 bits por canal, ou junto com operações de bits na cor, os objetos desenhados assim podiam sair errados ou sumir por completo |
| 28 | [Operações de bits com bordas suavizadas](patches/fixes/0028-track-per-sample-color-output-for-each-render-target.patch) | Programas podem desenhar em várias imagens ao mesmo tempo e inverter ou combinar os bits das cores. Com a suavização de bordas (MSAA) ligada, isso estragava as outras imagens do mesmo desenho, em alguns formatos |
| 29 | [Operações de bits, fechamento](patches/fixes/0029-fix-logic-ops-on-colors-with-less-than-4-components.patch) | As mesmas operações podiam fechar o programa quando ele escrevia só alguns dos canais de cor |
| 30 | [Operações de bits com números negativos](patches/fixes/0030-fix-logic-ops-on-signed-render-targets.patch) | Inverter ou combinar os bits das cores dava a cor errada em imagens que guardam números negativos |
| 31 | [Operações de bits com 16 bits por canal](patches/fixes/0031-fix-logic-ops-on-16-bit-norm-render-targets.patch) | O mesmo em imagens com 16 bits por canal |
| 32 | [Operações de bits com 4 bits por canal](patches/fixes/0032-fix-logic-ops-on-abgr4-and-argb4-render-targets.patch) | As mesmas operações misturavam os canais de cor em dois formatos compactos de imagem, por exemplo o vermelho com o verde |
| 33 | [Operações de bits com 10 bits por canal](patches/fixes/0033-fix-logic-ops-on-bgr10a2-render-targets.patch) | As mesmas operações davam cores um pouco erradas em um dos dois formatos com 10 bits por canal |
| 37 | [Leitura da imagem dentro de condições](patches/fixes/0037-don-t-read-the-tlb-inside-control-flow.patch) | Um shader que lia o que já estava desenhado só em alguns pontos podia receber lixo nos outros |
| 42 | [Dados de vértice trocados](patches/fixes/0042-do-not-write-the-vpm-right-after-reading-it.patch) | Muito raramente, com outro programa usando a GPU ao mesmo tempo, um valor lido de um vértice podia vir trocado por outro que o shader estava gravando |
| 45 | [Máscara de amostras sem MSAA](patches/fixes/0045-honor-the-sample-mask-without-multisampling.patch) | Programas podem escolher quais amostras de cada ponto são desenhadas. Sem suavização de bordas (MSAA), o driver ignorava a escolha e desenhava objetos que não deviam aparecer |

**Acrescentado**

| Nº | Patch | Para que serve |
|--:|---|---|
| 35 | [`VK_KHR_push_descriptor`](patches/extensions/0035-implement-vk-khr-push-descriptor.patch) | Para programas que pedem essa extensão. Não muda a velocidade |
| 36 | [`VK_EXT_device_fault`](patches/extensions/0036-implement-vk-ext-device-fault.patch) | Um programa pergunta se foi ele que travou a GPU |
| 39 | [`VK_KHR_dynamic_rendering_local_read`](patches/extensions/0039-implement-vk-khr-dynamic-rendering-local-read.patch) | Um programa lê de volta o que acabou de desenhar direto da memória interna da GPU, sem passar pela RAM |
| 43 | [Nome da versão](patches/version/0043-report-the-framboesa-version-in-driverinfo.patch) | O driver informa a versão da Framboesa no campo `driverInfo` |
| 44 | [`VK_EXT_vertex_input_dynamic_state`](patches/extensions/0044-implement-vk-ext-vertex-input-dynamic-state.patch) | Um programa muda o formato dos vértices sem preparar outro pipeline. Trocar de formato a cada desenho custa menos processador |
| 46 | [Parte da `VK_EXT_extended_dynamic_state3`](patches/extensions/0046-implement-part-of-vk-ext-extended-dynamic-state3.patch) | Um programa muda mais cinco ajustes sem preparar outro pipeline: modo do polígono, máscara de amostras, máscara de cor, vértice que define a cor e faixa de profundidade no estilo do OpenGL |

Os patches são aplicados na ordem dos números.

**O que esperar:** depende de como cada programa desenha.

- Mais chance de ganhar: jogos 3D e emuladores que usam Vulkan, principalmente os que têm muitos objetos escondidos atrás
  de outros, ou os que usam dynamic rendering (um jeito mais novo de o programa dizer à GPU onde desenhar).
- Pouca ou nenhuma mudança: programas limitados pelo processador, e não pela GPU, e os que já contornam esses problemas
  por conta própria.

Nos nossos testes, alguns jogos 3D ficaram claramente mais rápidos e outros ficaram iguais.

O driver continua anunciando Vulkan **1.3**. Esta GPU não atende a tudo do 1.4; o que couber entra como extensão.

**OpenGL não é o objetivo aqui.** Para ele, continue com o driver do sistema.

## Baixar

No Raspberry Pi OS de 64 bits, baseado no Debian 13, baixe o pacote da página de [versões](https://github.com/JeffQCD/mesa-framboesa/releases), extraia onde quiser
e abra o programa por ele:

```bash
tar -xf mesa-framboesa-0.2-arm64.tar.xz
./mesa-framboesa-0.2/framboesa ./programa
```

Só esse programa usa o driver. Para desinstalar, apague a pasta.

## Compilar

No Raspberry Pi OS de 64 bits, baseado no Debian 13:

```bash
sudo apt install git meson ninja-build g++ pkg-config glslang-tools bison flex \
  python3-mako python3-yaml python3-packaging libdrm-dev libudev-dev libexpat1-dev zlib1g-dev libzstd-dev \
  libdisplay-info-dev libwayland-dev libwayland-bin libwayland-egl-backend-dev wayland-protocols \
  libx11-xcb-dev libxcb-dri3-dev libxcb-present-dev libxcb-randr0-dev libxcb-shm0-dev libxcb-sync-dev \
  libxcb-xfixes0-dev libxcb-keysyms1-dev libxshmfence-dev libxrandr-dev
git clone --depth 1 -b patches https://github.com/JeffQCD/mesa-framboesa
cd mesa-framboesa
scripts/apply.sh   # baixa o Mesa original e aplica os patches
cd src-patched
meson setup build --buildtype=release --prefix="$HOME/framboesa" --libdir=lib \
  -Dvulkan-drivers=broadcom -Dgallium-drivers= -Dplatforms=x11,wayland \
  -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Degl=disabled -Dglx=disabled -Dgbm=disabled \
  -Dllvm=disabled -Dvideo-codecs=
ninja -C build -j3
meson install -C build
```

O último passo não usa `sudo`: tudo vai para `~/framboesa`. O Pi esquenta ao compilar; use dissipador ou ventoinha.

Estas opções foram testadas compilando em um PC e rodando no Pi. Compilar no próprio Pi ainda não foi testado.

## Usar o que você compilou

Só o programa aberto deste jeito usa o driver:

```bash
VK_DRIVER_FILES=$(echo ~/framboesa/share/vulkan/icd.d/broadcom_icd.*.json) ./programa
```

Para conferir, o `vulkaninfo --summary` (pacote `vulkan-tools`) aberto do mesmo jeito deve mostrar `Framboesa 0.2` em `driverInfo`. Sem a variável, volta
o driver do sistema. Para desinstalar, apague `~/framboesa`.

## Como é testado

- Contra o Mesa sem modificações da mesma base, compilado com as mesmas opções.
- Com os testes de conformidade da Khronos (Vulkan CTS), um em cada dez: 38.952 certos, nenhuma falha. Isto não é uma
  certificação oficial. A rodada completa fica para a versão 1.0.
- Alguns patches mexem no compilador de shaders, que o OpenGL também usa. Por isso ele foi conferido, com um teste em cada cinco:
  todos os 22.341 resultados iguais aos do Mesa original.
- Em um único Raspberry Pi 4.

Se a imagem sair errada ou um programa fechar, teste também com o driver do sistema. Se só este falhar, abra uma
[issue](https://github.com/JeffQCD/mesa-framboesa/issues) com o programa, a cena e a saída do `dmesg`.

## O que há neste repositório

- `mesa`: o Mesa original, sem modificações, como submódulo preso no commit para o qual os patches foram feitos.
- `patches/`: um arquivo por patch, em pastas: `faster` (mais rápido), `fixes` (correções), `extensions` (extensões) e `version` (nome da versão).
- `scripts/apply.sh`: junta os dois em `src-patched`.

Para passar a um Mesa mais novo, ou ver quais patches ele já dispensa:

```bash
git -C mesa fetch --depth 1 origin main
scripts/apply.sh --check FETCH_HEAD
```

O script lista os patches que o Mesa já tem e os que não aplicam mais. Para tirar um patch, apague o arquivo dele.

A branch `framboesa/27.0` guarda o formato antigo, com os patches como commits sobre o Mesa, até o patch 44. Não é mais atualizada.

## Créditos e licença

O Mesa é obra de seus muitos colaboradores, e o driver V3DV, da Igalia e da Raspberry Pi. O código mantém as licenças
originais, em sua maior parte MIT; veja as [licenças do Mesa](https://docs.mesa3d.org/license.html). Cada patch segue a licença dos arquivos que muda.

Os patches foram escritos com ferramentas de IA, o que cada patch declara.

Projeto independente, sem vínculo com o Mesa, a Raspberry Pi, a Broadcom ou a Khronos. Não relate ao Mesa os problemas
desta versão.
