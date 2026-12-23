<p align="center">
  <img src="resources/icon/icon.png" alt="The little TV of IPTV Player" width="128" height="128"/>
</p>
<h1 align="center">IPTV Player</h1>
<p align="center"><b>Your TV, your movies and your series, on your Nintendo Switch.</b><br/>
With the controls you expect, a memory of where you were, and a little TV that keeps you company.</p>

<p align="center">
  <a href="https://github.com/cristowo/iptv-player-switch/releases/latest"><b>Download</b></a> ·
  <a href="#installation">Installation</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#español">Español</a> ·
  <a href="#türkçe">Türkçe</a>
</p>

<p align="center">
  <img src="docs/screenshots/tour.gif" width="80%" alt="The lists load, the channel changes with a burst of static, and Discover goes on where you were"/>
</p>

IPTV Player plays the channels, movies and series of an IPTV service that you already have. It works with
**Xtream Codes API** accounts and **M3U / M3U8** playlists. It does not come with any channels, playlists or accounts.

### On a real Switch

<p align="center">
  <img src="docs/screenshots/switch-series.jpg" width="32%" alt="The series list on a Switch"/>
  <img src="docs/screenshots/switch-detail.jpg" width="32%" alt="The detail screen of a series on a Switch"/>
  <img src="docs/screenshots/switch-player.jpg" width="32%" alt="The player on a Switch"/>
</p>

## What we did in 2.0

This version started with a simple wish: turn on the console, press a button, watch. So we went through the app
screen by screen, on a real Switch, and kept what helped with that.

- **It goes on where you were.** Discover opens with *Continue watching* and *Recent channels*: the movie left in the
  middle, the next episode, the channel of last night. The position is saved every half minute, even if the battery dies.
- **One home, no detours.** Live TV, Movies and Series are three chips (L and R), and one search can look in all of them.
- **It got a face.** The little TV with antennas looks for the signal while a list loads, sleeps in the empty tabs and
  gets dizzy when a channel fails. Changing the channel shows its number and a burst of static, like the TV at grandma's.
- **Black, orange and yellow.** Dark background, orange for what is chosen, yellow for where you are.
- **Lighter and faster.** In our desktop test with 3000 simulated channels, a long scroll went from 1105 MB to 403 MB of
  memory, and the pictures you have already seen come from the SD card.
- **Harder to break.** A channel that the server cuts is opened again by itself, and a power cut no longer leaves
  half a settings file.

The whole list is in the [changelog](CHANGELOG.md).

## Features

- **Live TV:** categories, channel logos, favorites, a now / next programme guide in the player, L / R or ↑ / ↓ to change the channel.
- **Movies and series:** poster grids with ratings and years, watched marks and progress bars, sorting (recently added, rating, name, year), search, and detail pages with the plot, cast, backdrop and a resume button.
- **Discover** (Xtream accounts): a tab with what you left in the middle, your last channels, the title of the week, this week's trending titles, recommendations
  after what you watched, new movies and series, genre tiles, collections (box office hits, all-time classics, based on
  books, mind twists...), studios and platforms, world cinema, award winners (Oscar, Cannes, Venice, Berlin, Emmy),
  decades and film series. It shows only what your provider's lists have; shelves can be hidden in the settings.
- **Genres:** movies and series by genre (Action, Comedy, Drama...) in the Discover tab and in the lists.
- **Trailers:** the Trailer button of a detail screen plays the trailer from YouTube in the app's player, in your
  language when TMDB has one, otherwise in English.
- **Series:** seasons and episodes with stills and progress, L and R to change the season, and the next episode offered at the closing credits.
- **Player:** audio and subtitle tracks, subtitle size / color / background / position / delay, playback speed (0.25x to 2x), 10-second skips with the D-pad, and playback resumes where you left off.
- **Watched:** movies and episodes count as watched after 90% of them was played, like in Plex, Jellyfin and Kodi.
  Y marks them by hand in the detail screens, and the play button of a series goes on with the first unwatched episode.
- **Downloads:** save movies and episodes to the SD card, pause and continue them, and watch them without internet.
- **Saved lists:** the lists of the provider are kept on the SD card and open at once. They are refreshed in the
  background every day, every week or only with the refresh button, and a card shows how the download goes.
- **History and favorites**, a PIN lock for adult categories, the account status (end date, connections) and a connection test that times the provider's answers.
- **Languages:** English, Turkish, Italian and Brazilian Portuguese.

## Privacy

No analytics, no ads, no sign-up. The server address, username and password are saved only on your SD card and
are sent only to your provider. Posters and logos load from the addresses in your provider's lists.

The analytics (Google Analytics), the user registration and ad server and the update check of the original code are
turned off when the app is built (`DISABLE_ANALYTICS`, `DISABLE_UPDATE_CHECK` and no `SERVER_URL` in
[CMakeLists.txt](CMakeLists.txt)).

The Discover tab and the genres ask [TMDB](https://www.themoviedb.org) about the titles of your lists by their TMDB
ids, and for the recommendations about titles you watched. Your account, your lists and your history are never sent;
the answers are kept on the SD card. Settings → Discover turns it off.

Trailers come from YouTube only when you press Trailer: YouTube gets the id of the video, without an account.

## Screenshots

<table>
  <tr>
    <td><img src="docs/screenshots/discover.jpg" alt="Continue watching and recent channels"/><br/>Continue watching and recent channels</td>
    <td><img src="docs/screenshots/channel-change.jpg" alt="Changing the channel"/><br/>Changing the channel</td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/live-tv.jpg" alt="Live TV"/><br/>Live TV</td>
    <td><img src="docs/screenshots/movies.jpg" alt="Movies"/><br/>Movies</td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/movie-detail.jpg" alt="Movie details"/><br/>Movie details</td>
    <td><img src="docs/screenshots/series-detail.jpg" alt="Seasons and episodes"/><br/>Seasons and episodes</td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/little-tv.jpg" alt="The little TV sleeps while there are no favorites"/><br/>The little TV, asleep</td>
    <td><img src="docs/screenshots/about.jpg" alt="Credits"/><br/>Credits</td>
  </tr>
</table>

These pictures and the animation come from the desktop build, with made-up channels, titles and posters drawn for this
page. The three photos of the Switch show the service of one of its users: the titles, posters and pictures in them
belong to their owners and are not part of IPTV Player.

## Installation

1. Download `iptv-player.nro` from the [latest release](https://github.com/cristowo/iptv-player-switch/releases).
2. Copy it to the SD card as `/switch/iptv-player/iptv-player.nro`.
3. Start it from the Homebrew Menu or a launcher such as Sphaira.

Starting the Homebrew Menu through a game (hold **R** while you open a game) gives the app more memory, which helps
with very large lists.

## First start

1. Open **Settings → IPTV**.
2. Pick the **IPTV mode**: *Xtream Codes* or *M3U8*.
3. For Xtream Codes, enter the server address (for example `http://server.com:8080`), the username and the password.
   For M3U8, enter the playlist address.
4. Go back to **Home**: Live TV opens, and L and R change to Movies and Series.

The app is in English by default. The language can be changed in **Settings → UI → Language**.

## Controls

| Button | Lists | Details | Player |
|---|---|---|---|
| A | Open | Play | Play / pause |
| B | Back | Back | Back |
| X | Favorite | Favorite | Settings (favorite, audio, subtitles...) |
| Y | Search | Mark as watched | Show / hide controls |
| L / R | Live TV / Movies / Series | Previous / next season | Previous / next channel; in a series, the previous / next episode (press twice) |
| ZL | Sort | | |
| ↑ / ↓ | Move | Move | Next / previous channel (live TV) |
| ZR | Download | Download | Volume with ↑ / ↓ |
| ← / → | Move | Move | Skip 10 s back / forward |
| − | | | Video information |

In the history, **Y** removes the selected video. The player controls can also be used by touch.

## Files

Everything the app saves is in `/switch/iptv-player/`, next to the app: the settings, favorites, watch history,
playback positions, the cached lists of the provider, the TMDB data of the Discover tab (`tmdb/`) and the downloads.

When the app starts for the first time, it copies the settings, favorites and history of
[TsVitch](https://github.com/giovannimirulla/TsVitch) from `/config/tsvitch` if they exist. It only copies them:
TsVitch keeps its own files. Videos downloaded with TsVitch stay in its folder and still play from there.

## Building

The Nintendo Switch build needs [Docker](https://www.docker.com/):

```bash
git clone --recursive https://github.com/cristowo/iptv-player-switch iptv-player
cd iptv-player
docker run --rm -v "$PWD:/data" devkitpro/devkita64 bash /data/scripts/build_switch.sh
```

The result is `cmake-build-switch/iptv-player.nro`. Every push is also built by GitHub Actions. The script applies the
changes of `patches/` to the borealis submodule first.

The Discover tab and the genres need a [TMDB API key](https://developer.themoviedb.org/docs/getting-started):
set `TMDB_API_KEY` for the build script (`docker run -e TMDB_API_KEY=...`). Without it they show only what the
provider's lists tell. A key in `/switch/iptv-player/tmdb_key.txt` is used instead of the built-in one.
The releases of this page are built without a key: put yours in that file (it is free).

Only the Nintendo Switch version is maintained. The files for the other platforms come from TsVitch and are not tested.

## Credits

Version 2.0 is by **[cristowo](https://github.com/cristowo)**, made together with **Claude** (Anthropic's
[Claude Code](https://claude.com/claude-code)): the ideas, the decisions and the tests on the console on one side of the
sofa, the code on the other.

It stands on the work of others, and we are grateful for it:

- **[IPTV Player](https://github.com/murat303/iptv-player)** by murat303 (muratgokce), the version this one starts from.
- **[TsVitch](https://github.com/giovannimirulla/TsVitch)** by giovannimirulla, the app that one is based on,
  with the Xtream movies and series support of **[ratk](https://github.com/ratk/TsVitch)**.
- **[wiliwili](https://github.com/xfangfang/wiliwili)** by xfangfang, the base of TsVitch.

It is built with [borealis](https://github.com/xfangfang/borealis), [mpv](https://mpv.io),
[FFmpeg](https://ffmpeg.org), [libass](https://github.com/libass/libass), [cpr](https://github.com/libcpr/cpr),
[nlohmann/json](https://github.com/nlohmann/json) and [lunasvg](https://github.com/sammycage/lunasvg).

Movie and series data for the Discover tab: [TMDB](https://www.themoviedb.org). This product uses the TMDB API but is
not endorsed or certified by TMDB. Trailers are found on YouTube the way [YTB Player](https://github.com/murat303/ytb-player)
does, a modified version of [Switch-NewPipe](https://github.com/mirusu400/switch-newpipe) by mirusu400. The award winners come from [Wikidata](https://www.wikidata.org) (CC0).

The changes of IPTV Player (2026: muratgokce up to 1.3.1, cristowo from 2.0.0) are listed in the [changelog](CHANGELOG.md).

## License

IPTV Player is free software under the [GNU General Public License v3.0](LICENSE), like TsVitch.
It comes with no warranty.

## Disclaimer

IPTV Player is only a player. It does not provide, host or link to any content. Use it only with services and
content that you are allowed to watch. IPTV Player is not affiliated with Nintendo or with any IPTV provider.

---

## Español

IPTV Player reproduce en tu Nintendo Switch (homebrew) los canales, películas y series del servicio de IPTV que ya
tienes. Funciona con cuentas Xtream Codes y con listas M3U / M3U8. No trae canales, listas ni cuentas.

**Qué trae la 2.0:** "Continue watching" y "Recent channels" para seguir donde ibas, un solo inicio con TV, películas y
series, búsqueda en todas las listas, cambio de canal con estática como en las teles antiguas, una pequeña tele con
antenas que te acompaña, tema negro con naranjo y amarillo, menos memoria y reconexión automática de los canales.

**Instalación:** descarga `iptv-player.nro` de la [última versión](https://github.com/cristowo/iptv-player-switch/releases/latest),
cópialo en la SD en `/switch/iptv-player/` y ábrelo desde el menú homebrew o Sphaira. Después entra en
Settings → IPTV y elige Xtream Codes o M3U8. La interfaz todavía no está en español.

**Privacidad:** sin analíticas, anuncios ni registro. Los datos de tu cuenta se guardan solo en tu SD y se envían solo a tu proveedor.

## Türkçe

IPTV Player, Nintendo Switch'te (homebrew) kendi IPTV aboneliğinin canlı kanallarını, filmlerini ve dizilerini
izlemeni sağlar. Xtream Codes hesaplarıyla ve M3U / M3U8 listeleriyle çalışır; içinde hiçbir kanal, liste ya da hesap yoktur.

**Kurulum:** [Son sürümden](https://github.com/cristowo/iptv-player-switch/releases) `iptv-player.nro` dosyasını indir ve
SD kartta `/switch/iptv-player/` klasörüne kopyala. Homebrew menüsünden ya da Sphaira'dan aç.

**İlk açılış:** Ayarlar → IPTV bölümünden Xtream Codes ya da M3U8 seç ve hesap bilgilerini gir.
Arayüzü Türkçe yapmak için: Settings → UI → Language → Türkçe.

**İzlendi:** %90'ı izlenen film ve bölümler izlendi sayılır. Detay ekranlarında Y ile elle de işaretleyebilirsin.
Sonraki bölüm, videoda jenerik işareti varsa orada, yoksa ayarlardan seçtiğin sürede (varsayılan: bitmeden 1 dk önce) sorulur.

**Keşfet:** Haftanın yapımı, bu hafta trend olanlar, izlediklerine göre öneriler, yeni filmler ve diziler,
türler, koleksiyonlar (gişe rekortmenleri, klasikler, kitaptan uyarlamalar, akıl oyunları...), stüdyolar ve
platformlar, dünya sineması, ödüllü yapımlar, on yıllar ve film serileri. Yalnız sağlayıcının listelerinde olanlar
görünür. Film ve Dizi listelerinde de "Türler" grubu var. Satırlar Ayarlar → Keşfet bölümünden gizlenebilir.

**Fragmanlar:** Film ve dizi ayrıntılarındaki Fragman düğmesi fragmanı YouTube'dan uygulamanın kendi oynatıcısında
açar: TMDB'de Türkçesi varsa onu, yoksa İngilizcesini.

**Bağlantı testi:** Bir ekran yavaş açılıyorsa Ayarlar → IPTV → Bağlantı testi, sağlayıcının cevap sürelerini ve uygulamanın son isteklerini gösterir.

**Listeler:** Sağlayıcının listeleri SD karta kaydedilir ve hemen açılır. Arka planda her gün yenilenir;
bunu Ayarlar → IPTV bölümünden haftada bire çekebilir ya da kapatabilirsin.

**Gizlilik:** Analytics, reklam ve üyelik yok. Sunucu adresin, kullanıcı adın ve şifren yalnız SD kartında saklanır
ve yalnız kendi sağlayıcına gönderilir. Keşfet sekmesi TMDB'ye yalnız yapımların TMDB kimliklerini sorar (öneriler için
izlediklerininkini de); hesabın, listelerin ve geçmişin gönderilmez. Ayarlar → Keşfet bölümünden kapatılabilir.
Fragmanlar yalnız Fragman'a basınca YouTube'dan gelir; YouTube yalnız videonun kimliğini alır, hesap kullanılmaz.

TsVitch'i kullandıysan ayarların, favorilerin ve geçmişin ilk açılışta kendiliğinden gelir.
