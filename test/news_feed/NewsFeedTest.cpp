#include <gtest/gtest.h>

#include <cstring>
#include <string>
#include <vector>

#include "NewsArticleBuilder.h"
#include "NewsEpubWriter.h"
#include "NewsFeedParser.h"
#include "NewsHistory.h"
#include "NewsPageText.h"
#include "NewsText.h"

using news::NewsFeedParser;
using news::NewsItem;

namespace {

std::vector<NewsItem> parseAll(const std::string& xml, size_t chunk = 7, size_t stopAfter = 0) {
  std::vector<NewsItem> items;
  NewsFeedParser parser([&](NewsItem& item) {
    items.push_back(item);
    return stopAfter == 0 || items.size() < stopAfter;
  });
  for (size_t pos = 0; pos < xml.size(); pos += chunk) {
    const size_t len = std::min(chunk, xml.size() - pos);
    if (!parser.write(reinterpret_cast<const uint8_t*>(xml.data() + pos), len)) break;
  }
  parser.finish();
  return items;
}

uint32_t read32(const std::string& data, size_t offset) {
  return static_cast<uint8_t>(data[offset]) | (static_cast<uint8_t>(data[offset + 1]) << 8) |
         (static_cast<uint8_t>(data[offset + 2]) << 16) |
         (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 3])) << 24);
}

}  // namespace

TEST(NewsText, HtmlBecomesParagraphs) {
  const auto paragraphs = news::htmlToParagraphs(
      "<p>Olá &amp; bem-vindo</p><p>Segundo<br/>par&aacute;grafo &#233; &#x00E7;</p>"
      "<script>var x = '<p>';</script><style>p{}</style><div>  muitos   espaços\n aqui </div>");
  ASSERT_EQ(paragraphs.size(), 4u);
  EXPECT_EQ(paragraphs[0], "Olá & bem-vindo");
  EXPECT_EQ(paragraphs[1], "Segundo");
  EXPECT_EQ(paragraphs[2], "parágrafo é ç");
  EXPECT_EQ(paragraphs[3], "muitos espaços aqui");
}

TEST(NewsText, DropsFeedBoilerplateAndKeepsPlainText) {
  const auto paragraphs =
      news::htmlToParagraphs("Texto simples sem tags.<p>O post Exemplo apareceu primeiro em Blog.</p>");
  ASSERT_EQ(paragraphs.size(), 1u);
  EXPECT_EQ(paragraphs[0], "Texto simples sem tags.");
}

TEST(NewsText, SummaryKeepsWholeParagraphsAndEndsOnASentence) {
  std::vector<std::string> paragraphs = {std::string(500, 'a') + ".", std::string(500, 'b') + ".",
                                         "Primeira frase longa aqui. Segunda frase. " + std::string(3000, 'c')};
  const auto summary = news::summarize(paragraphs, 1200, 2000);
  ASSERT_EQ(summary.size(), 3u);
  EXPECT_EQ(summary[2], "Primeira frase longa aqui. Segunda frase.");

  const auto longOne = news::summarize({std::string(5000, 'x')}, 1000, 1500);
  ASSERT_EQ(longOne.size(), 1u);
  EXPECT_LE(longOne[0].size(), 1500u);
}

TEST(NewsText, KeywordsIgnoreCaseAndAccents) {
  const auto keywords = news::parseKeywords("Educação, TECNOLOGIA;  ");
  ASSERT_EQ(keywords.size(), 2u);
  EXPECT_EQ(keywords[0], "educacao");
  EXPECT_TRUE(news::matchesKeywords(keywords, news::foldForMatch("Nova política de EDUCAÇÃO básica")));
  EXPECT_TRUE(news::matchesKeywords(keywords, news::foldForMatch("Tecnologia móvel")));
  EXPECT_FALSE(news::matchesKeywords(keywords, news::foldForMatch("Esportes")));
  EXPECT_TRUE(news::matchesKeywords({}, "qualquer coisa"));
}

TEST(NewsText, FormatsFeedDates) {
  EXPECT_EQ(news::formatFeedDate("Sat, 29 Nov 2026 10:05:00 -0300"), "29/11/2026 10:05");
  EXPECT_EQ(news::formatFeedDate("2026-11-29T08:30:00-03:00"), "29/11/2026 08:30");
  EXPECT_EQ(news::formatFeedDate("2026-11-29"), "29/11/2026");
  EXPECT_EQ(news::formatFeedDate("not a date"), "");
  EXPECT_EQ(news::urlHost("https://www.example.com.br/noticia?id=1"), "example.com.br");
  EXPECT_EQ(news::urlHost("https://redir.example.com/redir/rss/*https://www1.jornal.com.br/a.shtml"), "jornal.com.br");
}

TEST(NewsText, PlainTextLinesBecomeParagraphsWithoutPromos) {
  // Plain-text descriptions after an image, as some portals publish them.
  const auto paragraphs = news::htmlToParagraphs(
      "<img src=\"x.jpg\" /><br /> Primeira linha da matéria.\nReprodução/Instagram Fulano\n"
      "Segunda linha.\n\xF0\x9F\x93\xB1 Veja outras notícias da região.\nVÍDEOS: últimas notícias\n");
  ASSERT_EQ(paragraphs.size(), 2u);
  EXPECT_EQ(paragraphs[0], "Primeira linha da matéria.");
  EXPECT_EQ(paragraphs[1], "Segunda linha.");
}

TEST(NewsText, DropsReadMoreLinksCaptionsAndTimestamps) {
  const auto paragraphs = news::htmlToParagraphs(
      "<figure><img src=\"a.jpg\"/><figcaption>Legenda da foto</figcaption></figure>"
      "<p>Texto da notícia. <a href=\"https://x\">Leia mais</a> (11/29/2026 - 11h33)</p>"
      "<aside><h2>Leia Mais</h2><ul><li><a href=\"https://z\">Outra matéria</a></li></ul></aside>"
      "<p>\xE2\x9C\x85 Siga o canal no WhatsApp</p>"
      "<p>Mais texto com <a href=\"https://y\">um link</a> no meio.</p>");
  ASSERT_EQ(paragraphs.size(), 2u);
  EXPECT_EQ(paragraphs[0], "Texto da notícia.");
  EXPECT_EQ(paragraphs[1], "Mais texto com um link no meio.");
}

TEST(NewsText, IgnoresATagCutOffAtTheEnd) {
  const auto paragraphs = news::htmlToParagraphs("<p>Texto completo.</p><p>Outro <a href=\"https://exem");
  ASSERT_EQ(paragraphs.size(), 2u);
  EXPECT_EQ(paragraphs[1], "Outro");
  EXPECT_EQ(news::htmlToParagraphs("1 < 2 e 3 > 2").front(), "1 < 2 e 3 > 2");
}

TEST(NewsText, SummaryNeverEndsOnAHeading) {
  const std::vector<std::string> paragraphs = {std::string(800, 'a') + ".", "Próximas etapas",
                                               "Lista com itens:", std::string(3000, 'b') + "."};
  const auto summary = news::summarize(paragraphs, 1000, 1500);
  ASSERT_EQ(summary.size(), 1u);
  EXPECT_EQ(summary[0].back(), '.');
}

TEST(NewsArticleBuilder, BuildsArticleFromRicherTextAndFiltersByTopic) {
  news::NewsItem item;
  item.title = "Chuva forte em S&#227;o Paulo";
  item.date = "Sun, 29 Nov 2026 09:15:00 -0300";
  item.author = "Redação";
  item.summary = "Resumo curto.";
  item.content = "<p>Chuva forte em São Paulo</p><p>A cidade teve chuva forte nesta manhã.</p>";
  news::ArticleOptions options;
  options.foldedKeywords = news::parseKeywords("sao paulo");
  news::NewsArticle article;
  ASSERT_TRUE(news::buildArticle(item, options, article));
  EXPECT_EQ(article.title, "Chuva forte em São Paulo");
  EXPECT_EQ(article.meta, "29/11/2026 09:15 \xC2\xB7 Redação");
  ASSERT_EQ(article.paragraphs.size(), 1u);  // The repeated headline is dropped.
  EXPECT_EQ(article.paragraphs[0], "A cidade teve chuva forte nesta manhã.");
  EXPECT_TRUE(item.content.empty());

  news::NewsItem other;
  other.title = "Futebol";
  other.summary = "<p>Resultado do jogo.</p>";
  EXPECT_FALSE(news::buildArticle(other, options, article));
}

TEST(NewsFeedParser, ReadsRssItemsWithEncodedContent) {
  const std::string xml =
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
      "<rss version=\"2.0\" xmlns:content=\"http://purl.org/rss/1.0/modules/content/\" "
      "xmlns:dc=\"http://purl.org/dc/elements/1.1/\"><channel><title>Jornal</title>"
      "<item><title>Primeira</title><link>https://a.com/1</link><pubDate>Sat, 29 Nov 2026 10:05:00 -0300</pubDate>"
      "<dc:creator>Ana</dc:creator><description>Resumo &lt;b&gt;curto&lt;/b&gt;</description>"
      "<content:encoded><![CDATA[<p>Texto <em>completo</em>.</p>]]></content:encoded></item>"
      "<item><title>Segunda</title><link>https://a.com/2</link></item>"
      "</channel></rss>";
  NewsFeedParser parser([](NewsItem&) { return true; });
  parser.write(reinterpret_cast<const uint8_t*>(xml.data()), xml.size());
  EXPECT_TRUE(parser.finish());
  EXPECT_TRUE(parser.recognized());
  EXPECT_EQ(parser.channelTitle(), "Jornal");

  const auto items = parseAll(xml);
  ASSERT_EQ(items.size(), 2u);
  EXPECT_EQ(items[0].title, "Primeira");
  EXPECT_EQ(items[0].link, "https://a.com/1");
  EXPECT_EQ(items[0].author, "Ana");
  EXPECT_EQ(items[0].summary, "Resumo <b>curto</b>");
  EXPECT_EQ(items[0].content, "<p>Texto <em>completo</em>.</p>");
  EXPECT_EQ(items[1].title, "Segunda");
}

TEST(NewsFeedParser, ReadsAtomEntriesAndStopsEarly) {
  const std::string xml =
      "<feed xmlns=\"http://www.w3.org/2005/Atom\"><title>Blog</title>"
      "<entry><title>Um</title><link rel=\"replies\" href=\"https://b.com/c\"/>"
      "<link rel=\"alternate\" href=\"https://b.com/1\"/><published>2026-11-29T08:30:00Z</published>"
      "<updated>2026-11-30T08:30:00Z</updated><author><name>Bia</name><email>b@b.com</email></author>"
      "<content type=\"xhtml\"><div xmlns=\"http://www.w3.org/1999/xhtml\"><p>A</p><p>B</p></div></content></entry>"
      "<entry><title>Dois</title><link href=\"https://b.com/2\"/></entry>"
      "<entry><title>Tres</title></entry></feed>";
  const auto items = parseAll(xml, 5, 2);
  ASSERT_EQ(items.size(), 2u);
  EXPECT_EQ(items[0].link, "https://b.com/1");
  EXPECT_EQ(items[0].date, "2026-11-29T08:30:00Z");
  EXPECT_EQ(items[0].author, "Bia");
  const auto paragraphs = news::htmlToParagraphs(items[0].content);
  ASSERT_EQ(paragraphs.size(), 2u);
  EXPECT_EQ(paragraphs[1], "B");
  EXPECT_EQ(items[1].link, "https://b.com/2");
}

TEST(NewsFeedParser, AcceptsWindows1252Feeds) {
  std::string xml =
      "<?xml version=\"1.0\" encoding=\"windows-1252\"?><rss><channel><item><title>Not\xED"
      "cia \x93ok\x94</title>"
      "</item></channel></rss>";
  const auto items = parseAll(xml, 64);
  ASSERT_EQ(items.size(), 1u);
  EXPECT_EQ(items[0].title, "Notícia \xE2\x80\x9Cok\xE2\x80\x9D");
}

TEST(NewsFeedParser, RejectsNonFeedDocuments) {
  const std::string html = "<html><body><p>not a feed</p></body></html>";
  NewsFeedParser parser([](NewsItem&) { return true; });
  parser.write(reinterpret_cast<const uint8_t*>(html.data()), html.size());
  parser.finish();
  EXPECT_FALSE(parser.recognized());
  EXPECT_EQ(parser.itemCount(), 0u);
}

TEST(NewsEpub, StoredZipLayoutIsValid) {
  EXPECT_EQ(news::StoredZipWriter::crc32("123456789"), 0xCBF43926u);
  std::string out;
  news::StoredZipWriter zip([&](const uint8_t* data, size_t len) {
    out.append(reinterpret_cast<const char*>(data), len);
    return true;
  });
  news::NewsEpubBuilder builder(
      zip, {"Not\xC3\xADcias de 29/11/2026", "fluidez-news-20261129", "pt-BR", "29/11/2026", "2026-11-29T10:00:00Z",
            "Fontes", "Indispon\xC3\xADveis", "Outras", "Pr\xC3\xB3xima", "Capa"});
  ASSERT_TRUE(builder.begin());
  news::NewsSection section{"Jornal & Cia",
                            {{"T\xC3\xADtulo <1>", "29/11/2026", "a.com", {"Par\xC3\xA1grafo um.", "Dois."}},
                             {"Segunda", "", "", {"Texto."}}}};
  ASSERT_TRUE(builder.addSection(section));
  ASSERT_TRUE(builder.addSection(news::NewsSection{"Vazio", {}}));
  ASSERT_TRUE(builder.finish());
  EXPECT_EQ(builder.articleCount(), 2u);

  // mimetype first, stored, at offset 0.
  EXPECT_EQ(read32(out, 0), 0x04034B50u);
  EXPECT_EQ(out.compare(30, 8, "mimetype"), 0);
  EXPECT_EQ(out.compare(38, 20, "application/epub+zip"), 0);
  // End of central directory lists 9 entries: mimetype, container, the source
  // index, two stories, front, nav, ncx, opf.
  const size_t eocd = out.size() - 22;
  EXPECT_EQ(read32(out, eocd), 0x06054B50u);
  EXPECT_EQ(static_cast<uint8_t>(out[eocd + 10]), 9);

  // Front page -> source index -> stories, each story its own spine item.
  EXPECT_NE(out.find("<li><a href=\"s01.xhtml\">Jornal &amp; Cia</a> (2)</li>"), std::string::npos);
  EXPECT_NE(out.find("<ul class=\"index\">\n<li><a href=\"s01-01.xhtml\">T\xC3\xADtulo &lt;1&gt;</a></li>\n"
                     "<li><a href=\"s01-02.xhtml\">Segunda</a></li>"),
            std::string::npos);
  EXPECT_NE(out.find("<p class=\"nav\"><a href=\"front.xhtml\">Capa</a></p>"), std::string::npos);
  EXPECT_NE(out.find("<itemref idref=\"s1\"/>\n<itemref idref=\"s1a1\"/>\n<itemref idref=\"s1a2\"/>"),
            std::string::npos);
  EXPECT_NE(out.find("<content src=\"s01-02.xhtml\"/>"), std::string::npos);

  // The story starts with its headline (the first line belongs to the status
  // bar), then links back to the index and on to the next story; the last
  // story of a source has no next link.
  const std::string firstStory = news::NewsEpubBuilder::storyXhtml(
      section, 0, 0, {"", "", "pt-BR", "", "", "", "", "Outras", "Pr\xC3\xB3xima", "Capa"});
  const std::string nav =
      "<p class=\"nav\"><a href=\"s01.xhtml\">Outras</a> \xC2\xB7 <a href=\"s01-02.xhtml\">Pr\xC3\xB3xima</a></p>\n";
  EXPECT_NE(firstStory.find("<body>\n<p class=\"headline\"><b>T\xC3\xADtulo &lt;1&gt;</b></p>\n<p class=\"meta\">"),
            std::string::npos);
  const size_t top = firstStory.find(nav);
  ASSERT_NE(top, std::string::npos);
  EXPECT_NE(firstStory.find(nav, top + nav.size()), std::string::npos);
  const std::string lastStory = news::NewsEpubBuilder::storyXhtml(
      section, 0, 1, {"", "", "pt-BR", "", "", "", "", "Outras", "Pr\xC3\xB3xima", "Capa"});
  EXPECT_NE(lastStory.find("<p class=\"nav\"><a href=\"s01.xhtml\">Outras</a></p>"), std::string::npos);
  EXPECT_EQ(lastStory.find("Pr\xC3\xB3xima"), std::string::npos);
  EXPECT_EQ(out.find("s02"), std::string::npos);
}

namespace {

std::vector<std::string> extractPage(const std::string& html, size_t wanted = 2400, size_t chunk = 13,
                                     size_t* bytesSeen = nullptr) {
  news::ArticlePageExtractor extractor(wanted);
  for (size_t pos = 0; pos < html.size(); pos += chunk) {
    const size_t n = std::min(chunk, html.size() - pos);
    if (!extractor.write(reinterpret_cast<const uint8_t*>(html.data() + pos), n)) break;
  }
  if (bytesSeen) *bytesSeen = extractor.bytesSeen();
  return extractor.takeParagraphs();
}

const std::string kStoryP1 =
    "O governo anunciou nesta segunda-feira um novo pacote de medidas para a economia do país.";
const std::string kStoryP2 =
    "Segundo o ministro, as mudanças passam a valer no início do próximo ano e atingem milhões de pessoas.";
const std::string kStoryP3 =
    "Economistas ouvidos pela reportagem avaliam que o efeito sobre a inflação deve ser pequeno no curto prazo.";
const std::string kStoryP4 =
    "A oposição criticou a proposta e prometeu apresentar emendas durante a votação no Congresso Nacional.";
const std::string kStoryP5 =
    "O texto ainda precisa ser aprovado pelas duas casas antes de seguir para a sanção do presidente.";

std::string storyBody() {
  return "<p>" + kStoryP1 + "</p><p>" + kStoryP2 + "</p><p>" + kStoryP3 + "</p><p>" + kStoryP4 + "</p><p>" + kStoryP5 +
         "</p>";
}

}  // namespace

TEST(NewsPage, KeepsArticleTextAndSkipsPageFurniture) {
  const std::string html =
      "<!DOCTYPE html><html><head><title>x</title><script>var a = '<p>not text</p>';</script>"
      "<style>p{color:red}</style></head><body>"
      "<nav class=\"menu\"><p>Menu principal com links para todas as editorias do site</p></nav>"
      "<!-- <p>comentario escondido que nao deve aparecer no texto</p> -->"
      "<main><article class=\"story wp-embed-responsive\"><header><h1>Titulo</h1>"
      "<p>Subtitulo da materia que fica no cabecalho e nao entra no texto</p></header>"
      "<p>Governo anuncia pacote</p>" +
      storyBody() +
      "<figure><img src=\"a.jpg\"><p>Legenda longa da foto que mostra o ministro durante o anuncio</p></figure>"
      "<p>Ministro durante o anúncio em Brasília. — Foto: Agência Brasil</p>"
      "<div class=\"related-news\"><p>Leia tambem esta outra materia muito interessante sobre economia</p></div>"
      "<blockquote class=\"twitter-tweet\"><p>Um tweet incorporado com opiniao de alguem sobre o tema</p></blockquote>"
      "<p class=\"preferred-source__text\">Adicione o site como fonte preferida no buscador da internet</p>"
      "</article></main><footer><p>Todos os direitos reservados a empresa jornalistica desde sempre</p></footer>"
      "</body></html>";
  for (const size_t chunk : {size_t{1}, size_t{7}, size_t{4096}}) {
    const auto paragraphs = extractPage(html, 2400, chunk);
    ASSERT_EQ(paragraphs.size(), 5u) << "chunk " << chunk;
    EXPECT_EQ(paragraphs[0], kStoryP1);
    EXPECT_EQ(paragraphs[4], kStoryP5);
  }
}

TEST(NewsPage, StopsOnceTheArticleEnds) {
  const std::string html = "<body><article>" + storyBody() + "</article>" + std::string(200000, ' ') +
                           "<p>Texto depois do artigo que nao deve ser lido pelo aparelho nunca</p></body>";
  size_t seen = 0;
  const auto paragraphs = extractPage(html, 2400, 1024, &seen);
  EXPECT_EQ(paragraphs.size(), 5u);
  EXPECT_LT(seen, 4096u);
}

TEST(NewsPage, FallsBackToMainOrPageAndRejectsThinPages) {
  // No <article>: paragraphs inside <main> are used; an unclosed menu box
  // before <main> does not hide it.
  const std::string withMain = "<body><div class=\"navigation\"><div><p>Menu</p></div><main>" + storyBody() +
                               "</main><p>Rodape da pagina com texto longo o bastante para contar</p></body>";
  const auto mainText = extractPage(withMain);
  ASSERT_EQ(mainText.size(), 5u);
  EXPECT_EQ(mainText[0], kStoryP1);

  // A script-rendered page has no prose at all.
  EXPECT_TRUE(extractPage("<html><body><div id=\"root\"></div><script>render()</script></body></html>").empty());
  // Too little text to be a story.
  EXPECT_TRUE(extractPage("<article><p>" + kStoryP1 + "</p></article>").empty());
}

TEST(NewsPage, DecodesEntitiesAndWindows1252Pages) {
  const std::string html = std::string("<meta charset=\"windows-1252\"><article><p>Educa\xE7\xE3o &amp; sa\xFA") +
                           "de: o \x93plano\x94 come\xE7" + "a hoje em todo o pa\xEDs, diz o governo.</p>" +
                           storyBody() + "</article>";
  const auto paragraphs = extractPage(html);
  ASSERT_FALSE(paragraphs.empty());
  EXPECT_EQ(paragraphs[0],
            "Educação & saúde: o \xE2\x80\x9Cplano\xE2\x80\x9D começa hoje em todo o país, diz o governo.");
}

TEST(NewsPage, StopsAtTheWantedLength) {
  std::string html = "<article>";
  for (int i = 0; i < 400; ++i) html += "<p>" + kStoryP2 + "</p>";
  html += "</article>";
  size_t seen = 0;
  const auto paragraphs = extractPage(html, 1200, 512, &seen);
  EXPECT_LT(seen, html.size());
  size_t chars = 0;
  for (const auto& p : paragraphs) chars += p.size();
  EXPECT_GE(chars, 1200u);
}

TEST(NewsEdition, ReadsTheDateFromTheFileName) {
  EXPECT_EQ(news::editionDay("/Notícias/Notícias 2026-11-30.epub"), 20261130u);
  EXPECT_EQ(news::editionDay("Notícias 2027-01-02.epub"), 20270102u);
  // Only the file name counts, not a folder that has a space or a date.
  EXPECT_EQ(news::editionDay("/Meus livros 2020-01-01/Notícias 2026-12-28.epub"), 20261228u);
  EXPECT_EQ(news::editionDay("/Meus livros 2020-01-01/Noticias.epub"), 0u);
}

TEST(NewsEdition, RejectsNamesWithoutAValidDate) {
  EXPECT_EQ(news::editionDay(""), 0u);
  EXPECT_EQ(news::editionDay("/Notícias/Notícias.epub"), 0u);
  EXPECT_EQ(news::editionDay("/Notícias/Notícias hoje.epub"), 0u);
  EXPECT_EQ(news::editionDay("/Notícias/Notícias 2026-11.epub"), 0u);
  EXPECT_EQ(news::editionDay("/Notícias/Notícias 2026-13-01.epub"), 0u);
  EXPECT_EQ(news::editionDay("/Notícias/Notícias 2026-00-10.epub"), 0u);
  EXPECT_EQ(news::editionDay("/Notícias/Notícias 2026-12-32.epub"), 0u);
}

TEST(NewsHistory, KeepsTodayApartFromEarlierDays) {
  news::StoryHistory history;
  history.startDay(20261130);
  history.addToday({1, 2, 3, 2});
  EXPECT_EQ(history.size(), 3u);
  // Same day: today's stories are not "seen before", so a rebuilt edition keeps them.
  EXPECT_FALSE(history.seenBefore(1));

  news::StoryHistory loaded;
  loaded.load(history.serialize());
  EXPECT_EQ(loaded.day(), 20261130u);
  EXPECT_FALSE(loaded.seenBefore(2));
  loaded.startDay(20261130);
  EXPECT_FALSE(loaded.seenBefore(2));

  // Next day: yesterday's stories are left out.
  loaded.startDay(20261201);
  EXPECT_TRUE(loaded.seenBefore(1));
  EXPECT_TRUE(loaded.seenBefore(3));
  EXPECT_FALSE(loaded.seenBefore(4));
  loaded.addToday({4});
  EXPECT_FALSE(loaded.seenBefore(4));
}

TEST(NewsHistory, DropsOldestEntriesAndRejectsDamagedData) {
  news::StoryHistory history;
  history.startDay(1);
  history.addToday({1, 2});
  history.startDay(2);
  std::vector<uint32_t> many;
  for (uint32_t i = 100; i < 100 + news::StoryHistory::MAX_ENTRIES; ++i) many.push_back(i);
  history.addToday(many);
  EXPECT_EQ(history.size(), news::StoryHistory::MAX_ENTRIES);
  history.startDay(3);
  EXPECT_FALSE(history.seenBefore(1));
  EXPECT_TRUE(history.seenBefore(100));

  // Version 1 files (one list, no day) load as earlier days.
  news::StoryHistory v1;
  v1.load(std::string("NWH1\x02\x00\x07\x00\x00\x00\x09\x00\x00\x00", 14));
  v1.startDay(20261130);
  EXPECT_TRUE(v1.seenBefore(7));
  EXPECT_TRUE(v1.seenBefore(9));

  news::StoryHistory damaged;
  damaged.load("NWH2\x05");
  EXPECT_EQ(damaged.size(), 0u);
  damaged.load(std::string("XXXX\x01\x00\x01\x02\x03\x04", 10));
  EXPECT_EQ(damaged.size(), 0u);
}
