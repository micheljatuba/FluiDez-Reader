// News page: edits /.crosspoint/news.json through /api/news. The device reads
// it when the user opens News, downloads each feed and builds the edition.

const I18N = {
  en: {
    title: "News",
    intro:
      "Pick the sites you follow. When you open News on the device, it downloads them and builds one book with today's stories: text only, with a good summary of each one. Old editions are deleted automatically.",
    sourcesTitle: "Sources",
    noFeeds: "No sources yet. Add one below or pick a suggestion.",
    feedName: "Name",
    feedNamePlaceholder: "Optional",
    feedUrl: "Feed address (RSS or Atom)",
    add: "Add",
    suggestionsTitle: "Suggestions",
    topicsTitle: "Topics",
    topicsHelp:
      "Separate topics with commas. Only stories that mention at least one of them are kept. Leave empty to keep everything. Accents and capital letters do not matter.",
    topicsPlaceholder: "economy, technology, football",
    feedTopicsPlaceholder: "Topics for this source only (optional)",
    fullText: "Full text from the site",
    fullTextHelp: "For sources whose feed only has a preview. Slower: the device opens each story's page.",
    editionTitle: "Edition",
    onlyNew: "Only new stories",
    onlyNewHelp: "Leave out stories that earlier editions already had.",
    perFeed: "Stories per source",
    summaryLength: "Summary length",
    summaryShort: "Short (about 1 paragraph)",
    summaryMedium: "Medium (about 3 to 4 paragraphs)",
    summaryLong: "Long (about 6 paragraphs)",
    summaryFull: "Very long (almost the whole text the site publishes)",
    keep: "Editions to keep",
    summaryNote:
      "Summaries use the text the site publishes in its feed. When a feed only has a short preview, turn on \"Full text from the site\" for that source.",
    save: "Save",
    saving: "Saving...",
    saved: "Saved. Open News on the device to download today's edition.",
    failed: "Could not save: ",
    loadFailed: "Could not read the settings from the device.",
    up: "Move up",
    down: "Move down",
    remove: "Remove",
    badUrl: "Type the full address, starting with http:// or https://",
    duplicate: "This source is already on the list.",
    limit: "The list is full ({max} sources).",
  },
  pt: {
    title: "Notícias",
    intro:
      "Escolha os sites que você acompanha. Ao abrir Notícias no aparelho, ele baixa tudo e monta um livro com as matérias do dia: só texto, com um bom resumo de cada uma. Edições antigas são apagadas sozinhas.",
    sourcesTitle: "Fontes",
    noFeeds: "Nenhuma fonte ainda. Adicione uma abaixo ou escolha uma sugestão.",
    feedName: "Nome",
    feedNamePlaceholder: "Opcional",
    feedUrl: "Endereço do feed (RSS ou Atom)",
    add: "Adicionar",
    suggestionsTitle: "Sugestões",
    topicsTitle: "Assuntos",
    topicsHelp:
      "Separe os assuntos com vírgulas. Só ficam as matérias que citam pelo menos um deles. Deixe vazio para receber tudo. Acentos e maiúsculas não fazem diferença.",
    topicsPlaceholder: "economia, tecnologia, futebol",
    feedTopicsPlaceholder: "Assuntos só desta fonte (opcional)",
    fullText: "Texto completo do site",
    fullTextHelp: "Para fontes cujo feed traz só uma prévia. Mais lento: o aparelho abre a página de cada matéria.",
    editionTitle: "Edição",
    onlyNew: "Só matérias novas",
    onlyNewHelp: "Deixa de fora as matérias que já vieram em edições anteriores.",
    perFeed: "Matérias por fonte",
    summaryLength: "Tamanho do resumo",
    summaryShort: "Curto (cerca de 1 parágrafo)",
    summaryMedium: "Médio (cerca de 3 a 4 parágrafos)",
    summaryLong: "Longo (cerca de 6 parágrafos)",
    summaryFull: "Bem longo (quase todo o texto que o site publica)",
    keep: "Edições guardadas",
    summaryNote:
      "Os resumos usam o texto que o site publica no feed. Quando o feed traz só uma prévia curta, ligue \"Texto completo do site\" nessa fonte.",
    save: "Salvar",
    saving: "Salvando...",
    saved: "Salvo. Abra Notícias no aparelho para baixar a edição de hoje.",
    failed: "Não foi possível salvar: ",
    loadFailed: "Não foi possível ler as configurações do aparelho.",
    up: "Subir",
    down: "Descer",
    remove: "Remover",
    badUrl: "Digite o endereço completo, começando com http:// ou https://",
    duplicate: "Esta fonte já está na lista.",
    limit: "A lista está cheia ({max} fontes).",
  },
};
const LANG = window.FZ_LANG === "pt" ? "pt" : "en";
const t = (key, vars) => {
  let text = I18N[LANG][key] || I18N.en[key] || key;
  for (const [name, value] of Object.entries(vars || {})) text = text.replace("{" + name + "}", value);
  return text;
};

// Feeds checked to work with the device (RSS 2.0 or Atom over HTTPS).
const SUGGESTIONS = [
  { name: "g1", url: "https://g1.globo.com/rss/g1/" },
  { name: "Folha de S.Paulo", url: "https://feeds.folha.uol.com.br/emcimadahora/rss091.xml", fullText: true },
  { name: "BBC News Brasil", url: "https://feeds.bbci.co.uk/portuguese/rss.xml", fullText: true },
  { name: "Agência Brasil", url: "https://agenciabrasil.ebc.com.br/rss/ultimasnoticias/feed.xml" },
  { name: "CNN Brasil", url: "https://www.cnnbrasil.com.br/feed/" },
  { name: "Nexo Jornal", url: "https://www.nexojornal.com.br/rss.xml" },
  { name: "Tecnoblog", url: "https://tecnoblog.net/feed/" },
  { name: "Olhar Digital", url: "https://olhardigital.com.br/feed/" },
  { name: "Canaltech", url: "https://canaltech.com.br/rss/" },
  { name: "Público", url: "https://feeds.feedburner.com/PublicoRSS" },
  { name: "BBC News (World)", url: "https://feeds.bbci.co.uk/news/world/rss.xml", fullText: true },
];

const $ = (id) => document.getElementById(id);
const state = { feeds: [], maxFeeds: 16 };

function setStatus(text, kind) {
  const el = $("status");
  el.textContent = text || "";
  el.className = "status" + (kind ? " " + kind : "");
}

function applyTranslations() {
  document.documentElement.lang = LANG === "pt" ? "pt-BR" : "en";
  document.querySelectorAll("[data-i18n]").forEach((el) => {
    el.textContent = t(el.dataset.i18n);
  });
  document.querySelectorAll("[data-i18n-placeholder]").forEach((el) => {
    el.placeholder = t(el.dataset.i18nPlaceholder);
  });
}

const sameUrl = (a, b) => a.trim().replace(/\/+$/, "").toLowerCase() === b.trim().replace(/\/+$/, "").toLowerCase();

function button(label, onClick, disabled) {
  const b = document.createElement("button");
  b.type = "button";
  b.className = "btn btn-secondary btn-small";
  b.textContent = label;
  b.disabled = !!disabled;
  b.addEventListener("click", onClick);
  return b;
}

function renderFeeds() {
  const list = $("feedList");
  list.replaceChildren();
  $("emptyFeeds").hidden = state.feeds.length > 0;
  state.feeds.forEach((feed, index) => {
    const row = document.createElement("div");
    row.className = "feed";

    const name = document.createElement("div");
    name.className = "feed-name";
    name.textContent = feed.name || feed.url;
    const buttons = document.createElement("div");
    buttons.className = "feed-buttons";
    buttons.append(
      button("↑", () => move(index, -1), index === 0),
      button("↓", () => move(index, 1), index === state.feeds.length - 1),
      button(t("remove"), () => {
        state.feeds.splice(index, 1);
        renderFeeds();
        renderSuggestions();
      })
    );
    buttons.children[0].title = t("up");
    buttons.children[1].title = t("down");
    const url = document.createElement("div");
    url.className = "feed-url";
    url.textContent = feed.url;
    const topics = document.createElement("div");
    topics.className = "feed-topics";
    const input = document.createElement("input");
    input.type = "text";
    input.maxLength = 200;
    input.placeholder = t("feedTopicsPlaceholder");
    input.value = feed.keywords || "";
    input.addEventListener("input", () => (feed.keywords = input.value));
    topics.append(input);

    const full = document.createElement("label");
    full.className = "feed-full";
    const check = document.createElement("input");
    check.type = "checkbox";
    check.checked = !!feed.fullText;
    check.addEventListener("change", () => (feed.fullText = check.checked));
    const fullLabel = document.createElement("span");
    fullLabel.textContent = t("fullText");
    full.title = t("fullTextHelp");
    full.append(check, fullLabel);

    row.append(name, buttons, url, topics, full);
    list.append(row);
  });
}

function move(index, delta) {
  const target = index + delta;
  if (target < 0 || target >= state.feeds.length) return;
  [state.feeds[index], state.feeds[target]] = [state.feeds[target], state.feeds[index]];
  renderFeeds();
}

function addFeed(name, url, fullText) {
  url = url.trim();
  if (!/^https?:\/\/[^\s]+\.[^\s]+/i.test(url)) {
    setStatus(t("badUrl"), "error");
    return false;
  }
  if (state.feeds.some((feed) => sameUrl(feed.url, url))) {
    setStatus(t("duplicate"), "error");
    return false;
  }
  if (state.feeds.length >= state.maxFeeds) {
    setStatus(t("limit", { max: state.maxFeeds }), "error");
    return false;
  }
  state.feeds.push({ name: name.trim(), url, keywords: "", fullText: !!fullText });
  setStatus("");
  renderFeeds();
  renderSuggestions();
  return true;
}

function renderSuggestions() {
  const list = $("suggestionList");
  list.replaceChildren();
  for (const suggestion of SUGGESTIONS) {
    if (state.feeds.some((feed) => sameUrl(feed.url, suggestion.url))) continue;
    list.append(button("+ " + suggestion.name, () => addFeed(suggestion.name, suggestion.url, suggestion.fullText)));
  }
}

function closestOption(select, value) {
  let best = select.options[0];
  for (const option of select.options) {
    if (Math.abs(Number(option.value) - value) < Math.abs(Number(best.value) - value)) best = option;
  }
  select.value = best.value;
}

async function load() {
  try {
    const res = await fetch("/api/news");
    if (!res.ok) throw new Error(res.status);
    const data = await res.json();
    state.feeds = (data.feeds || []).map((feed) => ({
      name: feed.name || "",
      url: feed.url || "",
      keywords: feed.keywords || "",
      fullText: !!feed.fullText,
    }));
    state.maxFeeds = data.maxFeeds || 16;
    $("keywords").value = data.keywords || "";
    $("articlesPerFeed").value = data.articlesPerFeed || 8;
    $("articlesPerFeed").max = data.maxArticlesPerFeed || 30;
    $("keepEditions").value = data.keepEditions || 7;
    $("keepEditions").max = data.maxKeepEditions || 60;
    closestOption($("summaryChars"), data.summaryChars || 2400);
    $("onlyNew").checked = data.onlyNew !== false;
  } catch (e) {
    setStatus(t("loadFailed"), "error");
  }
  renderFeeds();
  renderSuggestions();
}

const clampNumber = (input, fallback) => {
  const value = parseInt(input.value, 10);
  if (Number.isNaN(value)) return fallback;
  return Math.min(Number(input.max), Math.max(Number(input.min), value));
};

async function save() {
  // A typed but not added address is almost always meant to be saved too.
  const pendingUrl = $("newUrl").value.trim();
  if (pendingUrl) {
    if (!addFeed($("newName").value, pendingUrl)) return;
    $("addForm").reset();
  }
  const body = {
    feeds: state.feeds.map((feed) => ({
      name: feed.name,
      url: feed.url,
      keywords: (feed.keywords || "").trim(),
      fullText: !!feed.fullText,
    })),
    keywords: $("keywords").value.trim(),
    articlesPerFeed: clampNumber($("articlesPerFeed"), 8),
    keepEditions: clampNumber($("keepEditions"), 7),
    summaryChars: Number($("summaryChars").value),
    onlyNew: $("onlyNew").checked,
  };
  $("saveBtn").disabled = true;
  setStatus(t("saving"));
  try {
    const res = await fetch("/api/news", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body),
    });
    if (!res.ok) throw new Error(await res.text());
    setStatus(t("saved"), "ok");
  } catch (e) {
    setStatus(t("failed") + e.message, "error");
  } finally {
    $("saveBtn").disabled = false;
  }
}

$("addForm").addEventListener("submit", (event) => {
  event.preventDefault();
  if (addFeed($("newName").value, $("newUrl").value)) $("addForm").reset();
});
$("saveBtn").addEventListener("click", save);

applyTranslations();
load();
