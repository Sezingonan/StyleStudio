# Style Studio: Zaman ve Uzay Karmaşıklığı Analizi

Bu analiz ezbere değil, projede yazılan implementasyonlara göre yapılmıştır.

## Notasyon

| Sembol | Anlamı |
|---|---|
| n | Katalogdaki ürün sayısı |
| L | Ürün adının uzunluğu (normalize sonrası karakter sayısı) |
| w | Ürün adındaki kelime sayısı (en fazla yaklaşık 4) |
| σ | Trie düğümünün çocuk sayısı (`std::map` kullanıldığı için erişim O(log σ)) |
| k | İstenen öneri sayısı |
| D | En uzun ürün adının uzunluğu |
| V, E | Graf düğüm ve kenar sayısı |
| deg | Bir düğümün komşu sayısı |
| m | Bir kombindeki ürün sayısı |
| h | Undo/Redo geçmişinin uzunluğu |
| q | İnceleme kuyruğundaki ürün sayısı |
| c | Kayıtlı kombin sayısı |
| r | Filtre sonucuna (ya da fiyat aralığına) düşen ürün sayısı |

## 1. Zaman karmaşıklığı

### AVL ağacı (`AVLTree<int, Clothing>`, anahtar: ürün ID)

| İşlem | En iyi | Ortalama | En kötü | Açıklama |
|---|---|---|---|---|
| Insert | O(log n) | O(log n) | O(log n) | Yaprağa kadar inilir, dönüşte yükseklik güncellenir, en fazla bir (çift) rotasyon |
| Search | O(1) | O(log n) | O(log n) | Anahtar kökteyse O(1). Yükseklik ≤ 1,44·log₂ n |
| Delete | O(log n) | O(log n) | O(log n) | Dönüş yolundaki her düğümde `rebalance` çalışır, birden fazla rotasyon olabilir |
| In-order gezinti | O(n) | O(n) | O(n) | Her düğüm bir kez |
| Rotasyon | O(1) | O(1) | O(1) | Sabit sayıda işaretçi değişir |

Sıradan BST'de sıralı ekleme O(n) verirdi. Testte 1..1000 sıralı eklemede yükseklik ≤ 14 kaldı. 500 ürünlük katalogda yükseklik 9.

### Trie (ürün adı → ID)

| İşlem | En iyi | Ortalama | En kötü | Açıklama |
|---|---|---|---|---|
| normalize | O(L) | O(L) | O(L) | Tek geçiş, UTF-8 Türkçe harf eşleme |
| Insert | O(L log σ) | O(L log σ) | O(L log σ) | Her harfte `map` araması |
| Find / startsWith | O(1) | O(L log σ) | O(L log σ) | Boş önekte O(1). Ürün sayısından bağımsız |
| Remove | O(L log σ) | O(L log σ) | O(L log σ) | Yol kaydı + aşağıdan yukarı budama |
| Suggest(önek, k) | O(L log σ) | O(L log σ + k·D) | O(L log σ + k·D) | Önek düğümüne in, sonra derinlik öncelikli gezinti. k sonuca ulaşınca durur. Budama sayesinde her dal en az bir ID taşır |

İlk tasarımdaki "Insert O(L), öneri O(L + K)" iddiası tam doğru değildir: düğüm çocukları `std::map` olduğu için her harf adımı O(log σ) tutar. σ küçük ve sınırlı olduğundan pratikte O(L) gibi davranır.

### Ürün yöneticisi (`ClothingManager`: AVL + Trie)

Her ürün Trie'ye adının kendisiyle ve her kelimeden başlayan sonekleriyle eklenir ("Siyah Pantolon" için `siyah pantolon` ve `pantolon`). Böylece "pan" yazınca ürün bulunur.

| İşlem | Zaman | Açıklama |
|---|---|---|
| add | O(w·L log σ + log n) | w anahtar Trie'ye, ürün AVL'ye eklenir. Reddedilirse hiçbir yapı değişmez |
| remove | O(w·L log σ + log n) | Tüm anahtarlar Trie'den, ürün AVL'den silinir |
| findById | O(log n) | AVL |
| suggestByName | O(L log σ + k·w·D + k log n) | Aynı ürün birden çok anahtardan gelebilir (en fazla w kez). Tekrarlar `set` ile elenir; benzersiz sonuç k'dan azsa Trie'den istenen miktar iki katına çıkarılır (toplam maliyeti en fazla 2 katına çıkarır). Sonra her ID için AVL araması |
| all / forEach | O(n) | AVL in-order |
| nextId | O(n) | En büyük ID aranır; formda bir kez çağrılır |
| loadFrom | O(n · (w·L log σ + log n)) | Her ürün `add` ile eklenir |

### Graf ve BFS (adjacency list, `std::map<int, vector<int>>`)

| İşlem | Zaman | Açıklama |
|---|---|---|
| addNode | O(log V) | `map` ekleme |
| hasEdge | O(log V + deg) | Komşu listesi taranır |
| addEdge | O(log V + deg) | Tekrar kontrolü için `hasEdge` |
| removeEdge | O(log V + deg) | İki listeden silme |
| removeNode | O(deg · (log V + deg)) | Her komşunun listesinden de silinir |
| BFS | O((V + E) log V) | Her düğüm bir kez kuyruğa girer, her kenara iki yönden bir kez bakılır. `dist` ve `adj_` erişimleri `map` olduğu için log V |
| rebuild | O(n²) kural kontrolü + kenar ekleme | n²/2 çift denenir. Kenar eklerken `hasEdge` deg kadar tarar; yoğun grafta (deg = Θ(n)) en kötü durum O(n³) |
| onAdded | O(n · (log V + deg)) | Yeni ürün her mevcut ürünle karşılaştırılır |
| onRemoved | O(deg · (log V + deg)) | `removeNode` |
| recommend | O((V + E) log V + V log n) | BFS + her ziyaret için AVL araması |
| recommendByCategory | recommend ile aynı + O(V) | Sonuç 6 kategoriye göre tek geçişle gruplanır |

İlk tasarımdaki "BFS O(V + E)" iddiası düğümler 0..n-1 dizi indeksi olsaydı doğruydu. Bizde düğüm kimliği ürün ID'si ve `std::map` kullanıldığı için O((V + E) log V). Ayrıca uyumluluk kuralı nötr renkleri her şeyle eşleştirdiğinden graf yoğundur (çiftlerin yaklaşık %37'si bağlı), yani E = Θ(n²).

### Sıralama ve arama

| Algoritma | En iyi | Ortalama | En kötü | Kararlı mı? |
|---|---|---|---|---|
| Merge Sort | O(n log n) | O(n log n) | O(n log n) | Evet |
| Quick Sort (median-of-three, Hoare) | O(n log n) | O(n log n) | O(n²) | Hayır |
| Binary Search (lowerBound / upperBound / binarySearch) | O(1) | O(log n) | O(log n) | - |
| isSorted | O(n) | O(n) | O(n) | - |

- Quick Sort'ta median-of-three, sıralı ve ters sıralı girdide O(n²)'yi önler; özel hazırlanmış girdide en kötü durum mümkündür.
- Binary Search öncesi dizinin sıralı olması çağıranın sorumluluğudur; `isSorted` ile O(n)'de doğrulanabilir.

### Katalog sorgusu (`queryCatalog`)

| Adım | Zaman |
|---|---|
| Ürünleri al (`all`) | O(n) |
| Fiyat sınırı varsa: Quick Sort + 2 Binary Search + aralığı kopyalama | O(n log n) ort. + O(log n) + O(r) |
| Nitelik filtresi (kategori, renk, stil, mevsim) | O(r) |
| Fiyata göre sıralama (Quick Sort) | O(r log r) ort. |
| Ada göre sıralama (Merge Sort) | O(r·L) normalize + O(r log r) karşılaştırma |
| Arama metni varsa (GUI): `suggestByName(n)` ile kesiştirme | O(n·w·D + n log n) |

Ada göre sıralamada anahtarlar (normalize edilmiş adlar) ürün başına bir kez hesaplanır. İlk sürümde her karşılaştırmada iki kez normalize çağrılıyordu; bu hem O(L) iş hem bellek ayırma demekti.

### Stack, Queue, kombin ve inceleme sırası

| İşlem | Zaman | Açıklama |
|---|---|---|
| Stack push / pop / top | O(1) | Bağlı liste, tepe başta |
| Queue enqueue / dequeue / front | O(1) | Bağlı liste, baş ve son işaretçisi |
| OutfitEditor add / remove / clear | O(m) | Tekrar kontrolü ve snapshot kopyası |
| OutfitEditor undo / redo | O(m) | Karşı yığına kopya atılır |
| placeInOutfit (kategori kuralı) | O(m log n) | Kombindeki her ürünün kategorisi AVL'den okunur; değiştirme = remove + add |
| ReviewQueue enqueue / dequeue | O(log q) | Kuyruk O(1), tekrar kontrolü için `std::set` log q |
| ReviewQueue processNext | O(s · (log q + log n)) | s = atlanan silinmiş ürün sayısı |
| OutfitManager create / update | O(m²) | Tekrarlı ürün kontrolü (`Outfit::isValid`), m küçük |
| OutfitManager find / remove | O(c) | `vector` doğrusal arama, c küçük |
| totalPrice / missingCount | O(m log n) | Her ürün için AVL araması |

### Dosya girdi/çıktısı

| İşlem | Zaman | Açıklama |
|---|---|---|
| JSON yükleme (`ClothingCollection`) | O(n²) | `ClothingCollection::add` tekrar kontrolü için doğrusal arar |
| JSON kaydetme | O(n) | Tüm ürünler yazılır (`saveClothes`) |
| Kombin yükleme / kaydetme | O(c · m²) / O(c · m) | |

## 2. Uzay karmaşıklığı

| Yapı / algoritma | Uzay | Açıklama |
|---|---|---|
| AVL ağacı | O(n) | Düğüm başına ürün kopyası + 2 çocuk işaretçisi + yükseklik. Özyineleme yığını O(log n) |
| Trie | O(n · w · L) en kötü | Her ürün için w anahtar eklenir. Ortak önekler paylaşıldığı için gerçekte daha azdır. Her düğümde `map` ek yükü vardır |
| Graf | O(V + E) | Yoğun grafta O(n²) (n=1000'de 182.516 kenar) |
| BFS | O(V) | `dist` haritası + kuyruk |
| Merge Sort | O(n) | Yardımcı dizi |
| Quick Sort | O(log n) | Yerinde. Küçük taraf özyinelemeyle, büyük taraf döngüyle işlendiği için yığın derinliği O(log n) |
| Binary Search | O(1) | Döngüyle |
| Stack / Queue | O(n) | Eleman başına bir düğüm |
| Undo/Redo geçmişi | O(h · m) | Her adımda kombinin kopyası (snapshot). Kombinler küçük (5-8 ürün) olduğundan önemsiz |
| ReviewQueue | O(q) | Kuyruk + tekrar kontrol kümesi |
| queryCatalog | O(n) | Ürün kopyaları (`all`) ve sonuç listesi |

## 3. Teori ve ölçüm karşılaştırması (Release derleme, tek çalıştırma)

| Ölçüm | Değişim | Gözlenen oran | Teorik beklenti |
|---|---|---|---|
| AVL insert (n ekleme) | n=1000 → 5000: 0,228 → 1,348 ms | 5,9× | 5·(log 5000 / log 1000) ≈ 6,2× ✓ |
| Dizide doğrusal arama (n arama) | 0,213 → 5,360 ms | 25× | 5² = 25× ✓ (O(n²)) |
| AVL search (n arama) | 0,073 → 0,660 ms | 9× | ≈ 6,2×; önbellek etkisi ve gürültü |
| Trie suggest | ≈ 0,4 µs, n'den bağımsız | ~1× | n'den bağımsız ✓ |
| Merge Sort (fiyat) | 0,304 → 2,382 ms | 7,8× | ≈ 6,2× |
| Quick Sort (fiyat) | 0,176 → 0,985 ms | 5,6× | ≈ 6,2× ✓ |
| Binary Search (tek sorgu) | 59 → 77 ns | 1,3× | log 5000 / log 1000 ≈ 1,23× ✓ |
| Graf kenar sayısı | n=500 → 1000: 44.768 → 182.516 | 4,1× | 2² = 4× ✓ (E = Θ(n²)) |
| Graf kurma | 11,2 → 54,7 ms | 4,9× | ≥ 4× ✓ |

Ek bulgular:
- n=100'de doğrusal arama AVL'den biraz hızlıydı (sabit çarpanlar baskın); n=5000'de AVL yaklaşık 8 kat hızlı.
- Quick Sort, Merge Sort'tan yaklaşık 2 kat hızlı (yerinde çalışır); Merge Sort kararlıdır.
- Ada göre sıralama, **iyileştirme öncesinde** (her karşılaştırmada normalize) n=5000'de 11,5 ms ile fiyata göre sıralamadan yaklaşık 5 kat yavaştı. Anahtarlar bir kez