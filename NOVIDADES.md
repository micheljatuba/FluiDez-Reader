# Novidades

O que muda para quem usa o FluiDez Reader em cada versão, da mais recente para a mais antiga. A seção de cada versão abre a página dela em [Releases](https://github.com/micheljatuba/FluiDez-Reader/releases). O histórico técnico completo, em inglês, está no [CHANGELOG](CHANGELOG.md).

## [Próxima versão]

## [v28] - 2026-12-28

- **Virar a página mais rápido (X4 Pro e X4 Classic):** a tela destes leitores sabe desenhar uma página de texto de uma vez só, mas o firmware ainda a desenhava duas vezes, primeiro em preto e depois em cinza. Agora é uma vez. Pelos nossos cálculos, virar a página cai de cerca de 0,6 para 0,4 segundo, e a limpeza periódica durante a leitura, de 1,8 para 0,7 segundo. Páginas com imagens continuam como eram, para manter os tons de cinza.
- **Tela mais rápida:** no Início, cada toque fazia a tela atualizar duas vezes, uma para marcar o item e outra para abri-lo. Agora o toque abre direto. Abrir um livro também ficou mais rápido: o aviso "Carregando" aparecia sempre, mesmo com a página já pronta, e agora só aparece quando o livro demora. Na primeira abertura, o aviso "Indexando" era desenhado duas vezes, e agora é uma.
- **Menos imagens sobrepostas:** os menus nunca faziam a limpeza da tela que os livros fazem, e as sombras das páginas e dos menus se acumulavam. Agora a tela é limpa ao sair de um livro, com uma piscada, e os menus são limpos de tempos em tempos, conforme a opção **Freq. atualiz.**
- **Capa com defeito não trava o Início:** quando a miniatura de uma capa não podia ser criada, o leitor tentava de novo a cada visita ao Início, com o aviso "Carregando". Agora tenta uma vez só.
- **Notícias em segundo plano (X4 Pro e X4 Classic):** atualizar as notícias não prende mais o leitor. Continue lendo enquanto ele baixa as matérias; a linha **Notícias** do Início mostra o andamento e avisa quando a edição está pronta. Dá para cancelar em **Notícias > Cancelar a atualização**.
- **Notícias nos demais leitores:** a tela de atualização agora aceita **Voltar** para cancelar e não para mais a cada matéria para redesenhar o progresso. Uma fonte fora do ar atrasa no máximo 20 segundos por tentativa, em vez de um minuto.
- **Gravação mais segura:** se a energia acabar enquanto o leitor salva as configurações, ele recupera a cópia anterior em vez de perdê-las.
- **Versão mais simples:** a versão agora é só o número: **FluiDez Reader 28**. A atualização pelo aparelho continua funcionando a partir das versões antigas.
- **Correção para aparelhos com botões:** com fontes de Notícias cadastradas, os botões não chegavam ao último item do Início, **Configurações**. Agora chegam a todos.
- **Limpeza:** o código dos temas antigos, que já não apareciam no menu, saiu do firmware, que ficou menor. A opção de trocar **Biblioteca** e **Explorar arquivos** no Início, que só servia a esses temas, saiu junto. Os temas **Estante**, **Cartões** e **Fluxo** e as telas de repouso continuam iguais.

## [v1.6-fluidez27] - 2026-12-28

- **Correção no Fluxo:** com um título longo no livro atual, a lista **A seguir** escondia livros que os botões ainda selecionavam, e **Confirmar** podia abrir um livro que não estava na tela. Agora todos aparecem; se faltar espaço, o título longo termina em reticências.
- **Correção nos temas antigos:** na versão 26, quem usava um tema antigo ia sempre para **Estante**. Agora cada um passa para o mais parecido, como prometido. Se a 26 já trocou o seu tema, escolha outro em **Tema da interface**.
- **Cartões:** com título de três linhas, o autor não fica mais colado na barra de progresso.

## [v1.6-fluidez26] - 2026-12-22

- **Só os temas FluiDez:** o menu **Tema da interface** agora tem apenas **Estante**, **Cartões** e **Fluxo**. Quem usava um tema antigo passa sozinho para o mais parecido: Lyra Extended, Lyra Carousel, Lyra Grade e Cover Grid viram **Cartões**, Clássico vira **Fluxo** e os demais viram **Estante**.
- **Saudação e data no Início:** os três temas mostram "Bom dia", "Boa tarde" ou "Boa noite" e o dia de hoje no topo, depois que o relógio do leitor é acertado.
- **Esta semana:** uma faixa com os sete dias mostra em quais você leu e marca o dia de hoje (com **Registrar estatísticas de leitura** ligado).
- **Notícias em destaque:** com fontes cadastradas, o Início mostra se a edição de hoje está pronta ou a data da última. Um toque abre a edição de hoje ou pergunta se você quer abrir a última ou atualizar.

## [v1.6-fluidez25] - 2026-12-01

- **Notícias, navegação nova:** cada matéria virou um capítulo do livro. Logo abaixo do título e no fim do texto há **« Outras matérias** e **Próxima matéria »**, e virar a página no fim de uma matéria já abre a próxima. Em qualquer página, o botão **Voltar** sobe para o índice da fonte e a aba de capítulos do menu do leitor mostra a edição inteira. O rodapé mostra o título da matéria que você está lendo.
- **Correção:** os links de Notícias não ficam mais na primeira linha da página, onde o toque era usado para mostrar ou esconder a barra de status.

## [v1.6-fluidez24] - 2026-11-30

- **Notícias sem baixar à toa:** ao tocar em **Notícias**, se já existe uma edição, o leitor pergunta se você quer abri-la (sem Wi-Fi) ou atualizar agora.
- **Um livro de notícias por dia:** atualizar várias vezes no mesmo dia refaz a edição do dia, com todas as matérias de hoje, em vez de criar um livro novo a cada vez. Na estante fica só a edição mais recente; as dos dias anteriores continuam na pasta **Notícias**.

## [v1.6-fluidez23] - 2026-11-30

- **Voltar nas Notícias:** cada matéria começa com o link **« Voltar às matérias**, e o botão **Voltar** do aparelho agora sobe um nível de cada vez: da matéria para o índice da fonte, do índice para a capa e só então para a tela Início. Antes, quem chegava à matéria virando páginas ou reabrindo a edição saía direto para o Início.

## [v1.6-fluidez22] - 2026-11-30

- **Notícias navegáveis:** na capa da edição, toque no nome de uma fonte para ver a lista de títulos dela e toque num título para abrir a matéria. No fim de cada matéria há links para as outras matérias da fonte e para a capa, e o botão **Voltar** retorna ao índice. Não é mais preciso sair para a tela inicial para escolher outra matéria.
- **Portal:** a página **Notícias** volta a mostrar as fontes e as opções salvas no aparelho.
- **Notícias, mais sugestões:** a página **Notícias** do portal agora sugere mais de 40 fontes, agrupadas em notícias gerais, tecnologia, inteligência artificial (OpenAI, Google DeepMind, Hugging Face, MIT Technology Review, The Verge e outras), segurança (Krebs on Security, BleepingComputer, The Hacker News, SecurityWeek, Schneier, CISO Advisor e outras) e Azure (Azure Blog, Azure Updates, blogs de arquitetura e infraestrutura, Foundry e outros). Todas foram testadas com o leitor, e as que só trazem prévia no feed já vêm com **Texto completo do site** ligado.

## [v1.6-fluidez21] - 2026-11-30

- **Notícias:** o FluiDez monta um jornal do dia com os sites que você escolher. Na nova página **Notícias** do portal web, adicione os feeds (RSS ou Atom) ou escolha entre as sugestões, como g1, Folha, BBC News Brasil, Agência Brasil, Nexo, Tecnoblog e Público. Ao tocar em **Notícias** na tela inicial, o leitor se conecta ao Wi-Fi, baixa as matérias e abre um livro com a edição de hoje:
  - só texto, sem imagens nem propagandas, com um resumo de vários parágrafos de cada matéria (o tamanho é ajustável no portal);
  - assuntos de interesse filtram as matérias, para todas as fontes ou para cada uma;
  - as edições ficam na pasta **Notícias**, e as mais antigas são apagadas sozinhas (7 por padrão);
  - **texto completo do site:** para fontes cujo feed traz só uma prévia (como BBC e Folha), ligue essa opção na fonte e o leitor abre a página de cada matéria para pegar o texto inteiro, sem menus, propagandas, legendas nem "leia também";
  - **só matérias novas:** cada edição traz apenas o que ainda não apareceu nas anteriores; se não houver nada novo, o leitor avisa e abre a última edição;
  - Notícias também aparece na tela inicial com grade de capas.
- **Atualização pelo aparelho:** a atualização pelo Wi-Fi não falha mais no meio do download do firmware por falta de memória. Esta versão ainda precisa ser instalada uma vez pelo cartão SD (**Configurações > Sistema > Atualização de firmware do cartão SD**); as seguintes já chegam direto no aparelho.

## [v1.6-fluidez20] - 2026-11-18

- **Tela mais nova por baixo:** o FluiDez passa a usar a versão mais recente do SDK dos leitores. Ela traz a suavização de texto em uma única passada, correções nos controladores de tela e de toque, o cartão SD do X4 Pro na velocidade certa e o USB respondendo sem pausas.
- **Sem travar depois da sincronização:** o X4 Pro não reinicia mais com erro depois de sincronizar o progresso com o KOReader.
- **Envio por USB:** arquivos grandes enviados pelo cabo USB não pausam mais nem falham na conferência final.
- **Downloads do catálogo OPDS:** livros baixados de servidores que mandam blocos grandes não falham mais por falta de memória.
- **Leitura:**
  - espaços especiais, como o espaço fino em volta de aspas, não aparecem mais como caixinhas;
  - títulos de capítulo agrupados voltam a ter o espaçamento e o alinhamento da editora;
  - o espaçamento entre capítulos foi corrigido;
  - capas de EPUB em JPEG progressivo não saem mais inclinadas.
- **Toques e atalhos:**
  - a barra de status fica mais fácil de tocar;
  - deslizar para voltar funciona no explorador de arquivos;
  - o botão de energia vira as páginas do dicionário quando está configurado para isso.
- **Biblioteca:** marcar um livro como lido não apaga mais o título salvo.
- **Ao atualizar:** os livros abertos são reindexados uma vez.

## [v1.6-fluidez19] - 2026-11-17

- **FluiDez independente:** a partir desta versão, o FluiDez segue o próprio caminho. O CrossInk e o CrossPoint continuam como referência, e as correções que trazemos de lá são adaptadas e creditadas, como prevê a licença MIT.
- **Correções do CrossInk até 31 de outubro:**
  - o X4 Pro volta a usar toda a memória (PSRAM) depois de atualizar o firmware pelo cartão SD;
  - a porcentagem da bateria não oscila mais na barra de status;
  - os marcadores abrem com segurança mesmo com pouca memória;
  - o leitor gasta menos energia parado;
  - o Wi-Fi tenta a rede salva antes de pedir outra;
  - nomes de redes com acentos aparecem completos.
- **Leitura:**
  - palavras não se partem mais em parágrafos longos;
  - capitulares e ornamentos de capítulo ficam alinhados;
  - os espaços extras dentro de palavras hifenizadas somem;
  - a navegação pelos subcapítulos do sumário funciona;
  - os destaques de recortes ficam alinhados mesmo com pouco espaço entre linhas;
  - surge um aviso enquanto um livro grande abre;
  - a barra de status ganha a opção de porcentagem do capítulo.
- **Portal web:** nomes de arquivos com acentos chegam certos, os nomes de imagens dos EPUBs não podem mais injetar código na página e os avisos das fontes ficam visíveis.
- **Configurações em arquivo próprio:** o leitor passa a salvar em `fluidez-settings.json`. Na primeira inicialização ele copia as configurações atuais sozinho, e o arquivo antigo fica no cartão.
- **Sincronização KOReader sem servidor padrão:** quem já sincronizava continua no mesmo servidor. Para começar do zero, informe o endereço do servidor em *Configurações > Sistema > Sincronização KOReader*.
- **Ao atualizar:** os livros abertos são reindexados uma vez.

## [v1.6-fluidez18] - 2026-10-14

- **Escolher capítulo em qualquer atalho:** os atalhos dos botões, as *Ações rápidas* e os gestos de toque podem abrir direto a lista de capítulos, em livros EPUB e XTC.
- **Voltar/Início e Início/Leitor em todo lugar:** os dois atalhos aparecem juntos em todos os botões, nas *Ações rápidas*, nos deslizes com dois dedos e nos gestos de borda, também nos leitores com toque, como o X4 Pro.
- **Navegação nos menus:** em *Configurações > Controles*, escolha *Direcional* (o padrão) ou *Antiga* para voltar ao jeito anterior dos botões nas configurações e no menu do leitor.
- **Toque longo para voltar ao Início:** segurar o botão no livro para voltar ao *Início* não abre mais, sem querer, o menu de ações do livro na tela inicial.
- **Portal web:** o tema *Cover Grid* não aparece mais nas configurações web dos leitores sem PSRAM, igual ao menu do aparelho.

## [v1.6-fluidez17] - 2026-10-14

- **Espaçamento de caracteres:** novo ajuste nas configurações de leitura e no menu de fontes do livro, de -5 a +5, para aproximar ou afastar as letras, com prévia ao vivo. O espaçamento de palavras também passa a ir de -4 a +4, podendo deixar as palavras mais juntas que o normal.
- **Imagens em tons de cinza:** um ajuste em *Configurações* e nas opções de cada livro liga ou desliga os tons de cinza nas imagens dos EPUBs, sem mexer na suavização do texto.
- **Imagens no modo noturno:** com a tela invertida, as imagens dos livros mantêm os tons em vez de virarem uma silhueta escura.
- **Livros concluídos à vista:** o explorador de arquivos e a *Biblioteca* mostram um ícone nos livros que você já terminou.
- **Capítulo no menu do leitor:** o menu e o painel de luz mostram o título do capítulo atual abaixo do título do livro.
- **Estilo da editora nos EPUBs:** letras capitulares, blocos com borda ou fundo, espaços preservados e tamanhos de letra diferentes na mesma linha aparecem mais perto do livro original.
- **Ao atualizar:** os livros já abertos são reindexados uma vez, porque o novo espaçamento faz parte do layout salvo.

## [v1.6-fluidez16] - 2026-10-13

- **Correções do CrossInk até 8 de outubro:** o FluiDez trouxe as correções de estabilidade e desempenho do CrossInk da última semana, sem os recursos novos.
- **Mais estável:**
  - virar a página depois de terminar um livro não trava mais o leitor;
  - telas que às vezes congelavam ao abrir agora abrem normalmente, como os avisos de configuração com observação, o catálogo OPDS e o envio pelo Calibre;
  - cancelar um download no catálogo OPDS não derruba mais o aparelho;
  - downloads grandes por HTTPS precisam de menos memória.
- **Mais rápido:**
  - a tela *Início* aparece mais depressa ao acordar, ao fechar um livro ou ao sair de um menu;
  - a indexação de capítulos e o dicionário respondem antes;
  - livros com milhares de capítulos abrem mais rápido;
  - imagens grandes de tela de descanso e de inicialização carregam mais depressa.
- **Aviso ao dormir no X4 Pro:** a mensagem "Entrando em repouso" volta a aparecer quando o leitor entra em repouso.
- **Arquivos protegidos:** um envio que falha por erro no cartão SD não deixa mais um arquivo pela metade, e substituir um arquivo pelo WebDAV preserva o anterior se algo der errado. Downloads pelo WebDAV também chegam completos.
- **Leitura:**
  - os ornamentos de separação de seção somem quando a editora os esconde;
  - parágrafos longos mantêm o espaçamento original;
  - imagens de EPUB voltam a aparecer mesmo com pouca memória;
  - livros de séries EPUB3 mostram a série certa na *Biblioteca*.
- **Estatísticas e relógio:**
  - editar as estatísticas pelo painel de luz não conta mais o tempo de leitura em dobro;
  - desligar as estatísticas de um livro mantém o tempo já lido;
  - a hora e a data na barra de status não somem quando o relógio do aparelho demora a responder.

## [v1.6-fluidez15] - 2026-10-08

- **Catálogo de fontes do FluiDez:** *Configurações > Leitor > Opções de fonte > Baixar fontes* agora baixa as fontes do servidor do próprio FluiDez, com 29 famílias. Entre elas estão Gelasio, EB Garamond, Crimson Pro, Jost e Arimo, que antes só dava para gerar no computador.
- **Portal web em português:** o `http://fluidez.local` agora fala português em todas as páginas: menu, arquivos, configurações, fontes e telas. Ele segue o idioma do navegador, e o link no rodapé troca entre português e inglês.
- **Tela de inicialização pela web:** a página *Tela de descanso* virou *Telas*, com uma aba para a imagem que aparece ao ligar o leitor. É o mesmo editor: escolha a imagem, ajuste e salve.
- **Sorteio de imagens:** nas duas abas, *Sortear entre todas as imagens* faz o leitor mostrar uma imagem diferente da pasta a cada vez, em vez de sempre a mesma.
- **Bastidores:** o código interno passou a usar nomes do FluiDez. Nada muda no aparelho: configurações, livros, progresso e estatísticas continuam onde estavam.

## [v1.6-fluidez14] - 2026-10-06

- **Temas FluiDez:** três telas *Início* com a identidade do FluiDez, em *Configurações > Tela > Tema da interface*. *FluiDez Estante*, o novo padrão, mostra a capa do livro atual com o progresso num anel e uma estante com as lombadas dos livros recentes. *FluiDez Cartões* reúne o livro atual, o tempo de leitura, os dias seguidos e os livros concluídos em cartões, com as capas recentes. *FluiDez Fluxo* é só texto e não lê nenhuma capa do cartão, por isso abre mais rápido. Nos três, o menu é uma barra de ícones no rodapé, com o nome do item selecionado logo acima. Quem já usa outro tema continua com ele depois de atualizar.
- **Sua imagem na tela de repouso:** abra `http://fluidez.local/sleep` com a transferência de arquivos ativa, escolha uma foto ou desenho, ajuste o enquadramento, o zoom, o brilho e o contraste vendo como fica em 4 tons de cinza e toque em *Salvar e usar no aparelho*. A imagem vai para a pasta `sleep`, fica fixada e o modo da tela de repouso muda para *Personalizado*. Na mesma página dá para trocar ou apagar as imagens salvas.
- **Fotos JPG e PNG na tela de repouso:** no modo *Personalizado*, fotos copiadas direto para a pasta `sleep` do cartão também aparecem. O leitor converte cada foto uma vez, na primeira vez que a usa, e das próximas vezes ela abre tão rápido quanto um BMP.
- **Base atualizada com o CrossInk:** o FluiDez agora acompanha o CrossInk de 1º de outubro (depois da versão 1.6.1). Entre as novidades estão a tela *Biblioteca* no lugar de *Livros recentes* (com *Fixar no topo* e os livros fixados primeiro em *Abertos recentemente*), o menu do leitor em cinco abas, barras de status separadas no topo e no rodapé da leitura, ações diferentes para toque curto e longo em cada botão lateral, estatísticas de leitura que podem ser ligadas ou desligadas no aparelho todo ou por livro, gestos nas bordas em leitores com toque, fontes TTF no X4 Pro e leitura mais rápida do cartão SD.
- **Datas em português:** os meses aparecem traduzidos no cabeçalho e nos grupos de data da *Biblioteca*.

## [v1.6-fluidez13] - 2026-10-01

- **Status do Calibre:** a seção *Status* da tela *Calibre sem fio* não fica mais em branco. Ela mostra "Aguardando o Calibre..." até o Calibre encontrar o leitor e depois "Conectado ao Calibre", com o IP do computador. Durante um envio aparecem o livro que está chegando e o progresso; em seguida, o livro recebido ou a falha no envio e quantos livros chegaram.
- **Plugin do Calibre 1.1.0:** ao sair da tela *Calibre sem fio*, o Calibre mostra o leitor como desconectado em cerca de 15 segundos e conecta de novo sozinho quando a tela é reaberta. Instale o plugin desta versão junto com o firmware.
- **Capítulo que não abre:** se um capítulo de um livro EPUB não carregar por um erro inesperado, o leitor mostra "Falha ao indexar - livro inválido" em vez de deixar a tela como estava.
- **Troca de página com suavização de texto:** se você virar a página enquanto o texto ainda aparece em negrito, antes de clarear, o leitor passa direto para a próxima página, sem terminar a suavização da página que você está deixando. A página em que você parar recebe a suavização normalmente.
- **Texto desenhado com menos processamento:** as letras dos livros e dos menus são desenhadas com menos trabalho do processador.

## [v1.6-fluidez12] - 2026-09-30

- **Autenticação KOReader mais estável:** se o servidor ou um proxy responder com uma página grande no lugar dos dados de login, o leitor avisa que o servidor de sincronização respondeu com dados inválidos e não trava por falta de memória.
- **Mais memória ao sair de um livro:** ao sair de um livro EPUB ou TXT, o leitor libera a memória temporária das fontes para as outras telas, como as capas do *Início*.
- **Relatório de falha mais completo:** o arquivo `crash_report.txt` identifica a compilação exata do firmware e, no X4 Pro, no X4 Classic e no Sticky, traz os dados dos dois núcleos do processador e o nome da tarefa que estava rodando. Isso ajuda a encontrar a causa de um travamento.
- **Identificação na internet:** ao baixar fontes, abrir catálogos OPDS e verificar atualizações, o leitor se identifica para os servidores como FluiDez Reader.
- **Guias em português:** o [guia de instalação](https://github.com/micheljatuba/FluiDez-Reader/blob/main/docs/installation.md) e o [guia do usuário](https://github.com/micheljatuba/FluiDez-Reader/blob/main/docs/user-guide.md) estão em português, com os mesmos nomes de menu do leitor.

## [v1.6-fluidez11] - 2026-09-30

- **Plugin FluiDez Reader para o Calibre:** envie livros do Calibre para o leitor pelo Wi-Fi. O plugin encontra o leitor automaticamente na rede e vem anexado às versões como `fluidez-reader-calibre-plugin.zip`. [Como instalar](https://github.com/micheljatuba/FluiDez-Reader/blob/main/calibre-plugin/README.md).
- **Nomes na rede:** o portal do leitor fica em `http://fluidez.local/`. Em *Criar hotspot*, a rede se chama `FluiDez-Reader`, e no roteador o leitor aparece como `FluiDez-Reader-` seguido do código do aparelho.
- A tela *Calibre sem fio* indica o plugin FluiDez Reader.

## [v1.6-fluidez10] - 2026-09-30

- **Interface toda em português:** os 132 textos que ainda apareciam em inglês foram traduzidos, entre eles os da transferência por proximidade, do dicionário, dos toques e gestos, da luz frontal, da conta e da sincronização do KOReader e das configurações de data.
- **Meses em português** na data do cabeçalho, nas estatísticas de leitura e no tema Painel, por exemplo "30 set 2026".
- **Datas das estatísticas na ordem do formato escolhido:** para ver "29 set" em vez de "set 29", escolha "31 dez 2026" em *Configurações > Sistema > Formato da data*.

## [v1.6-fluidez9] - 2026-09-29

Primeira versão publicada do FluiDez Reader, baseada no CrossInk depois da v1.5.1.

- **Identidade própria:** símbolo e logotipo nas telas de inicialização e de repouso, no rodapé das Configurações, no nome do aparelho e no portal web.
- **Atualizações por este repositório:** *Verificar atualizações* instala as versões publicadas aqui. Antes de instalar, a tela avisa que a atualização é por sua conta e risco. O firmware inclui português e inglês.
- **Livros fixados:** fixe até seis livros no topo de *Livros recentes*.
- **Menu do livro no Início:** segure a capa de um livro para *Fixar no topo* ou *Desafixar*, *Marcar como concluído* ou *Remover dos Livros recentes*.
- **Tema Lyra Grade:** seis livros no *Início*, com barra de progresso e uma fita nos fixados. O Lyra Carousel passa a mostrar até cinco livros.
- **Painel:** rótulos das estatísticas mais curtos e maiores, que não invadem a capa, o título nem o rodapé.
- **Cinco famílias de fontes extras** para o cartão SD: Gelasio, EB Garamond, Crimson Pro, Jost e Arimo.
- **Bateria e resposta:** mais telas respeitam o *Tempo para repousar*, as telas de espera não deixam a CPU em velocidade máxima e o toque responde mais rápido depois que a tela fica parada.
- **Confiabilidade:** as estatísticas de cada livro sobrevivem a uma falha do cartão SD durante a gravação, o gerenciador de arquivos web aceita pastas com `%` no nome e renomear pelos metadados do EPUB escolhe o autor, e não o tradutor.
- **Correções:** *Verificar atualizações* e a *Autenticação KOReader* não travam ao conectar ao Wi-Fi no X4 Pro, no X4 Classic e no Sticky, e a tela de atualização concluída mostra por inteiro a instrução para ligar o leitor de novo.
