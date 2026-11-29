#include <gtest/gtest.h>

#include <cstring>
#include <string>
#include <vector>

#include "NewsArticleBuilder.h"
#include "NewsEpubWriter.h"
#include "NewsFeedParser.h"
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
  news::NewsEpubBuilder builder(zip, {"Notícias de 29/11/2026", "fluidez-news-20261129", "pt-BR", "29/11/2026",
                                      "2026-11-29T10:00:00Z", "Fontes"});
  ASSERT_TRUE(builder.begin());
  news::NewsSection section{"Jornal & Cia", {{"Título <1>", "29/11/2026", "a.com", {"Parágrafo um.", "Dois."}}}};
  ASSERT_TRUE(builder.addSection(section));
  ASSERT_TRUE(builder.addSection(news::NewsSection{"Vazio", {}}));
  ASSERT_TRUE(builder.finish());
  EXPECT_EQ(builder.articleCount(), 1u);

  // mimetype first, stored, at offset 0.
  EXPECT_EQ(read32(out, 0), 0x04034B50u);
  EXPECT_EQ(out.compare(30, 8, "mimetype"), 0);
  EXPECT_EQ(out.compare(38, 20, "application/epub+zip"), 0);
  // End of central directory lists the 7 entries (mimetype, container, one chapter,
  // front, nav, ncx, opf).
  const size_t eocd = out.size() - 22;
  EXPECT_EQ(read32(out, eocd), 0x06054B50u);
  EXPECT_EQ(static_cast<uint8_t>(out[eocd + 10]), 7);
  EXPECT_NE(out.find("Jornal &amp; Cia"), std::string::npos);
  EXPECT_NE(out.find("T\xC3\xADtulo &lt;1&gt;"), std::string::npos);
  // The first story links to the chapter itself (readers break pages at anchors).
  EXPECT_NE(out.find("<content src=\"chapter01.xhtml\"/>"), std::string::npos);
  EXPECT_EQ(out.find("chapter01.xhtml#a1"), std::string::npos);
  EXPECT_NE(out.find("<p class=\"headline\" id=\"a1\"><b>"), std::string::npos);
  EXPECT_EQ(out.find("chapter02.xhtml"), std::string::npos);
}
