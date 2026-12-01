<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/brand/fluidez-lockup-dark.png">
    <img src="docs/brand/fluidez-lockup.png" alt="FluiDez Reader" width="420">
  </picture>
</p>

<p align="center">
  <strong>A leitura flui.</strong><br>
  Firmware de leitura para e-readers Xteink: rápido, econômico na bateria, com temas próprios e a sua imagem na tela de repouso.
</p>

<p align="center">
  <a href="https://github.com/micheljatuba/FluiDez-Reader/releases/latest"><img alt="Última versão" src="https://img.shields.io/github/v/release/micheljatuba/FluiDez-Reader?label=vers%C3%A3o"></a>
  <a href="https://github.com/micheljatuba/FluiDez-Reader/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/micheljatuba/FluiDez-Reader/actions/workflows/ci.yml/badge.svg?branch=main"></a>
  <a href="LICENSE"><img alt="Licença MIT" src="https://img.shields.io/badge/licen%C3%A7a-MIT-blue"></a>
</p>

> [!WARNING]
> **Instalação e atualizações por sua conta e risco.** A MJ Cloud Tecnologia não se responsabiliza por danos ao aparelho, perda de dados ou qualquer outro problema decorrente da instalação, da atualização ou do uso do FluiDez Reader.
>
> **Testado apenas no Xteink X4 Pro.** Os firmwares dos outros leitores (X3, X4, X4 Classic e Seeed Studio Sticky) são gerados a partir do mesmo código, mas não foram testados.

## Sobre

O **FluiDez Reader** é um firmware de código aberto para leitores de tinta eletrônica (e-ink). Ele nasceu como fork do [CrossInk](https://github.com/uxjulia/crossink), que por sua vez é baseado no [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader), e é modificado e mantido de forma independente por MJ Cloud Tecnologia.

O nome junta *flui* (a leitura flui) e *dez* (nota dez). A identidade visual, os recursos e as correções descritos abaixo são do FluiDez Reader. A visão e o escopo do projeto estão em [SCOPE.md](SCOPE.md).

## Destaques

### Notícias do dia, só texto

Escolha os sites que você acompanha e o leitor monta um jornal do dia em forma de livro: só texto, sem imagens, propagandas nem menus, com um resumo de vários parágrafos de cada matéria.

<table>
  <tr>
    <td align="center"><img src="docs/images/fluidez/news-edition.png" alt="Capa da edição Notícias de 30/11/2026, atualizada às 16:04, com a lista Nesta edição e a fonte Jornal da Serra com duas matérias" width="200"><br><sub>Capa da edição</sub></td>
    <td align="center"><img src="docs/images/fluidez/news-story.png" alt="Primeira página da matéria Biblioteca municipal abre aos domingos e ganha sala de leitura silenciosa, com data, autor e o texto em parágrafos" width="200"><br><sub>Matéria com o texto completo</sub></td>
  </tr>
</table>

- **Fontes à sua escolha:** na página **Notícias** do portal web (`http://fluidez.local/news`), adicione até 16 feeds RSS ou Atom ou escolha entre mais de 40 sugestões testadas no aparelho, agrupadas em notícias gerais (g1, Folha, BBC News Brasil), tecnologia, inteligência artificial (OpenAI, Google DeepMind, MIT Technology Review), segurança (Krebs on Security, BleepingComputer, The Hacker News) e Azure (Azure Blog, Azure Updates, Azure Architecture Blog).
- **Um livro por dia:** toque em **Notícias** na tela *Início* para abrir a edição salva ou atualizar agora. Ao atualizar, o leitor se conecta ao Wi-Fi, baixa as matérias e refaz a edição do dia, que fica como um único livro na estante.
- **Fácil de navegar:** na capa, toque numa fonte para ver os títulos e num título para ler a matéria. Cada matéria é um capítulo: **« Outras matérias** e **Próxima matéria »** ficam abaixo do título e no fim do texto, o botão **Voltar** sobe para o índice e a aba de capítulos do menu leva a qualquer matéria.
- **Texto completo do site:** quando o feed de uma fonte traz só uma prévia, ligue essa opção nela e o leitor abre a página de cada matéria para pegar o texto inteiro, deixando de fora menus, legendas, tweets e "leia também".
- **Só matérias novas:** a edição do dia deixa de fora o que já saiu em dias anteriores. Se não houver nada novo, o leitor avisa e abre a última edição.
- **Do seu jeito:** filtre por assuntos (para todas as fontes ou para cada uma), escolha quantas matérias por fonte, o tamanho do resumo e quantos dias de edições guardar na pasta **Notícias**; as mais antigas são apagadas sozinhas.

### Uma tela Início com a cara do FluiDez

Três temas próprios, feitos para a tela de tinta eletrônica: contraste alto, texto que não corta e um menu de ícones no rodapé. Eles mostram o progresso, o tempo restante e as estatísticas sem ler nada do cartão enquanto desenham, por isso o *Início* abre na hora.

<table>
  <tr>
    <td align="center"><img src="docs/images/fluidez/home-estante.png" alt="Tema FluiDez Estante: capa de Dom Casmurro, anel de progresso em 38%, botão Continuar e uma estante com as lombadas de seis livros" width="240"><br><sub><b>Estante</b> (padrão)</sub></td>
    <td align="center"><img src="docs/images/fluidez/home-cartoes.png" alt="Tema FluiDez Cartões: cartão com o livro atual, cartões com 12 h de leitura, 9 dias seguidos e 7 livros concluídos, e capas recentes" width="240"><br><sub><b>Cartões</b></sub></td>
    <td align="center"><img src="docs/images/fluidez/home-fluxo.png" alt="Tema FluiDez Fluxo: título do livro atual, barra de progresso, tempo restante e a lista A seguir com cinco livros" width="240"><br><sub><b>Fluxo</b></sub></td>
  </tr>
</table>

- **Estante:** a capa do livro atual, o progresso num anel e uma estante com as lombadas dos recentes. Escolha uma lombada e ela sobe, com o nome e o progresso logo abaixo.
- **Cartões:** o livro atual, o tempo de leitura, os dias seguidos e os livros concluídos, cada um no seu cartão, mais as capas recentes.
- **Fluxo:** só texto, sem ler nenhuma capa. É o *Início* mais rápido de todos.

Troque em **Configurações > Tela > Tema da interface**. Quem já usa outro tema continua com ele depois de atualizar.

### Qualquer imagem na tela de repouso

Seu personagem favorito, a foto do seu cachorro, aquele desenho que você ama: abra `http://fluidez.local/sleep` no celular ou no computador (página *Telas*), escolha a imagem, ajuste o enquadramento, o zoom, o brilho e o contraste e veja na hora como ela vai ficar em tons de cinza. Toque em **Salvar e usar no aparelho** e pronto: na próxima vez que você bloquear o leitor, é ela que aparece.

<table>
  <tr>
    <td align="center"><img src="docs/images/fluidez/sleep-web.png" alt="Página Telas do portal web, em português, com as abas Tela de descanso e Tela de inicialização, a imagem de um pôr do sol, os controles de encaixe, zoom, brilho e contraste e a prévia do e-ink" width="520"><br><sub>Página <i>Telas</i> do portal web</sub></td>
    <td align="center"><img src="docs/images/fluidez/sleep-custom.png" alt="Tela de repouso com a imagem de um pôr do sol sobre montanhas e um lago, com a frase Boa leitura, em quatro tons de cinza" width="200"><br><sub>No leitor</sub></td>
  </tr>
</table>

A conversão acontece no navegador, no tamanho exato da tela, e o leitor só exibe o arquivo pronto: nenhum processamento a mais no aparelho. Fotos JPG e PNG copiadas direto para a pasta `sleep` do cartão também funcionam; o leitor converte cada uma uma vez e depois ela abre tão rápido quanto um BMP.

Na mesma página, a aba **Tela de inicialização** faz o mesmo com a imagem que aparece ao ligar o leitor, e o botão **Sortear entre todas as imagens** faz o leitor alternar entre as imagens da pasta em vez de mostrar sempre a mesma.

## Mais telas

Imagens do simulador do X4 Pro, com a interface em português. Os livros de exemplo são clássicos brasileiros em domínio público, com capas criadas para estas imagens.

<table>
  <tr>
    <td align="center"><img src="docs/images/fluidez/home-grid.png" alt="Início no tema Lyra Grade, com seis livros, barras de progresso e fitas nos livros fixados" width="200"><br><sub>Início (Lyra Grade)</sub></td>
    <td align="center"><img src="docs/images/fluidez/home-carousel.png" alt="Início no tema Lyra Carousel, com a capa de Dom Casmurro em destaque" width="200"><br><sub>Início (Lyra Carousel)</sub></td>
    <td align="center"><img src="docs/images/fluidez/reader.png" alt="Primeira página do capítulo I de Dom Casmurro" width="200"><br><sub>Leitura</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/fluidez/stats.png" alt="Estatísticas de leitura de todos os livros, por hora do dia e dia da semana" width="200"><br><sub>Estatísticas de leitura</sub></td>
    <td align="center"><img src="docs/images/fluidez/settings.png" alt="Aba Sistema das Configurações, com a versão do FluiDez Reader no rodapé" width="200"><br><sub>Configurações</sub></td>
    <td align="center"><img src="docs/images/fluidez/sleep.png" alt="Tela de repouso com o logotipo do FluiDez Reader" width="200"><br><sub>Tela de repouso</sub></td>
  </tr>
</table>

## O que o FluiDez Reader traz

### Início e biblioteca

- **Notícias, temas FluiDez e imagem de repouso própria:** veja os [destaques](#destaques).
- **Notícias em todos os temas:** o atalho aparece no *Início* quando há fontes cadastradas, inclusive na barra de ícones do tema Cover Grid.
- **Livros fixados:** fixe até seis livros no topo de *Livros recentes*. Eles ficam na ordem em que foram fixados, logo depois de *Continuar lendo*, e continuam na lista quando livros mais antigos ou concluídos saem dela.
- **Menu do livro no Início:** segure a capa de um livro para *Fixar no topo* ou *Desafixar*, *Marcar como concluído* ou *Remover dos Livros recentes*, sem sair do *Início*. Em leitores sem toque, segure *Confirmar* sobre o livro selecionado.
- **Tema Lyra Grade:** grade 3x2 com seis livros (o atual, os fixados e os recentes), cada um com barra de progresso e uma fita nos fixados.
- **Lyra Carousel:** mostra até cinco livros, dois de cada lado da capa selecionada.
- **Painel:** estatísticas com rótulos curtos e maiores ("Leitura", "Restante", "Previsão") que quebram linha em vez de serem cortados, em um layout que não invade a capa, o título nem o rodapé.

### E mais

- **Identidade própria:** símbolo e logotipo nas telas de inicialização e de repouso, no rodapé das Configurações, no nome do aparelho e no portal web. Veja a [identidade visual](docs/brand/README.md).
- **Catálogo de fontes próprio:** *Configurações > Leitor > Opções de fonte > Baixar fontes* baixa as fontes do servidor do FluiDez, com 29 famílias, incluindo Gelasio, EB Garamond, Crimson Pro, Jost e Arimo, que só o FluiDez oferece. Fontes próprias também podem ser copiadas para o cartão SD ([SD card fonts](docs/sd-card-fonts.md), em inglês).
- **Portal web em português:** todas as páginas do `http://fluidez.local/` seguem o idioma do navegador, com um seletor Português/English no rodapé.
- **Telas de descanso e de inicialização pela web:** a página *Telas* do portal converte qualquer imagem para as duas telas e pode sortear uma imagem diferente da pasta a cada vez.
- **Português e inglês** embutidos no firmware.
- **Atualizações por este repositório:** *Verificar atualizações* baixa e instala pelo Wi-Fi as versões publicadas aqui.
- **Plugin próprio para o Calibre** e nomes de rede próprios: o portal web atende em `http://fluidez.local/` e o hotspot do leitor se chama `FluiDez-Reader` (veja [Calibre](#calibre)).

As novidades de cada versão, em português, estão em [NOVIDADES](NOVIDADES.md) e na [página de versões](https://github.com/micheljatuba/FluiDez-Reader/releases). O histórico técnico completo, em inglês, está no [CHANGELOG](CHANGELOG.md).

## Recursos herdados

Do CrossInk e do CrossPoint Reader, o FluiDez Reader herda, entre outros:

- leitura de EPUB (com hifenização, tabelas, imagens e modos de renderização), TXT e XTC;
- fontes de leitura embutidas (Lexend Deca e Bitter) e fontes extras no cartão SD;
- dicionário offline, marcadores, recortes, *Leitura focada* e Guide Dots;
- estatísticas de leitura e telas de repouso personalizáveis;
- transferência de arquivos por Wi-Fi (portal web com otimizador de EPUB, WebDAV, Calibre e OPDS), *Unidade USB* e transferência Nearby;
- sincronização de progresso com o KOReader e entre dois leitores;
- atalhos, mapeamento de botões e gestos de toque configuráveis.

Os detalhes estão na [documentação](docs/index.md) (em inglês).

## Aparelhos

| Aparelho | Arquivo do firmware | Situação |
| --- | --- | --- |
| Xteink X4 Pro | `firmware-x4-pro-v<versão>.bin` | Testado |
| Xteink X4 Classic | `firmware-x4-classic-v<versão>.bin` | Não testado |
| Xteink X3 e X4 | `firmware-x3-x4-v<versão>.bin` | Não testado |
| Seeed Studio Sticky | `firmware-sticky-v<versão>.bin` | Não testado |

## Instalação

A instalação é feita por sua conta e risco. Antes de começar, carregue a bateria e não desligue o leitor durante a gravação.

1. Baixe o arquivo do seu aparelho na [última versão](https://github.com/micheljatuba/FluiDez-Reader/releases/latest).
2. Copie o `.bin` para qualquer pasta do cartão SD.
3. No leitor, abra **Configurações > Sistema > Atualização de firmware do cartão SD**, escolha o arquivo e confirme.

Se o leitor ainda usa o firmware original do CrossInk, a primeira instalação precisa ser feita assim (ou por USB), porque o firmware original procura atualizações no repositório do CrossInk. Para gravar pelo computador, veja o [guia de instalação](docs/installation.md) (em inglês).

## Atualizações

Depois da primeira instalação, use **Configurações > Sistema > Verificar atualizações**. O leitor consulta a versão mais recente publicada neste repositório e instala o firmware do seu aparelho. As atualizações também são feitas por sua conta e risco, e o próprio leitor exibe esse aviso antes de instalar.

> [!NOTE]
> Até a versão 1.6-fluidez20, a atualização pelo Wi-Fi podia falhar no meio do download por falta de memória. Se o seu leitor usa uma dessas versões, instale a próxima pelo cartão SD, como na [instalação](#instalação). A partir dela, as atualizações seguintes chegam direto no aparelho.

## Calibre

Para enviar livros do Calibre pela rede Wi-Fi, use o plugin **FluiDez Reader** para Calibre:

1. Baixe o [`fluidez-reader-calibre-plugin.zip`](https://github.com/micheljatuba/FluiDez-Reader/releases/latest/download/fluidez-reader-calibre-plugin.zip), anexado a cada versão.
2. No Calibre, abra **Preferências > Plugins > Carregar plugin a partir de arquivo**, escolha o ZIP (sem extrair) e reinicie o Calibre.
3. No leitor, abra **Transferência de arquivos > Calibre sem fio** e, no Calibre, use **Enviar para o dispositivo**.

Mais detalhes, configurações e solução de problemas estão no [README do plugin](calibre-plugin/README.md).

## Dicas para uma boa leitura

- Mantenha as pastas com menos de 200 arquivos (o ideal é de 50 a 100). Mil livros ou mais funcionam bem se estiverem divididos em pastas, por autor, série ou gênero.
- Evite deixar todos os livros na raiz do cartão: o navegador de arquivos precisa ler e ordenar a pasta inteira antes de mostrá-la.
- EPUBs com foco em texto funcionam melhor. Arquivos com muitas imagens grandes, livros escaneados, quadrinhos e coletâneas enormes podem ficar lentos ou falhar por falta de memória.
- Como referência, EPUBs com menos de 20 MB funcionam melhor; acima de 50 MB, a chance de lentidão aumenta.
- Se um EPUB estiver lento, envie-o pelo otimizador de EPUB do portal web (em *Transferência de arquivos*).
- Use um cartão SD confiável e deixe espaço livre: configurações, progresso, cache e estatísticas ficam no cartão.

## Contribuições

O código é público, mas o desenvolvimento é fechado: no momento, o FluiDez Reader não aceita issues, pull requests nem outras contribuições externas.

## Créditos

O FluiDez Reader existe graças a:

- [CrossInk](https://github.com/uxjulia/crossink), de Julia Nguyen, a base direta deste projeto;
- [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader), de Dave Allie e colaboradores, o projeto original;
- [plugins do CrossPoint Reader para o Calibre](https://github.com/crosspoint-reader/calibre-plugins), a base do plugin FluiDez Reader para Calibre;
- [CrossInk Simulator](https://github.com/uxjulia/crossink-simulator), de Julia Nguyen (MIT), a base do simulador de desktop na pasta `simulator/`;
- as fontes do catálogo, cada uma com sua licença (SIL Open Font License na maioria) ao lado dos arquivos em `lib/EpdFont/builtinFonts/source/`.

O histórico do CrossInk faz parte deste repositório desde a sincronização de outubro de 2026. Desde novembro de 2026 o FluiDez Reader segue de forma independente: o CrossInk e o CrossPoint servem de referência, e cada correção trazida de lá é adaptada e creditada no [CHANGELOG](CHANGELOG.md), com o commit de origem.

## Licença

[MIT](LICENSE). O aviso de copyright original foi mantido. Como prevê a licença, o software é fornecido "no estado em que se encontra", sem garantias de qualquer tipo.
