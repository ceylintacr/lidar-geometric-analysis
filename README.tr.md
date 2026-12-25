# LIDAR Geometrik Analiz

[![Tests](https://github.com/ceylintacr/lidar-geometric-analysis/actions/workflows/test-and-publish.yml/badge.svg)](https://github.com/ceylintacr/lidar-geometric-analysis/actions/workflows/test-and-publish.yml)
[![Canlı demo](https://img.shields.io/badge/canl%C4%B1%20demo-a%C3%A7-AD5470)](https://ceylintacr.github.io/lidar-geometric-analysis/)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)

[English](README.md) · **Türkçe**

2 boyutlu bir LIDAR taramasını okur, içindeki duvarları ve köşeleri bulur, robotun en yakın köşeye uzaklığını ölçer. Geometri hesapları C++17 ile sıfırdan yazıldı, kütüphane kullanılmadı.

**[Canlı demoyu aç](https://ceylintacr.github.io/lidar-geometric-analysis/)**: aynı C++ kodu tarayıcında çalışır, kendi taramanı da açabilirsin.

![Eksik verili bir taramada duvarları bulma](docs/demo.gif)

<sub>Verisinin yaklaşık dörtte biri eksik bir tarama. İzin verilen boşluk büyüyünce kopuk duvarlar birleşiyor, küçülünce ayrılıyor.</sub>

## Neler yapabilirsin

- Tarama dosyasını sayfaya sürükle ya da örneklerden birini seç.
- Listede bir köşenin veya duvarın üstüne gelip çizimde yerini gör, bir noktanın üstüne gelip uzaklığını ve açısını oku.
- Algılama ayarlarını değiştir, sonucu anında gör.
- Yakınlaştır, kaydır; Türkçe ve İngilizce, açık ve koyu tema arasında geçiş yap.

## Komut satırı

CMake ve C++17 destekleyen bir derleyici gerekir.

```bash
cmake -S . -B build
cmake --build build --config Release
```

Program Linux ve macOS'ta `build/lidar`, Visual Studio ile `build\Release\lidar.exe` olur:

```
$ lidar examples/room.toml
720 of 720 measurements are valid

Wall 1   ( -3.00,   1.80) to (  2.50,   1.80)  229 points
...
Corner   (  2.50,   1.80)  walls 1 and 3, 90.0 degrees, 3.08 m away
```

## Tarama dosyası

```toml
angle_min = -3.141593        # ilk ölçümün açısı, radyan
angle_increment = 0.00872665 # iki ölçüm arasındaki açı
range_min = 0.15             # bu ikisinin dışındaki ölçümler atlanır
range_max = 12.0
ranges = [2.104, 2.098, -1.0, 2.110]
```

## Nasıl çalışıyor

1. **Okuma.** Geçersiz ölçümler (`-1`, `nan`, menzil dışı) atlanır, ama kalanların sırası korunur; çünkü açı bu sıradan hesaplanır.
2. **Dönüştürme.** Her uzaklık ve açı, robotun çevresinde bir (x, y) noktasına çevrilir.
3. **Duvar bulma.** RANSAC, birbirine yakın nokta çiftlerinden doğrular dener ve üstünde en çok nokta olanı seçer. En küçük kareler yöntemi doğruyu inceltir. O noktalar ayrılır ve duvar kalmayana kadar arama tekrarlanır.
4. **Boşluklardan bölme.** Aynı doğru üstünde ama birbirinden uzak noktalar, örneğin bir kapının iki yanı, iki ayrı duvar olur.
5. **Köşe bulma.** Yeterince büyük bir açıyla birleşen iki duvar köşe oluşturur. Liste robota uzaklığa göre sıralanır.

Duvarlar `y = mx + b` yerine bir nokta ve bir yönle tutulur, çünkü o denklem dik bir duvarı ifade edemez. Rastgele seçimler sabit bir tohumla başlar, yani aynı tarama hep aynı sonucu verir.

## Klasör yapısı

```
lidar-geometric-analysis/
├── src/
│   ├── core/              analiz
│   │   ├── scan.cpp           1. dosyayı okur, noktalara çevirir
│   │   └── walls.cpp          2. duvarları ve köşeleri bulur
│   ├── main.cpp           komut satırı programı
│   ├── web_api.cpp        analizi web sayfasına bağlar
│   └── web/               web sayfası: HTML, CSS, JavaScript
├── examples/              denemelik taramalar
├── tests/                 otomatik testler
├── tools/                 örnekleri ve canlı demoyu hazırlayan betikler
├── docs/                  bu sayfanın görselleri
└── CMakeLists.txt         derleme ayarları
```

## Testler

```bash
ctest --test-dir build -C Release
```

Örnek taramalar, köşeleri bilinen odalarda simülasyonla üretildi. Testler, ölçümlerin yaklaşık dörtte biri eksikken bile dikdörtgen odanın her köşesinin en çok 5 cm hatayla bulunduğunu denetler.

## Sınırlar

- Yalnızca düz duvarlar bulunur. Eğri bir yüzey kısa parçalara bölünür ya da atlanır.
- Bir duvar için varsayılan olarak en az 8 nokta gerekir, küçük ya da uzak nesneler atlanabilir.
- Her seferinde tek bir tarama incelenir, harita çıkarılmaz.
