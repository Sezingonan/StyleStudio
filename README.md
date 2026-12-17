# Style Studio

Dijital gardırop ve kombin oluşturma uygulaması. İstanbul Medeniyet Üniversitesi Bilgisayar Mühendisliği, Veri Yapıları ve Algoritmalar dönem projesi.

**Dil:** C++17 (tek ana dil) · **Derleme:** CMake · **Veri:** JSON · **Arayüz:** Qt 6 Widgets (GUI) ve komut satırı (CLI)

![Style Studio](docs/screenshot-gui.png)

Blog Yazısı: https://medium.com/@sezingonan5/bir-moda-uygulamas%C4%B1yla-veri-yap%C4%B1lar%C4%B1n%C4%B1-%C3%B6%C4%9Frenmek-style-studio-0b72f37e8361?sharedUserId=sezingonan5

## Amaç

Kullanıcı kıyafet kataloğunu arar, filtreler, sıralar. Seçtiği ürüne uyumlu ürünler önerilir. Ürünlerden kombin oluşturur, son işlemi geri alır, kombini kalıcı olarak kaydeder, kendi kıyafetlerini ekler.

## Özellikler

- Ürünleri JSON dosyasından yükleme (hatalı kayıtlar atlanır ve raporlanır, program çökmez)
- ID ile hızlı ürün erişimi
- Ürün adında kelime başı araması, yazdıkça öneri (Türkçe karakter ve büyük/küçük harf duyarsız: "TİŞ" ile "tişört" aynı)
- Kategori, renk, fiyat aralığı filtresi; fiyat ve ada göre sıralama
- Renk çarkı kuralına göre uyumlu ürün önerisi (BFS, kategoriye göre gruplu, doğrudan/dolaylı seviye bilgisiyle)
- Kombin panosu: her kategoriden 1 ürün (aksesuar en fazla 3), Undo/Redo, kaydetme, kayıtlı kombini açma/silme
- "Sonra bak" inceleme sırası (FIFO)
- Kullanıcının kendi kıyafetini fotoğrafıyla ekleyip silmesi
- 60 ürünlük örnek veri, 100-5000 ürünlük sentetik veri üretici ve performans ölçüm programı

## Veri yapıları ve algoritmalar (hepsi kendi implementasyonumuz)

| Yapı / algoritma | Dosya | Projedeki kullanımı |
|---|---|---|
| AVL Tree | `src/core/structures/AVLTree.h` | Ürünlerin tek deposu: ID ile arama, ekleme, silme, rotasyonlar |
| Trie | `src/core/structures/Trie.h` | Ürün adı kelime başı araması ve otomatik tamamlama |
| Graph (adjacency list) | `src/core/structures/Graph.h` | Ürünler arası uyumluluk ilişkileri |
| BFS | `Graph::bfs` | Seviyeli uyumlu ürün önerisi |
| Merge Sort | `src/core/algorithms/MergeSort.h` | Ada göre sıralama (kararlı) |
| Quick Sort | `src/core/algorithms/QuickSort.h` | Fiyata göre sıralama (median-of-three) |
| Binary Search | `src/core/algorithms/BinarySearch.h` | Fiyat aralığı sorgusu (alt/üst sınır) |
| Stack | `src/core/structures/Stack.h` | Kombin Undo/Redo (iki yığın) |
| Queue | `src/core/structures/Queue.h` | BFS ve kullanıcının "Sonra bak" sırası |

Ayrıntılı zaman ve uzay analizi: [docs/KARMASIKLIK.md](docs/KARMASIKLIK.md)

Üçüncü parti: yalnızca JSON okuma/yazma için [nlohmann/json](https://github.com/nlohmann/json) (`third_party/`) ve arayüz için Qt. Zorunlu veri yapıları ve algoritmalar hazır kütüphaneyle değil, projede yazıldı.

## Kurulum (Windows, MSVC)

Gerekenler: Visual Studio Build Tools ("Desktop development with C++"), CMake 3.16+, Git. Arayüz için ayrıca Qt 6 (MSVC 64-bit).

Developer Command Prompt'ta:

```
git clone https://github.com/Sezingonan/StyleStudio.git
cd StyleStudio
cmake -S . -B build -G "NMake Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
```

### Grafik arayüz (Qt)

Qt yolunu kendi kurulumuna göre değiştir:

```
cmake -S . -B build_gui -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.12.1\msvc2022_64
cmake --build build_gui
C:\Qt\6.12.1\msvc2022_64\bin\windeployqt.exe build_gui\src\gui\style_gui.exe
build_gui\src\gui\style_gui.exe
```

Qt bulunamazsa GUI atlanır, çekirdek, CLI ve testler yine derlenir.

### Performans ölçümü

```
cmake -S . -B build_release -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build_release
build_release\src\tools\style_bench.exe
```

## Komut satırı (CLI)

Proje klasöründen çalıştır:

```
build\src\cli\style_cli.exe
```

| Komut | Açıklama |
|---|---|
| `list [tum]` | Ürünler (varsayılan 25) |
| `id <no>` | ID ile ürün |
| `ara <önek>` | Ad araması (kelime başı) |
| `filtre kategori=.. renk=.. stil=.. sezon=.. min=.. max=.. sirala=fiyat-artan\|fiyat-azalan\|ad` | Filtre ve sıralama |
| `fiyat <tutar>` / `fiyat <min> <max>` | Binary Search ile fiyat aralığı |
| `oner <id> [seviye]` | Uyumlu ürün önerisi |
| `kombin ekle/cikar <id>`, `goster`, `temizle`, `geri`, `ileri` | Kombin düzenleme |
| `kombin kaydet <ad>`, `ac <no>`, `kombinler` | Kalıcı kombinler |
| `sira ekle <id>`, `goster`, `isle` | İnceleme sırası |
| `bilgi` | AVL yüksekliği, graf boyutu |

Kategori, renk, stil ve mevsim değerleri İngilizce enum adlarıdır: `Top, Bottom, Outerwear, Shoes, Bag, Accessory`; `White, Black, Gray, Beige, Brown, Blue, Navy, Red, Green, Pink, Yellow, Other`; `Casual, Formal, Sport, Street, Classic`; `Spring, Summer, Autumn, Winter, All`.

## Veri

- `data/clothes.json`: ürünler. `id, name, category, color, style, season, price` zorunlu; `imagePath, productUrl, isUserAdded` isteğe bağlı.
- `data/outfits.json`: kombinler, yalnızca ürün ID'leriyle. Toplam fiyat ürünlerden hesaplanır; katalogdan silinen ürün kombinde "eksik" sayılır, program çökmez.
- `images/<ID>.jpg`: ürün fotoğrafları. Fotoğrafı olmayan ürün, rengine boyalı yer tutucuyla gösterilir.

Örnek veri üretimi (aynı sayı ve tohumla hep aynı veri çıkar):

```
build\src\tools\style_gen.exe 60 data\clothes.json
build\src\tools\style_gen.exe 500 data\demo500.json
```

## Proje yapısı

```
src/core/      çekirdek kütüphane (yapılar, algoritmalar, yöneticiler, JSON), Qt'siz
src/cli/       komut satırı uygulaması
src/gui/       Qt arayüzü (katalog, kombin panosu, inceleme sırası, kıyafet ekleme)
src/tools/     veri üretici (style_gen) ve ölçüm (style_bench)
tests/         23 test programı (kendi mini test altyapımız)
docs/          karmaşıklık analizi, ekran görüntüsü
data/          örnek veri
```

## Öneri kuralı

İki ürün şu üç koşulu birlikte sağlarsa uyumludur: kategorileri farklı; renkleri renk çarkına göre uyumlu (aynı ton, komşu ya da karşıt; nötr renkler her şeyle); stilleri aynı grupta (Casual/Street/Sport ya da Formal/Classic). Kural `src/core/managers/Compatibility.h` içindedir.

## Ölçüm özeti (Release, tek çalıştırma)

- 500 üründe AVL yüksekliği 9 (dengesiz ağaçta 500 olurdu).
- 5000 üründe AVL ile arama, doğrusal aramadan yaklaşık 8 kat hızlı.
- Trie önek araması ürün sayısından bağımsız (yaklaşık 0,4 µs).
- Quick Sort, Merge Sort'tan yaklaşık 2 kat hızlı; Merge Sort kararlı.

## Bilinen sınırlar

- Uyumluluk kuralı geniş olduğundan graf yoğundur (çiftlerin yaklaşık %37'si bağlı). Graf kurma O(n²); 5000 üründe ölçümde atlanır.
- Fiyat filtresinde dizi her sorguda yeniden sıralanır; sıralı diziyi önbellekte tutmak iyileştirme olurdu.
- `ClothingCollection` ile JSON yükleme O(n²) (tekrar kontrolü doğrusal).
- GUI `data/clothes.json` dosyasını sabit yoldan okur.
- Arayüz fontları (Montserrat, Playfair Display) kurulu değilse Segoe UI ve Georgia'ya düşer.

## Yazar

Sezin Gönan, İstanbul Medeniyet Üniversitesi, Bilgisayar Mühendisliği.